// lotterybench: Stage 3 CPU-share benchmark for the xv6 lottery scheduler.
//
// For each scenario, forks CPU-bound children with fixed ticket counts,
// releases them together through a pipe, samples getpinfo() before and
// after a fixed interval, and reports each child's share of the measured
// timer ticks against its expected share tickets_i / sum(tickets).
//
// Usage (inside xv6, run with CPUS=1):
//   lotterybench [interval_ticks] [trials]
// Defaults: 300 ticks per trial, 5 trials per scenario.

#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/param.h"
#include "kernel/pstat.h"
#include "user/user.h"

#define MAXCHILD       3
#define MAXTRIALS      20
#define DEFAULT_TICKS  300
#define DEFAULT_TRIALS 5
#define PARENT_TICKETS 1000

struct scenario {
  char *name;
  int n;
  int tickets[MAXCHILD];
};

static struct scenario scenarios[] = {
  {"1:1:1", 3, {100, 100, 100}},
  {"1:2:3", 3, {100, 200, 300}},
};

#define NSCEN ((int)(sizeof(scenarios) / sizeof(scenarios[0])))

// Kept global: two 1,280-byte snapshots are too large for comfort on
// xv6's one-page user stack.
static struct pstat before;
static struct pstat after;

// share[s][trial][child] in permille (parts per thousand).
static int share[NSCEN][MAXTRIALS][MAXCHILD];

static int
find_slot(struct pstat *ps, int pid)
{
  for (int i = 0; i < NPROC; i++)
    if (ps->inuse[i] && ps->pid[i] == pid)
      return i;
  return -1;
}

static void
spin(void)
{
  volatile uint64 x = 0;
  for (;;)
    x++;
}

// Prints a permille value as a percentage with one decimal place.
static void
print_pct(int permille)
{
  if (permille < 0) {
    printf("-");
    permille = -permille;
  }
  printf("%d.%d%%", permille / 10, permille % 10);
}

static void
kill_all(int *pids, int n)
{
  for (int i = 0; i < n; i++)
    if (pids[i] > 0)
      kill(pids[i]);
  for (int i = 0; i < n; i++)
    if (pids[i] > 0)
      wait(0);
}

// Runs one trial. Returns 0 on success, -1 on a setup or measurement failure.
static int
run_trial(int s, int trial, int interval)
{
  struct scenario *sc = &scenarios[s];
  int ready[2], start[2];
  int pids[MAXCHILD];
  int delta[MAXCHILD];
  int n = sc->n;

  for (int i = 0; i < n; i++)
    pids[i] = 0;

  if (pipe(ready) < 0 || pipe(start) < 0) {
    printf("lotterybench: pipe failed\n");
    return -1;
  }

  for (int i = 0; i < n; i++) {
    int pid = fork();
    if (pid < 0) {
      printf("lotterybench: fork failed\n");
      close(start[1]);
      kill_all(pids, i);
      return -1;
    }
    if (pid == 0) {
      char c = 'r';
      char b;
      close(ready[0]);
      close(start[1]);
      if (settickets(sc->tickets[i]) < 0)
        exit(2);
      write(ready[1], &c, 1);
      close(ready[1]);
      read(start[0], &b, 1); // blocks until the parent closes start[1]
      close(start[0]);
      spin();
    }
    pids[i] = pid;
  }

  close(ready[1]);
  close(start[0]);

  // Wait until every child has set its tickets.
  int got = 0;
  char c;
  while (got < n && read(ready[0], &c, 1) == 1)
    got++;
  close(ready[0]);
  if (got != n) {
    printf("lotterybench: only %d of %d children became ready\n", got, n);
    close(start[1]);
    kill_all(pids, n);
    return -1;
  }

  // Release all children at once, then measure.
  close(start[1]);
  int t0 = uptime();
  if (getpinfo(&before) < 0) {
    printf("lotterybench: getpinfo failed\n");
    kill_all(pids, n);
    return -1;
  }
  pause(interval);
  if (getpinfo(&after) < 0) {
    printf("lotterybench: getpinfo failed\n");
    kill_all(pids, n);
    return -1;
  }
  int t1 = uptime();

  int sum = 0;
  for (int i = 0; i < n; i++) {
    int a = find_slot(&before, pids[i]);
    int b = find_slot(&after, pids[i]);
    if (a < 0 || b < 0) {
      printf("lotterybench: pid %d missing from snapshot\n", pids[i]);
      kill_all(pids, n);
      return -1;
    }
    delta[i] = (int)(after.runtime_ticks[b] - before.runtime_ticks[a]);
    sum += delta[i];
  }

  kill_all(pids, n);

  if (sum <= 0) {
    printf("lotterybench: children received no ticks\n");
    return -1;
  }

  printf("  trial %d: elapsed %d ticks, measured %d ticks\n", trial + 1,
         t1 - t0, sum);
  for (int i = 0; i < n; i++) {
    share[s][trial][i] = (delta[i] * 1000 + sum / 2) / sum;
    printf("    child %d (pid %d, %d tickets): %d ticks, share ", i + 1,
           pids[i], sc->tickets[i], delta[i]);
    print_pct(share[s][trial][i]);
    printf("\n");
  }
  return 0;
}

static void
summarize(int s, int trials)
{
  struct scenario *sc = &scenarios[s];
  int total = 0;

  for (int i = 0; i < sc->n; i++)
    total += sc->tickets[i];

  printf("  summary %s over %d trials:\n", sc->name, trials);
  for (int i = 0; i < sc->n; i++) {
    int expected = (sc->tickets[i] * 1000 + total / 2) / total;
    int sumv = 0, minv = 1000, maxv = 0, abserr = 0;
    for (int t = 0; t < trials; t++) {
      int v = share[s][t][i];
      sumv += v;
      if (v < minv)
        minv = v;
      if (v > maxv)
        maxv = v;
      abserr += (v > expected) ? v - expected : expected - v;
    }
    int mean = (sumv + trials / 2) / trials;
    printf("    child %d (%d tickets): expected ", i + 1, sc->tickets[i]);
    print_pct(expected);
    printf(", mean ");
    print_pct(mean);
    printf(", min ");
    print_pct(minv);
    printf(", max ");
    print_pct(maxv);
    printf(", mean abs error ");
    print_pct((abserr + trials / 2) / trials);
    printf("\n");
  }
}

int
main(int argc, char *argv[])
{
  int interval = DEFAULT_TICKS;
  int trials = DEFAULT_TRIALS;

  if (argc > 1)
    interval = atoi(argv[1]);
  if (argc > 2)
    trials = atoi(argv[2]);
  if (interval <= 0 || trials <= 0 || trials > MAXTRIALS) {
    printf("usage: lotterybench [interval_ticks>0] [trials 1-%d]\n", MAXTRIALS);
    exit(1);
  }

  // A high parent weight lets the parent run promptly after sleep() so the
  // second snapshot is taken close to the end of the interval.
  if (settickets(PARENT_TICKETS) < 0) {
    printf("lotterybench: settickets(%d) failed\n", PARENT_TICKETS);
    exit(1);
  }

  printf("lotterybench: %d ticks per trial, %d trials per scenario\n", interval,
         trials);

  for (int s = 0; s < NSCEN; s++) {
    printf("scenario %s\n", scenarios[s].name);
    for (int t = 0; t < trials; t++) {
      if (run_trial(s, t, interval) < 0) {
        printf("lotterybench: FAIL in scenario %s trial %d\n",
               scenarios[s].name, t + 1);
        exit(1);
      }
    }
    summarize(s, trials);
  }

  printf("lotterybench: done\n");
  exit(0);
}