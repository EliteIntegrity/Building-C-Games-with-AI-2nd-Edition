# The Lead's Review of the Fixes, Part 3

26 November 2026. The fixer dealt with all ten must-fix and should-fix findings, each with a test that fails on the old code but the shutdown race, which no test can reliably show. The owner's decision on finding 2: the record's version is 3, and a run saved by version 2 is set aside with a message on the title, with a kept version-2 record proving it. `.\check.ps1` on `pilot` passed on every preset, 14 checks each, the new `views` check among them. Findings 11 and 12, could fix, stay listed. Committed as `d84b702`.
