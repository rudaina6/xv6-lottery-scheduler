# Rudaina → Hiba · Stage 1

Tested implementation `11c8a7ffff5e4236fd45e1e69ee60980d8c1bab4`.
The local branch is `feature/lottery-scheduler`. Review covered `9271cbb`
plus one trailing blank line since restored to the committed version.
Use `git rev-parse feature/lottery-scheduler` for the current tip including
the evidence. Local main still points to the provisional baseline
`f780d7850765d74cbdcd1fff4b822d8829f7c9bd`. Instructor approval is
unconfirmed. Sharing and integration require authorization.
Confirm the instructor baseline before
integration. If it differs, reconcile syscall IDs and scheduler hooks
and repeat verification. Rudaina owns scheduler follow-up fixes.

## Build and test

Verified environment: Ubuntu 24.04.5 LTS, WSL2 6.6.87.1-microsoft-standard-WSL2,
riscv64-unknown-elf-gcc 13.2.0, QEMU 8.2.2, GNU Make 4.3.

From the repository root on the feature branch run `make clean` followed
by `make qemu CPUS=1`. Use one CPU for every controlled experiment.
In xv6 run

```text
echo lottery
ls
tickettest
usertests preempt
usertests exectest
usertests forkfork
tickettest
usertests
```

Wait for the final shell prompt. Exit with Ctrl-A then x. Repeat with
`make qemu` for the unchanged default of three CPUs. On a baseline
checkout omit tickettest. Use separate images for independent comparisons.

## Files and scheduling contract

| Files | Stage 1 changes |
|---|---|
| kernel/param.h, kernel/proc.h | Default 10, inclusive range 1–1000, int tickets |
| kernel/proc.c | Allocation, fork inheritance, cleanup, PRNG and two-pass lottery |
| kernel/sysproc.c | Signed validation and caller-only setter under p->lock |
| kernel/syscall.h, kernel/syscall.c | SYS_settickets occupies **23** and dispatches to sys_settickets |
| user/user.h, user/usys.pl | Public declaration and generated syscall stub |
| Makefile, user/tickettest.c | Quote build paths, register and implement smoke test |
| README.md, docs/stage1/ | Reproduction, handover, review and evidence |

In scheduler(), interrupts stay disabled across both scans. Each scan
locks one process at a time. Sum RUNNABLE tickets, idle with wfi for zero,
otherwise draw an index from zero through total minus one. Select the
first RUNNABLE process whose cumulative weight exceeds that index.
Hold its lock through the RUNNING transition and swtch handoff.
On return reset intena, clear c->proc, release and start a fresh round.

The audit found every ticket access protected by the owning p->lock.
kfork releases the parent lock before allocating the child. rng_lock
serializes shared PRNG updates and redraws without nesting process locks.
The interrupt enable/disable sequence, timer yield paths and quantum
match the baseline. On multiple CPUs, changing eligibility between scans
can shift probabilities or leave no winner. A miss retries. Locked
revalidation prevents double dispatch. Finite runs cannot prove every
interleaving safe or guarantee bounded waiting.

## Verification on 18 December 2026

The original make invocation split the path at spaces in GCC's
-ffile-prefix-map. The unchanged baseline built with the command-line
override `make qemu 'DETFLAGS=-ffile-prefix-map="$(CURDIR)"=.'`
after prebuilding kernel/kernel and fs.img with the same override.
[Baseline console](baseline.txt) shows three CPUs, shell, echo baseline
and ls. Both builds emitted the existing RWX linker warnings for
kernel/kernel and user/_forktest.

After make clean, the modified kernel built and booted with make qemu
CPUS=1 and subsequently make qemu. See [one CPU](one-cpu.txt) and
[three CPUs](three-cpu.txt) for captured commands and console output.

