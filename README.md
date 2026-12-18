# CS-333 Module 08 · Lottery scheduler

Stage 1 owner Rudaina. Hiba owns Stage 2 and Aiman owns Stage 3.
Confirm section, group ID, full names, CMS IDs and instructor revision before submission.

Provisional baseline [MIT xv6-RISC-V](https://github.com/mit-pdos/xv6-riscv/commit/f780d7850765d74cbdcd1fff4b822d8829f7c9bd)
from the clean Assignment 1 riscv branch. Local main marks that baseline.
See LICENSE and the original README for upstream attribution.
Tested under Ubuntu 24.04.5 LTS on WSL with riscv64-unknown-elf-gcc 13.2.0,
QEMU 8.2.2, GNU make, Perl, bc and host C compiler.

## Reproduce

From the project xv6-riscv directory on feature/lottery-scheduler run

```sh
make clean
make qemu CPUS=1
```

At the xv6 shell run

```text
echo lottery
ls
tickettest
usertests preempt
usertests exectest
usertests forkfork
tickettest
```

Exit with Ctrl-A then x. Run `make qemu` and repeat for the original
three-CPU smoke check. Use one CPU for scheduling experiments.
See [handover and captured results](docs/stage1/HANDOVER.md).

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
the lock and starts a new draw. Timer handling and quantum are unchanged.
Tickets change selection probability, never slice length.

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
