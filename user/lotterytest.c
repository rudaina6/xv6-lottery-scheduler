#include "kernel/types.h"
#include "kernel/param.h"
#include "kernel/pstat.h"
#include "user/user.h"

enum { STARTUP_TICKS = 2, BURN_TICKS = 8, SAMPLE_TICKS = 12 };

struct worker {
  int pid;
  int start;
  int report;
};

struct sample {
  uint64 ticks;
  int tickets;
};

static struct pstat info;
static int failures;

static void
require(int ok, const char *operation)
{
  if (!ok) {
    fprintf(2, "FAIL %s expected=success actual=failure\n", operation);
    exit(1);
  }
}

static void
check(const char *label, int expected, int actual)
{
  int pass = expected == actual;
  printf("%s %s expected=%d actual=%d\n", pass ? "PASS" : "FAIL", label,
         expected, actual);
  failures += !pass;
}

static void
check_ticks(const char *label, uint64 min, uint64 max, uint64 actual)
{
  int pass = min <= actual && actual <= max;
  printf("%s %s expected=%lu..%lu actual=%lu\n", pass ? "PASS" : "FAIL", label,
         min, max, actual);
  failures += !pass;
}

static void
snapshot(void)
{
  memset(&info, 0xff, sizeof(info));
  require(getpinfo(&info) == 0, "getpinfo snapshot");
}

static int
find_pid(int pid)
{
  for (int i = 0; i < NPROC; i++)
    if (info.inuse[i] && info.pid[i] == pid)
      return i;
  return -1;
}

static int
slot_for(int pid)
{
  int slot = find_pid(pid);
  require(slot >= 0, "locate process by PID");
  return slot;
}

static struct sample
self_sample(void)
{
  snapshot();
  int slot = slot_for(getpid());
  return (struct sample){info.runtime_ticks[slot], info.tickets[slot]};
}

static void
burn_for(int ticks)
{
  uint start = uptime();
  while ((uint)uptime() - start < ticks) {
    // Leave enough work in userspace for timer interrupts there.
    for (volatile uint i = 0; i < 100000; i++)
      ;
  }
}

// Each child announces readiness, then blocks until the parent sends a byte.
static struct worker
spawn(void (*work)(int))
{
  int start[2], report[2];
  char token = 'r';
  require(pipe(start) == 0 && pipe(report) == 0, "open worker pipes");
  int pid = fork();
  require(pid >= 0, "fork worker");
  if (pid == 0) {
    close(start[1]);
    close(report[0]);
    require(write(report[1], &token, 1) == 1, "send ready byte");
    if (read(start[0], &token, 1) != 1)
      exit(1);
    close(start[0]);
    work(report[1]);
    close(report[1]);
    exit(0);
  }
  close(start[0]);
  close(report[1]);
  require(read(report[0], &token, 1) == 1, "receive ready byte");
  return (struct worker){pid, start[1], report[0]};
}

static void
start_worker(struct worker child)
{
  require(write(child.start, "s", 1) == 1, "start worker");
  close(child.start);
}

static void
reap_worker(struct worker child, int expected_status)
{
  int status = -2;
  check("wait returns child PID", child.pid, wait(&status));
  check("child exit status", expected_status, status);
  close(child.report);
}

static void
stop_worker(struct worker child)
{
  check("kill returns success", 0, kill(child.pid));
  reap_worker(child, -1);
}

static void
test_tickets(void)
{
  check("default tickets", 10, self_sample().tickets);
  int valid[] = {1, 1000};
  for (int i = 0; i < sizeof(valid) / sizeof(valid[0]); i++) {
    printf("settickets(%d)\n", valid[i]);
    check("valid setter return", 0, settickets(valid[i]));
    check("stored ticket count", valid[i], self_sample().tickets);
  }
  int invalid[] = {0, -1, 1001};
  for (int i = 0; i < sizeof(invalid) / sizeof(invalid[0]); i++) {
    printf("settickets(%d)\n", invalid[i]);
    check("invalid setter return", -1, settickets(invalid[i]));
    check("retained ticket count", 1000, self_sample().tickets);
  }
}

static void
send_exec_sample(int fd)
{
  struct sample current = self_sample();
  require(write(fd, &current, sizeof(current)) == sizeof(current),
          "send exec sample");
}

static void
exec_worker(int fd)
{
  burn_for(BURN_TICKS);
  send_exec_sample(fd);

  // xv6 allows 16 file descriptors per process.
  char descriptor[] = {'0' + fd / 10, '0' + fd % 10, 0};
  char *args[] = {"lotterytest", "--after-exec", descriptor, 0};
  exec("/lotterytest", args);
  require(0, "exec lotterytest");
}