| Check | Expected | One CPU | Three CPUs |
|---|---|---|---|
| echo lottery and ls | echo prints lottery, ls lists tickettest | echo printed lottery, ls listed tickettest | echo printed lottery, ls listed tickettest |
| settickets(50), (1), (1000) | 0 each | 0 each | 0 each |
| settickets(0), (-1), (1001) | -1 each | -1 each | -1 each |
| fork/wait | matching PID, exit 0 | 6 then 420, exit 0 | 6 then 420, exit 0 |
| preempt, exectest, forkfork | OK each | all OK | all OK |

Each configuration passed all seven tickettest checks twice, before
and after the three named usertests. No panic or hang was observed.
The subsequent [review archive](review/README.md) contains the full
unfiltered usertests comparisons, including slow tests.

| Kernel | CPUS | Standard disk | QEMU snapshot repeat |
|---|---:|---:|---:|
| Baseline | 1 | 74/74 | 74/74 |
| Lottery | 1 | 74/74 | 74/74 |
| Baseline | 3 | 74/74 | 74/74 |
| Lottery | 3 | 74/74 | 74/74 |

All eight completed suites passed. The archive separates four pre-boot
snapshot failures from successful retries. CPU shares remain unmeasured.
The [review](review/STAGE1_REVIEW.md) confirmed the Xorshift32 period
2^32−1 for seed 2463534242U and shifts 13, 17, 5. Subtract one, reject
values at or above M − (M mod total) for M = 4294967295, then take the
remainder. This leaves equally many representatives per ticket.
The host harness checked totals 1–64000. A forced maximum output
redrew for 63,985 totals and was accepted for 15.

## Direct state verification

GDB used a stdio pipe because the environment denied socket creation.
On one CPU, break at kexec entry and kernel/exec.c line 140, inspect
cpus[0].proc->tickets there and at sys_settickets entry, and inspect
p->tickets at kernel/proc.c line 176 during tickettest.

* [Unmodified state](gdb.txt) showed the expected default 10, then
  50, 1 and 1000. All invalid calls saw 1000 and the child still had
  1000 before its own first setter. Both cleanup stops showed zero.
* [Separate debugger experiment](gdb-37.txt) set
  `set cpus[0].proc->tickets = 37` at kexec entry for PID 3 on a fresh
  boot with tickettest as the first command. Expected and observed 37
  at exec return and the first setter. This injection affected guest
  RAM only.

The [slot reuse trace](review/checks/reuse.log) showed slots 2 and 3
cleared to zero, then allocated at 10 for new PIDs. Both children had
1000 before their own first setter.

## Integration and remaining work

1. After authorized integration, verify that the agreed main revision
   contains Stage 1 and rerun the one-CPU checks. Start Hiba's
   `feature/cpu-accounting` from that integrated revision.
2. Hiba owns runtime accounting, getpinfo and correctness tests. Inspect
   kernel/trap.c in usertrap (lines 84–86) and kerneltrap (156–158).
   Count each recognized timer interrupt once for a current RUNNING
   process before yield, including both user and kernel execution.
   Skip idle time. Release the process lock before yield and avoid
   recursively acquiring it. Counting lottery wins would overcount
   short dispatches. Reserve a new unused syscall ID after rechecking
   kernel/syscall.h. Keep 23 for settickets.
3. Aiman owns synchronized workloads, repeated equal and 1:2:3 trials,
   CPU-share analysis and graphs after Stage 2 validation.

## Scope and attribution

Rudaina supplied the documents, requirements, source and workflow
decisions. OpenAI Codex performed the repository setup, code edits,
build troubleshooting, QEMU tests, debugger checks and documentation
under her direction. Personal review and independent reproduction by
Rudaina remain pending. Design inputs were the CS333 Project Handout
and Lottery Scheduler Technical Work Division, including its PRNG
algorithm. The original CPU default and local-only workflow follow
Rudaina's explicit instructions.

Codex also performed the source review, regression comparisons,
evidence checks and documentation finalization. Rudaina approved
the hygiene and documentation changes. Run make clean in a packaging
copy before final submission.
