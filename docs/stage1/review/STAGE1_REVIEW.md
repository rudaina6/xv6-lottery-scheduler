# Stage 1 review · CS-333 Module 08 · 18 December 2026

## Executive summary

**READY WITH MINOR FIXES** for technical review by Hiba. **Do not start Stage 2 from current main.** That branch still points to upstream xv6. The lottery implementation is on feature/lottery-scheduler. All eight full-suite runs passed 74 of 74 tests. No scheduler, syscall or synchronization defect was identified in this review. The remaining items concern integration, revision approval, documentation and one whitespace edit. No code change is recommended for lottery selection.

Reviewed the original project handout (sections 3–6 and Module 08) and Lottery Scheduler Technical Work Division (agreed decisions, Stage 1, acceptance and shared workflow). Both DOCX paragraph extractions matched the previously read texts. The explicit instructions to retain three CPUs by default and avoid integration take precedence over conflicting team-plan steps. No instructor revision was independently confirmed.

| Source | Revision |
|---|---|
| Provisional baseline, main and riscv | `f780d7850765d74cbdcd1fff4b822d8829f7c9bd` |
| Implementation | `11c8a7ffff5e4236fd45e1e69ee60980d8c1bab4` |
| Reviewed feature tip including evidence | `9271cbb3eecd0f558dc53ee5ec664fac136ca0bd` |
| Current files | Feature tip plus one unstaged blank line |

## Findings and recommended actions

Line references use the current tree unless explicitly marked baseline. Git branch positions are repository metadata. Document references identify where the corresponding workflow is described.

**Critical and High** — None identified.

**Medium · Verified integration dependency** — `docs/stage1/HANDOVER.md:3–7,63–65`, `README.md:6–7,14`. Local main lacks the entire feature. There is no configured remote. The recorded implementation hash is correct but checking out that hash alone omits the handover and test logs. Hiba should use the reviewed feature tip for inspection. Before development, confirm the instructor revision, obtain approval for integration, then give Hiba the integrated SHA and repeat the one-CPU checks. If the baseline changes, recheck syscall allocation, timer hooks and scheduler invariants before relying on these results. No push or merge was performed.

**Low · Verified dirty working tree** — `user/tickettest.c:34`. The only unstaged difference is a trailing empty line after the closing brace. The committed diff passes git diff --check, the working diff fails it. Remove only that line after approval or distribute the committed snapshot. Independent clean builds produced byte-identical kernel and tickettest executables.

**Low · Verified documentation gaps** — `README.md:3–10`, `docs/stage1/HANDOVER.md:31–41,54–61`. Section, group ID, full names, CMS IDs and approved baseline are still outstanding for submission. The full-suite statement is accurate for the old test session. Add the new results separately when approved. Include the reviewed tip, approved integration SHA when available, and a repeatable debugger invocation if the team wants to reproduce the traces. Retain the accurate Codex attribution. Update Rudaina's personal verification record only with work she actually performed. Screenshot collection alone does not establish independent code review.

**Informational · Intentional configuration deviation** — `Makefile:64,154,175–179`, `README.md:16–34`. The team document requests a default of one. The explicit project instruction preserves the upstream default of three. Keep that setting and specify CPUS=1 for experiments. The only other Makefile adjustments register tickettest and quote the debug path for spaces. Both are justified.

**Informational · Theoretical multicore limitation** — `kernel/proc.c:482–520`, `README.md:77–82`. Other CPUs can remove runnable weight or introduce new weight between scans. If 10 tickets are counted and another 10 appear earlier in table order, the new entry can capture all ten indices in that draw. If weight disappears, an index can miss all entries. Retry is safe. This is a possible distribution change, not evidence of duplicate dispatch or an unprotected data race. Retain the single-CPU measurement rule. An atomic multicore lottery is outside scope.

**Informational · Test boundary** — `user/tickettest.c:5–32`, `docs/stage1/gdb.txt:12–20`, `docs/stage1/gdb-37.txt:10–12`. The smoke test checks return codes and child completion. It cannot directly read stored tickets. The separate traces support lifecycle correctness. Keep observable per-process assertions for Hiba's stage. Do not infer proportional CPU shares from passing functional tests.

## Requirement checklist

PASS means verified by inspection or execution as indicated. PARTIAL marks a pending dependency or a deliberate difference from the written plan. FAIL identifies an unmet check.

