#include "kernel/types.h"
#include "user/user.h"

static int
check(int n, int expected)
{
  int actual = settickets(n);
  printf("settickets(%d) expected=%d actual=%d %s\n", n, expected, actual,
         actual == expected ? "PASS" : "FAIL");
  return actual != expected;
}

int
main(void)
{
  int failures = check(50, 0);
  failures += check(1, 0);
  failures += check(1000, 0);
  failures += check(0, -1);
  failures += check(-1, -1);
  failures += check(1001, -1);

  int pid = fork();
  if (pid == 0)
    exit(settickets(10) == 0 ? 0 : 1);

  int status = -1;
  int reaped = pid > 0 ? wait(&status) : -1;
  int ok = pid > 0 && reaped == pid && status == 0;
  printf("fork/wait expected=child exit 0 actual=pid %d wait %d exit %d %s\n",
         pid, reaped, status, ok ? "PASS" : "FAIL");
  exit(failures || !ok);
}
