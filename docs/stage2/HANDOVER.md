# Stage 2 CPU accounting

Hiba Rafique owns Stage 2. It starts from the local `main` revision
`285a94420490f742e88fec164d2601f4ded8ca93`. That revision includes Rudaina's
Stage 1 merge `804b035acaf8c67b7f6ee98494892f001c831380` and a later formatting
merge. The diff between the two revisions contains only whitespace changes.

## Interface for Stage 3

Include `kernel/types.h`, `kernel/param.h`, `kernel/pstat.h` and `user/user.h`
in that order. The interface is `int getpinfo(struct pstat *info)` (syscall 24).
It returns 0 after copying a snapshot to the caller, or −1 on an allocation or
destination failure. Use the snapshot only after a successful call.

The RV64 snapshot occupies 1,280 bytes and contains four arrays of length
`NPROC` (64) in this order.

| Field | Type | Meaning |
| --- | --- | --- |
| `inuse` | `int` | 1 for an occupied slot, including a zombie awaiting reap, and 0 otherwise |
| `pid` | `int` | PID of the occupant |
| `tickets` | `int` | Current lottery weight |
| `runtime_ticks` | `uint64` | Timer interrupts charged to this process since its allocation |

Every field in an unused slot is zero. Match slots by `inuse[i] && pid[i] == pid`
on each read. The kernel holds each slot's process lock while copying its fields
and releases it before sampling another slot or copying data to userspace.
Different slots can be sampled at different times. Take the final snapshot
before killing and reaping benchmark children.

User-mode and kernel-mode timer traps charge the current process once if it is
`RUNNING`. Spinlocks disable local interrupts before acquisition, so the timer
handler can acquire the process lock and release it before yielding. Idle time
and time blocked in sleep or wait accrue no process ticks. A child inherits its
parent's tickets and starts at zero runtime. Exec keeps the process's counter and
ticket weight. Reaping clears both fields before returning the slot for reuse.

Build with `make clean` and `make qemu CPUS=1`. `settickets(int)` uses syscall
23, the default weight is 10, and the valid range is 1–1000. The Xorshift32
seed is `2463534242U`. The runtime counter samples execution at timer
interrupts. Compare counter deltas by PID and record elapsed `uptime()`
separately. On multiple harts, per-process accounting uses each hart's timer
whereas global `uptime()` increments on hart 0. Use a single hart for the
controlled Stage 3 experiments.

## Verification

The Stage 1 smoke run passed all seven ticket checks. On Stage 2 with one
CPU, `tickettest` passed 7/7 twice and `lotterytest` passed 42/42 twice.
The `preempt`, `exectest` and `forkfork` regressions passed individually,
and the full suite passed 74/74. The logs preserve guest output with trailing
terminal whitespace trimmed. The build environment and image hashes are in
[verification.txt](verification.txt). See the [Stage 1 smoke transcript](baseline-one-cpu.txt)
and [Stage 2 single-CPU transcript](qemu-one-cpu.txt).

The three-CPU compatibility run also passed both `tickettest` runs, all
three targeted regressions, and the full 74-test suite. See the
[three-CPU transcript](qemu-three-cpu.txt).

Run these commands in the xv6 shell on one CPU. The full `usertests` invocation
includes both the quick and slow groups.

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

`lotterytest` checks both syscall return values and observable process state.
Its children signal readiness through a pipe, and the parent verifies fork,
exec, runtime deltas, kill/wait, and slot reuse. It allows up to two startup
ticks in a newly observed child. Run it as a fresh command from the ordinary
xv6 shell, with other workloads stopped.

The [GDB trace](gdb-timer-paths.txt) observed one increment in each running
process timer path. The idle trap entered accounting without a current
process and returned zero. To repeat the trace, run `make qemu-gdb CPUS=1`,
then open `gdb-multiarch -nx kernel/kernel` in another terminal. Use the port
printed by `make print-gdbport`.

```text
target remote 127.0.0.1:PORT
source docs/stage2/trace-ticks.py
continue
```

Run `echo lottery` in the guest when the shell appears. The trace stops once
it records the user trap, kernel trap, and idle return paths.

## Contributions and AI disclosure

Rudaina supplied the Stage 1 scheduler and ticket syscall. Hiba's Stage 2 scope
covers timer accounting, the shared process snapshot ABI, and correctness tests.
OpenAI Codex implemented and reviewed the Stage 2 changes, prepared the test
harness, and wrote this handover at Hiba's request. The Stage 3 benchmark,
measurements, and analysis belong to Aiman.