| Stage 1 requirement | Result | Evidence |
|---|---|---|
| Separate local repository and requested branch | PASS | Independent Git history and feature ref |
| Preserve Assignment 1 | PASS | Clean tracked tree and expected HEAD at inspection |
| Instructor-approved revision | PARTIAL | Provisional SHA recorded, approval outstanding |
| Original kernel builds, boots and runs shell | PASS | Fresh baseline runs below |
| Preserve upstream CPU default and use one CPU for controlled work | PASS | Makefile:175–179 and single-CPU traces |
| Team document's default of one | PARTIAL | Explicitly superseded by user instruction |
| Constants 10, 1 and 1000 | PASS | kernel/param.h:1–4 |
| Per-process int under process lock | PASS | kernel/proc.h:85–91 |
| Initialize before publication | PASS | kernel/proc.c:118–143,234–236 |
| Fork inherits parent weight | PASS | kernel/proc.c:272–288,306–314 and GDB |
| Exec preserves weight | PASS | kernel/exec.c:126–140 and recorded 37-ticket experiment |
| Cleanup, failure paths and reuse | PASS | kernel/proc.c:134–145,161–176,283–284,410–412 and GDB |
| Static Xorshift32, seed, unsigned width and shifts | PASS | kernel/proc.c:15–16,433–441 and kernel/types.h:7 |
| Nonzero-domain unbiased reduction | PASS | kernel/proc.c:443–457 and arithmetic checks below |
| Shared PRNG synchronized | PASS | kernel/proc.c:55,451–455 |
| Only RUNNABLE tickets summed and selected | PASS | kernel/proc.c:482–500 |
| One winner per successful round, fresh draw after dispatch | PASS | kernel/proc.c:500–520 |
| Safe idle and missed-draw retry | PASS | kernel/proc.c:489–492,514–520 |
| Interrupt sequence and winner lock across switch | PASS | kernel/proc.c:479–480,504–515 |
| Preserve timer, quantum and existing lifecycle | PASS | Unchanged trap, start, swtch and exec files, regressions below |
| Signed caller-only setter, bounds and rejection without mutation | PASS | kernel/sysproc.c:114–127 |
| Unique number and complete syscall path | PASS | kernel/syscall.h:2–24 and dispatch audit below |
| Smoke test registered with expected, actual, PASS/FAIL and failure exit | PASS | Makefile:154 and user/tickettest.c:5–32 |
| Both boundaries, ordinary value, three invalid values, fork/wait | PASS | Repeated runs on one and three CPUs |
| Reproducible instructions, design, evidence, AI disclosure | PASS | README.md:6–82 and docs/stage1/HANDOVER.md:9–67 |
| No premature accounting, getpinfo, benchmark or graphs | PASS | Complete 17-file diff, no changes in timer paths |
| Clean working diff | FAIL | user/tickettest.c:34 only |
| Local commits and review | PASS | Two commits and this external review |
| Merged main and shared handover | PARTIAL | Awaiting approval, no remote actions |
| Final submission metadata | PARTIAL | README.md:3–7, team details outstanding |

The final ZIP, PDF, group contribution table, tick-based equal and 1:2:3 comparisons and repeated experiments belong to the completed group project. Their absence is expected at Stage 1.

## Technical audit

### Selection and bounds

At `kernel/proc.c:482–520` both passes check state under the corresponding lock. Sleeping, running, zombie, used and unused entries add zero. Each pass visits at most 64 slots once. Positive tickets cap either sum at 64,000, far below the uint32 limit. Zero skips drawticket entirely. With stable weights and prefix sums S, the first prefix strictly greater than the index selects exactly the interval [S_previous, S). For 10,20,30 the boundaries are 0–9, 10–29 and 30–59. Index 10 cannot select the first process and 59 selects the last. A sole one-ticket process receives index zero. Nonwinners release at line 517. A winner releases at 514 and breaks at 515. There is at most one dispatch per round per CPU. No match falls through to a fresh round without sleeping on a stale total.

### PRNG proof and independent checks

The unsigned 32-bit operations are XOR with left 13, right 17 and left 5, in that order. Unsigned left shifts discard high bits. Right shift is logical. All shift counts are below 32. Each transform is invertible over binary vectors, so nonzero state cannot map to zero.

I independently checked the period by representing the update T as 32 binary columns T(1 << i) and repeatedly squaring it over GF(2). For seed 2463534242 and M = 4294967295, T^M returned the seed. For each prime divisor q = 3, 5, 17, 257, 65537 of M, T^(M/q) returned respectively 4060589684, 1692250113, 1418847048, 739789291 and 1922368785. None equals the seed. The period therefore equals M. First output was 723471715.