static void
test_fork_exec(void)
{
  require(settickets(50) == 0, "set parent tickets to 50");
  burn_for(BURN_TICKS);
  uint64 parent_ticks = self_sample().ticks;
  check_ticks("parent runtime preloaded", BURN_TICKS - 1, (uint64)-1,
              parent_ticks);

  struct worker child = spawn(exec_worker);
  snapshot();
  int slot = slot_for(child.pid);
  check("fork ticket inheritance", 50, info.tickets[slot]);
  check_ticks("fresh child runtime", 0, STARTUP_TICKS,
              info.runtime_ticks[slot]);
  start_worker(child);

  struct sample before, after;
  require(read(child.report, &before, sizeof(before)) == sizeof(before),
          "receive pre-exec sample");
  require(read(child.report, &after, sizeof(after)) == sizeof(after),
          "receive post-exec sample");
  check_ticks("child runtime preloaded before exec", BURN_TICKS - 1, (uint64)-1,
              before.ticks);
  check("pre-exec tickets", 50, before.tickets);
  check("exec preserves tickets", 50, after.tickets);
  check_ticks("exec preserves runtime", before.ticks, (uint64)-1, after.ticks);
  reap_worker(child, 0);
}

static void
run_worker(int fd)
{
  require(write(fd, "r", 1) == 1, "confirm CPU worker started");
  burn_for(200);
}

static void
exit_worker(int fd)
{
  (void)fd;
}

static void
test_runtime_and_reuse(void)
{
  struct worker runner = spawn(run_worker);
  struct worker sleeper = spawn(exit_worker);
  start_worker(runner);
  char token;
  require(read(runner.report, &token, 1) == 1, "observe CPU worker start");

  uint start = uptime();
  snapshot();
  uint64 running_before = info.runtime_ticks[slot_for(runner.pid)];
  uint64 sleeping_before = info.runtime_ticks[slot_for(sleeper.pid)];
  require(pause(SAMPLE_TICKS) == 0, "wait for runtime sample");
  snapshot();
  uint elapsed = (uint)uptime() - start;
  int runner_slot = slot_for(runner.pid);
  uint64 running_after = info.runtime_ticks[runner_slot];
  uint64 sleeping_after = info.runtime_ticks[slot_for(sleeper.pid)];
  check_ticks("running child runtime delta", SAMPLE_TICKS / 2, elapsed,
              running_after - running_before);
  check_ticks("pipe-blocked child runtime delta", 0, 1,
              sleeping_after - sleeping_before);

  stop_worker(runner);
  snapshot();
  check("reaped PID absent", -1, find_pid(runner.pid));
  check("freed slot inuse", 0, info.inuse[runner_slot]);
  check("freed slot PID", 0, info.pid[runner_slot]);
  check("freed slot tickets", 0, info.tickets[runner_slot]);
  check_ticks("freed slot runtime", 0, 0, info.runtime_ticks[runner_slot]);

  require(settickets(73) == 0, "set tickets for replacement child");
  struct worker replacement = spawn(exit_worker);
  snapshot();
  int replacement_slot = slot_for(replacement.pid);
  check("replacement reuses freed slot", runner_slot, replacement_slot);
  check("replacement tickets", 73, info.tickets[replacement_slot]);
  check_ticks("replacement runtime", 0, STARTUP_TICKS,
              info.runtime_ticks[replacement_slot]);
  start_worker(replacement);
  reap_worker(replacement, 0);

  // Keep the gate open until wait has reaped the killed sleeping child.
  stop_worker(sleeper);
  close(sleeper.start);
  snapshot();
  check("reaped sleeper PID absent", -1, find_pid(sleeper.pid));
}

int
main(int argc, char **argv)
{
  if (argc == 3 && strcmp(argv[1], "--after-exec") == 0) {
    send_exec_sample(atoi(argv[2]));
    exit(0);
  }

  test_tickets();
  check("unmapped getpinfo address", -1, getpinfo((struct pstat *)-1));
  check("null getpinfo address", -1, getpinfo(0));
  check("read-only getpinfo destination", -1,
        getpinfo((struct pstat *)(uint64)main));
  test_fork_exec();
  test_runtime_and_reuse();
  printf("lotterytest %s, %d failed checks\n", failures ? "FAIL" : "PASS",
         failures);
  exit(failures != 0);
}
