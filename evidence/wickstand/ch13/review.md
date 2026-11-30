# The Review, Wickstand's Chapter 13

20 November 2026. The lead's review, in the reader's place, of the builder's work in `builder-report.md`.

- **The one command,** `check.cmd`, passed from empty build folders in all three builds (`runs\check-clean.txt`). It's a batch file, since a default PowerShell window won't run a `.ps1` script, and the builder found and fixed its first version's false success: it printed a failure and still reported success.
- **The checks** each prove themselves on planted faults and on an empty folder, so none can pass on nothing. That includes the border check, which Chapter 5's writer had found passing on no files when run by hand.
- **What went back:** two of the contract's test files were too long for the new size check, which had excused them by name. The follow-up allowed the contract to change that far and no further: each test moved unchanged into files under 500 lines, the contract's list changed in the same commit, and the check allows no exceptions. All 66 moved tests match their originals, and the test program has the same 238 test cases and 799,407 assertions.

Committed as `ca58eca`.
