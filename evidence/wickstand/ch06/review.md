# The Review, Wickstand's Chapter 6

19 November 2026. The lead's review, in the reader's place, of the builder's work in `builder-report.md`, against the contract committed as `23b4b86`.

- **The quick look:** no rules header changed. Each system is a `.cpp` of its own, with `step.cpp` holding the order of a step of play, as the architecture asked, and the flow and the look gained the cards and the plain picture.
- **The checks,** from a clean build of each preset by `runs\checks.ps1`: no warnings, and CTest's three checks pass in Debug and in Release.
- **What it added unasked,** and said so: faint floor dots, a lighter disc inside the light, dark rims round crawlers, the pick's arc as it swings, and the caver blinking while it can't be hurt. Each makes the plain picture readable in play, and all stand.
- **What it caught in the design:** the design's example card says Quick Hands makes the pick swing "15% more often", but the rule multiplies the time between swings by 0.85, which is about 18% more often. The follow-up made the card say exactly what the rule does.
- **The follow-up** also took its offer of "press Enter to go again", with three new tests, 151 in all.

Committed as `62e1e70`, "A playable slice: the caver, the crawlers, the pick, sparks and upgrades".