For positive total t, subtracting one maps 1…M to 0…M−1 exactly. The cutoff L = M − (M mod t) fits uint32 without ever forming 2^32. Keeping r < L gives exactly floor(M/t) representatives per remainder. At t=60 the rejected tail has 15 values. At 64,000 it has 55,295. At 1 the entire range is accepted. No division by zero is reachable through the sole caller. This removes reduction bias over the fixed-bound cycle. It makes no independence guarantee for deterministic successive draws or changing bounds.

A temporary host harness compiled the actual helper bodies from kernel/proc.c:433–457 with undefined-behavior checks and lock assertions. It checked bounds for every total 1…64,000 and forced the next raw output to UINT32_MAX using inverse shifts. All 63,985 nondivisors redrew and all 15 divisors accepted the final valid index. This arithmetic test used stand-in lock assertions. Real synchronization was reviewed in the kernel and exercised in QEMU.

### Locking, interrupts and lifecycle

* kernel/main.c:22,33–35,44 publishes procinit before secondary CPUs enter scheduling. The PRNG lock is initialized once. Both process scans release each nonwinner before the next lock. drawticket holds only rng_lock for the entire state update and redraw loop. No code acquires a process lock under rng_lock or carries it into swtch.
* Baseline kernel/proc.c:441–442,453–456,467 and current lines 479–480,490,506–509 retain intr_on, intr_off, wfi on idle, swtch and intena reset. The idle predicate now uses zero runnable weight. kernel/spinlock.c:93–115 preserves the already-disabled state across temporary locks. The one-CPU set cannot change during the scans. An idle hart can wait for its next interrupt if another hart publishes work. No new wakeup protocol was introduced.
* kernel/proc.c:504–515 sets RUNNING and c->proc while holding the selected lock. forkret releases on first entry at 571. sched at 536–547 requires exactly one lock, disabled interrupts and non-RUNNING state. Yield reacquires and marks RUNNABLE at 555–558. A returning scheduler clears c->proc before unlock. No new cycle with wait_lock or pid_lock was found. Static review and finite runs cannot exclude every interleaving.
* kernel/trap.c:84–86,156–158,176–179 and kernel/start.c:65 retain both timer yield paths and 1,000,000 timer units. kernel/swtch.S is unchanged. Two scans add overhead and tickets affect dispatch chances. Neither bounded waiting nor identical observed run lengths are guaranteed.
* All seven ticket field access sites are locked. Allocation and free use the slot lock at kernel/proc.c:130,171. kfork samples at 273 and releases the parent before taking the child lock for 288. Only that parent can set its own tickets. Both sums at 486,499 and the setter at kernel/sysproc.c:124 hold the target lock. A zombie keeps its weight until reaped but cannot enter the lottery. Exec changes the image on the existing proc. No lock-free ticket reads were found.

### System call

user/user.h:28 declares the API. user/usys.pl:9–21,46 generates the inspected stub loading a7, executing ecall and returning. kernel/trap.c:68 enters syscall. kernel/syscall.h:2–24 assigns distinct IDs 1–23, with sync at 22 and settickets at 23. kernel/syscall.c:106,134,144–148 maps a7 to the handler and returns via a0. argint at lines 40,58–61 takes argument zero as an int. kernel/sysproc.c:115–127 checks the signed value before writing, then locks myproc alone and returns zero. Negative arguments are rejected and -1 is observed through the user int return. No other process or runtime state is changed.

## Rebuild and actual regression results

Ubuntu 24.04.5 LTS, WSL2 kernel 6.6.87.1-microsoft-standard-WSL2, GNU Make 4.3, riscv64-unknown-elf-gcc 13.2.0 and QEMU 8.2.2 matched the README. Fresh temporary builds used a git archive of the baseline and a copy of the tracked working files in a path containing a space. Each ran `make clean` and `make -j6 kernel/kernel fs.img`. Baseline used a space-free directory to avoid its unquoted Makefile:64. Both succeeded with the same existing RWX LOAD warnings for kernel/kernel and user/_forktest. A third build from the committed feature tip matched both working binaries by SHA-256.

