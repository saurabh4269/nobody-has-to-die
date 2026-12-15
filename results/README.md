# Results

Every number in the README and the write-up comes from a file here. All three were made from a fresh
clone of commit f7238f7 on QNX 8.0 in QEMU x86_64. No QNX timing or performance is measured.

| File | What it shows | Made by |
|---|---|---|
| [`test-run.txt`](test-run.txt) | **98/98 checks passed**: 63 checks across the 8 levels (wrong moves must not win, winning moves must win) and 35 edge cases (bad input, kill storms, slm's restart budget) | `python3 tests/test_levels.py build/kill9.ifs` |
| [`findings-run.txt`](findings-run.txt) | The three kernel findings in [`docs/findings.md`](../docs/findings.md), with their raw console output | the commands shown in the file |
| [`readme-run.txt`](readme-run.txt) | The README's Run, Live view and Critter Garden steps, typed exactly as written | the QEMU command lines from the README |
