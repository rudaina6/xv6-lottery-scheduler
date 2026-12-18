# Stage 1 evidence · 18 December 2026

[Review as originally issued](STAGE1_REVIEW.md) records the pre-finalization
state. Its trailing-line finding was resolved by restoring the committed
tickettest.c. The review builds of the working and committed kernel and
tickettest were byte-identical. The [handover](../HANDOVER.md) describes
the current status and unresolved integration dependency.

## Console logs

| Source | CPUs | Full suite | Repeat | Initial snapshot launch |
|---|---:|---|---|---|
| Baseline | 1 | [74/74](standard/b1.log) | [74/74](repeat/b1-repeat.log) | [Host error](launch-errors/b1-snap.log) |
| Baseline | 3 | [74/74](standard/b3.log) | [74/74](repeat/b3-repeat.log) | [Host error](launch-errors/b3-snap.log) |
| Lottery | 1 | [74/74](standard/m1.log) | [74/74](repeat/m1-repeat.log) | [Host error](launch-errors/m1-snap.log) |
| Lottery | 3 | [74/74](standard/m3.log) | [74/74](repeat/m3-repeat.log) | [Host error](launch-errors/m3-snap.log) |

The Python drivers interleave guest output with host elapsed-time markers.
The first three success summaries cover individual named tests. Count
the 74 OK results and final ALL TESTS PASSED after the bare usertests
command. Invalid memory accesses and disk/inode exhaustion produced
diagnostics in both kernels. The enclosing tests passed.

The repeat used QEMU -snapshot. The first launches failed before boot
because /var/tmp was read-only. A writable TMPDIR allowed all four
retries. No failed launch is counted as a test run. Guests overlapped
in time. Elapsed times are unsuitable for performance comparisons.

## Archived checks

* builds/ contains gzip-compressed original build output for base
  (provisional upstream), current-tree (review working files) and commit
  (9271cbb). Read with zcat. Both kernel and user/_forktest RWX
  warnings were present upstream.
* checks/run.py and checks/snap.py are the original guest drivers.
  From a disposable fresh build of the corresponding revision, run
  `python3 /absolute/path/to/checks/run.py m1` or
  `TMPDIR=/tmp python3 /absolute/path/to/checks/snap.py m1`.
  Substitute b1, b3, m1 or m3 as appropriate. The letter controls
  tickettest inclusion and the digit selects CPUs. The working directory
  determines the source revision. Inspect the console for test outcomes.
* [GDB commands](checks/review.gdb) preserve the original temporary
  path. For reuse, adapt the pipe path in a temporary copy and create
  the corresponding tty.in and tty.out FIFOs. The guest ran tickettest
  twice. See the [trace](checks/reuse.log) and earlier [exec check](../gdb-37.txt).
* [Host arithmetic check](checks/draw.c) uses copied PRNG helpers and
  lock assertions. The [output](checks/draw.txt) is from the finalization
  rerun. From this directory run
  `cc -Wall -Werror -fsanitize=undefined checks/draw.c -o /tmp/stage1-draw`
  followed by `/tmp/stage1-draw`. The kernel lock audit is separate.

Verify the archive from this directory with `sha256sum -c SHA256SUMS`.