Each configuration used a separate copy of the fresh image, 128 MiB RAM, `make qemu CPUS=1` or `make qemu CPUS=3` and a checked -smp argument. The four guests ran concurrently. Timeouts were 30 seconds for boot, 80 per targeted command and 420 for the unfiltered suite per guest. No performance comparisons are implied. The guest command sequence was echo lottery, ls, tickettest where available, usertests preempt, usertests exectest, usertests forkfork, tickettest where available, then plain usertests. Only the last command runs both test groups (user/usertests.c:3470–3506).

| Check | Baseline 1 | Modified 1 | Baseline 3 | Modified 3 |
|---|---|---|---|---|
| Boot, shell, echo and ls | PASS | PASS | PASS | PASS |
| preempt | OK | OK | OK | OK |
| exectest | OK | OK | OK | OK |
| forkfork | OK | OK | OK | OK |
| tickettest twice | absent | 7/7 twice | absent | 7/7 twice |
| Full usertests, standard disk | 74/74 | 74/74 | 74/74 | 74/74 |
| Full usertests, snapshot repeat | 74/74 | 74/74 | 74/74 | 74/74 |

Each standard run completed the unfiltered suite in approximately 352, 361, 363 and 367 seconds respectively. All eight completed suites reported 74 OK results, including the six slow tests, ALL TESTS PASSED and a subsequent shell prompt. No guest timeout, failed test, free-page loss report or kernel panic occurred. No failure specific to the lottery kernel was observed.

A supplemental repeat used a disposable QEMU overlay with the same command sequence and CPU counts. The initial four snapshot launches failed before boot because QEMU could not create files under read-only /var/tmp. Retrying with TMPDIR set to the writable temporary review directory and the make argument `'QEMU=qemu-system-riscv64 -snapshot'` resolved the host error. Only the completed retries count in the second row. These runs overlapped the standard runs. Durations are timeout context only.

Each full suite emitted 140 usertrap diagnostics during invalid-access tests. The enclosing tests reported OK as described at user/usertests.c:12–17. The diskfull and outofinodes cases (user/usertests.c:3214–3294 and 3294 onward) intentionally exhausted resources and reported OK on both kernels. Representative final lines from the standard modified three-CPU run follow.

```text
test manywrites: OK
test badwrite: OK
test execout: OK
test diskfull: balloc: out of blocks
balloc: out of blocks
OK
test outofinodes: ialloc: no inodes
OK
ALL TESTS PASSED
```

Expected and observed in all eight modified tickettest invocations were 0 for 50, 1 and 1000, then −1 for 0, −1 and 1001. Child PID and wait result matched at 6 then 420 with exit zero in both guests. The archived results at docs/stage1/one-cpu.txt:34–61 and three-cpu.txt:36–63 agree. Their three ALL TESTS PASSED messages per file each cover only a named test.

### Fresh state inspection

In a separate single-CPU QEMU guest with GDB over stdio, two tickettest runs stopped at kernel/proc.c:134,176, kernel/exec.c:29,140 and kernel/sysproc.c:116. Slots 2 and 3 were first allocated to PIDs 3 and 4, cleared to zero, then reused by PIDs 5 and 6. Each allocation showed 10 before inheritance. Each child entered its first setter with 1000, after the parent had attempted all three invalid requests. Cleanup showed zero again. The nondefault exec check is historical evidence from docs/stage1/gdb-37.txt:10–12, where a debugger set 37 before exec. This review independently observed 10 before and after normal exec.

## Repository integrity and handover

The feature history descends from the specified baseline. The implementation changes ten files, and the documentation commit adds seven. git fsck --no-dangling reported no errors. There are no staged changes or extra untracked source files. Ignored build products were already present, including fs.img, kernel/kernel, mkfs/mkfs, user binaries, generated assembly and dependency files. No tracked binary or unrelated implementation edit was found. Leave the originals intact for now. Use Makefile:161–167 to clean a packaging copy before the final ZIP.

Assignment 1 was on riscv with the same expected HEAD and clean tracked status. This supports preservation of committed and tracked content. It cannot establish historical absence of edits, changes to ignored outputs or changes to external files. Screenshots were outside the repository and were not used as substitutes for test execution.

**Handover decision** — READY WITH MINOR FIXES. Hiba can inspect the reviewed feature tip now. Do not use main as the Stage 2 base until revision confirmation and approved integration. Reconcile the whitespace edit, supply the final SHA, keep syscall 23 reserved, retain the one-CPU test command and carry the limitations above into handover. The review made no implementation edits, commits, pushes or merges.
