# CS-333 Module 08 · Lottery scheduler

CS-333 Operating Systems, Fall 2026 · CS-14-C · Gp-C2 · Module 08

| Member | CMS ID | Responsibility |
|---|---|---|
| Rudaina Aamir | 509533 | Lottery scheduler, settickets, integration |
| Hiba Rafique | 501846 | CPU accounting, getpinfo, correctness tests |
| Aiman Ahmad | 522128 | CPU-share benchmark, experiments and analysis |

The project starts from [MIT xv6-RISC-V](https://github.com/mit-pdos/xv6-riscv/commit/f780d7850765d74cbdcd1fff4b822d8829f7c9bd)
from the clean Assignment 1 riscv branch. Rudaina's Stage 2 handover records
instructor approval of that baseline and the Stage 1 merge at `804b035a`.
See LICENSE and the original README for upstream attribution.

See the [Stage 2 handover](docs/stage2/HANDOVER.md) for CPU tick accounting,
`getpinfo()`, and `lotterytest`.

Stages 1 and 2 were verified on Ubuntu 24.04.5 LTS, WSL2 6.6.87.1-microsoft-standard-WSL2,
riscv64-unknown-elf-gcc 13.2.0, QEMU 8.2.2 and GNU Make 4.3.
The build also uses Perl, bc and a host C compiler.

Stage 3 used Ubuntu 26.04 LTS, RISC-V GCC 14.2.0, QEMU 10.2.1 and GNU Make 4.4.1.
See the [benchmark environment](docs/stage3/environment.txt). The recorded base
c4ee161 predates the benchmark. Use the integrated tree at 871c27b or later to
include the benchmark and GCC warning fix.

## Reproduce

From the project xv6-riscv directory run

```sh
make clean
make qemu CPUS=1
```

At the xv6 shell run

```text
echo lottery
ls
tickettest
lotterytest
usertests preempt
usertests exectest
usertests forkfork
tickettest
lotterytest
usertests
```

Exit with Ctrl-A then x. For three-CPU compatibility checks, use `make qemu`
and run `tickettest` and `usertests`. Use `make qemu CPUS=1` for
`lotterytest` and controlled experiments.
The final bare `usertests` runs the full suite including slow tests.
When comparing with the original xv6 baseline, skip tickettest, lotterytest and lotterybench.
See [handover and captured results](docs/stage1/HANDOVER.md).

## Reproduce the CPU-share experiments

Boot with `make qemu CPUS=1`. At the xv6 prompt run the first command in
two separate boots. In the second boot, run the regression suite above
before the second command. This gives 26 trials across both ticket ratios.

```text
lotterybench
lotterybench 1000 3
```

The arguments are the interval in ticks and trials per ratio (1–20).
The defaults are 300 ticks and five trials. Three CPU-bound children
start together with 100/100/100 or 100/200/300 tickets. The parent reads
`getpinfo()` before and after sleeping. Each share is the child's increase
in runtime ticks divided by the sum of all three increases. Pool raw ticks
across trials at each interval to reproduce the report table.

| Tickets | Expected | 10 trials at 300 ticks | 3 trials at 1,000 ticks |
|---|---|---|---|
| 1:1:1 | 33.3%, 33.3%, 33.3% | 32.9%, 33.3%, 33.8% | 33.8%, 33.1%, 33.1% |
| 1:2:3 | 16.7%, 33.3%, 50.0% | 15.9%, 32.2%, 51.9% | 16.1%, 34.4%, 49.5% |

The longer trials had lower average absolute error. Random draws and
one-tick resolution make short runs more variable. A positive ticket
count gives a chance at every eligible draw but no maximum wait.

See [first boot](docs/stage3/stage3_run1.log), [second boot including
the long trials](docs/stage3/stage3_run2.log) and the [CPU-share chart](docs/stage3/Stage3_CPU_share_chart.png).

## CPU accounting and checks

Both timer paths in `kernel/trap.c` charge one tick to the running
process before preemption. A child starts at zero and exec preserves
the counter. Syscall 24, `getpinfo()`, copies out a snapshot defined in
`kernel/pstat.h`. Each row is locked separately, so match processes by PID.
The [Stage 2 verification record](docs/stage2/verification.txt) documents
the checks. Expect 7/7 for tickettest, 42/42 for lotterytest on one CPU
and ALL TESTS PASSED for the full usertests suite.

## What changed

* kernel/param.h and kernel/proc.h define the range 1–1000, default 10
  and per-process int tickets protected by p->lock.
* kernel/proc.c sets the default in allocproc and clears it in freeproc.
  kfork reads the parent's weight under lock before allocating the child,
  then copies it under the child lock before publication. kexec replaces
  the address space of the same process, so kernel/exec.c needs no change.
* user/user.h and user/usys.pl expose int settickets(int) and generate the
  stub. kernel/syscall.h and kernel/syscall.c route syscall 23 to
  sys_settickets in kernel/sysproc.c. argint reads the signed argument.
  Invalid requests return -1 before writing. Valid requests update only
  the caller under lock and return 0.
* Makefile registers user/tickettest.c and quotes CURDIR for WSL paths
  containing spaces. The test prints expected and actual results and exits
  nonzero on failure.

## One scheduling round in kernel/proc.c

The scheduler enables then disables interrupts as upstream does. With
interrupts off it sums only RUNNABLE tickets, taking one process lock at
a time. At most 64 × 1000 tickets fit easily in uint32. Zero total takes
the existing wfi path. Otherwise drawticket picks an index below total.
The second scan chooses the first runnable process whose cumulative
weight exceeds the index. With 10, 20 and 30 tickets, index 23 belongs
to the second process (10–29).

The winning lock covers the RUNNING transition and swtch handoff. On
return the scheduler restores intena to zero, clears c->proc, releases
the lock and starts a new draw. Stage 2 accounts timer ticks before preemption and
retains the existing timer interval. Tickets change selection probability.

random32 uses uint32 Xorshift32 seeded once with 2463534242U and XOR
shifts left 13, right 17 and left 5. A dedicated spinlock serializes
draws without holding any process lock. The nonzero cycle has M =
4294967295 values. Subtracting one gives 0 through M−1. Rejecting
values at or above M − (M % total) leaves a multiple of total, so
each remainder has equally many representatives. A fixed seed makes
the stream repeatable, though interrupt timing can change the schedule.

On one CPU the runnable set is stable across the scans. On multiple
CPUs it can change. The second scan rechecks eligibility under lock,
preventing duplicate dispatch. A missed draw triggers a fresh round.
The scans do not provide an atomic multicore snapshot, so exact multicore
probabilities are unspecified. Two scans cost O(NPROC) and the shared
generator can contend. Lottery scheduling gives no bounded waiting time.

## Stage 1 verification on 18 December 2026

| Kernel | CPUS | Standard disk | QEMU snapshot repeat |
|---|---:|---:|---:|
| Baseline | 1 | 74/74 | 74/74 |
| Lottery | 1 | 74/74 | 74/74 |
| Baseline | 3 | 74/74 | 74/74 |
| Lottery | 3 | 74/74 | 74/74 |

All eight full runs returned to the shell with ALL TESTS PASSED.
Each lottery guest also passed all seven tickettest checks twice.
Four earlier snapshot launches failed before boot because /var/tmp was
read-only. A writable TMPDIR resolved that host error.
See [original logs and methods](docs/stage1/review/README.md) and the
[historical code review](docs/stage1/review/STAGE1_REVIEW.md).

* The period check confirmed 2^32−1 states. A host check covered all
  64,000 possible positive totals. Forcing the largest raw value triggered
  rejection for 63,985 totals and acceptance for the remaining 15.
* GDB showed default 10, retention of 1000 after invalid requests, child
  inheritance of 1000, preservation of an injected 37 through exec, and
  cleanup to zero followed by reallocation at 10.
* The lock and interrupt audit found no unprotected ticket access, lock
  leak or change to timer-driven preemption. The winning process lock
  alone crosses swtch. The PRNG lock is released before the second scan.

These checks cover functional behavior. They do not measure CPU shares
or rule out every multicore interleaving. See the handover for stage ownership.
