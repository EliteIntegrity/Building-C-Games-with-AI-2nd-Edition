# The Review, Chapter 21

26 November 2026. The lead's review of the work in `builder-report.md`, before it was committed.

- **The quick look:** the four picture functions, the real canvas fitting pictures with a pixel test in its harness, the card table's cave, caver, enemies and blows, the cards' paintings on top, the title's painting, and a new test file of the table's pictures.
- **A slip in the contract:** one test asked whether a picture found by name was the very one in the list, and no code could pass it, since `Pictures.h` declared its list without `inline`, so each file had a copy of its own. With the lead's OK, the one word went in and the hash list was rewritten.
- **The checks:** `.\check.ps1` on `pilot` ended "check.ps1 passed: every preset built, and every check passed in each: windows-debug, windows-release, windows-asan."
- **By its pictures,** in `pictures` beside this file: the boss's cave behind The Unlit, the caver at the left, a gold streak crossing for the caver's blow, cards with their paintings, and the table still readable at Light 0.
- **Its questions, decided:** the run's other screens keep their plain backdrop for now, and the title's lamp lighting layer by layer, which an old decision promised for this chapter, waits for the documents' pass to correct that decision.

Committed as `a69a7d4`.
