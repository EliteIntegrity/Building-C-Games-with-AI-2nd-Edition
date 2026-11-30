# The Review, Chapter 13

19 November 2026. The lead's review, in the reader's place, of the builder's work in `builder-report.md`.

- **The brief was the first build's, unchanged,** and it fitted the new game as it stood.
- **The one command:** `check.ps1`, run from empty build folders, passed: every preset built, and all eight checks passed in Debug, Release and the AddressSanitizer build. Its output is in `runs\check-clean.txt`. From this chapter, it's the review's check.
- **The proof of the new build:** the builder planted a test that reads memory after it's been moved. Debug and Release both passed it; only the AddressSanitizer build caught it.
- **What went back, in `followup-1.md`:** the brief said "the contract files", and the first pass protected only the contract's tests. The list now holds every contract file, the 14 shared headers and `docs/DATA.md` among them, read from one list of shared headers that the include check shares, so the two can't drift apart. The builder caught a flaw in its own wording too: "only I change that list" would have made every approved change to a contract fail the one command, so the list now changes with the director's OK, in the same commit as what it records. A last line made the architecture's "Contracts" row name every chapter with a contract.
- **Golden records** now cover all four foes, a loss to the Swarm Mother among them, since no simple player beats her with the starting deck.

Committed as `14e51c6`.
