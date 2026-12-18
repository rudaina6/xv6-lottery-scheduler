# Rudaina → Hiba · Stage 1

Tested implementation `11c8a7ffff5e4236fd45e1e69ee60980d8c1bab4`.
Local feature/lottery-scheduler only. Review and approval for sharing
and integration are pending. Confirm the instructor baseline before
integration. If it differs, reconcile syscall IDs and scheduler hooks
and repeat verification. Rudaina owns scheduler follow-up fixes.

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
These are targeted regressions. The full suite and CPU shares were
not tested.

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

## Scope and attribution

Rudaina supplied the documents, requirements, source and workflow
decisions. OpenAI Codex performed the repository setup, code edits,
build troubleshooting, QEMU tests, debugger checks and documentation
under her direction. Personal review and independent reproduction by
Rudaina remain pending. Design inputs were the CS333 Project Handout
and Lottery Scheduler Technical Work Division, including its PRNG
algorithm. The original CPU default and local-only workflow follow
Rudaina's explicit instructions.

After approved integration, Hiba should repeat the one-CPU checks,
keep syscall 23 reserved and verify ticket state through her future
getpinfo implementation. CPU accounting and snapshot tests remain
Stage 2. Aiman's experiments and analysis remain Stage 3. Run make
clean before final source packaging.
