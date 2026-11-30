# The Merge, Chapter 19

26 November 2026. The lead's part of Integration Day: merging the run, the card table and the content, which three builders made at once in Chapters 16, 17 and 18.

## The Rehearsal

In a throwaway clone of `pilot`, at `df3838b`, the three branches merged in the order run (`65876bc`), card table (`e94f0de`) and content (`20963ad`), with no conflicts. Git joined `data/cards.json` and `tests/CMakeLists.txt` by itself.

The one command didn't pass. The Debug preset's test program failed one assertion of 245,688: the contract test "After a hard fight come more silver, a find, and the offer" found `run.canApply()` refusing a choice it expected to be allowed. Each branch passed alone, so this is what a clean merge hid: a test of the run, written against the data there was, meeting the content builder's new data.

## The Real Merge

The same three merges on `pilot`: `53717ef` for the run, `1a3349f` for the card table and `4ba1c72` for the content. The failing test is the seams builder's first job, and a contract test changes only with the lead's OK.

## Merge Day's Two Builders

The seams builder found what the clean merge hid: the content builder's Blasting Caps, which deals 4 to every enemy as a fight starts, killed the test's two 3-health husks before the test could play. With the lead's OK, the test now keeps three finds of its own, so later data can't break it (`ada6074`, with the hash list rewritten). The seams branch merged as `ff2a4b8` and the data branch as `e87dde7`, and `.\check.ps1` on `pilot` ended "check.ps1 passed: every preset built, and every check passed in each: windows-debug, windows-release, windows-asan."
