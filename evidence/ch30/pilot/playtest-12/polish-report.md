# The Polish Builder's Report, from John's Twelfth Playtest

30 November 2026. One builder, from `polish-brief.md`, in `C:\LCPPBBG\WITH AI\pilot-polish`, on the branch `polish`, made from `pilot` at `9da5521`. The lead looked at its pictures. The end box in the middle of the screen was right on both. The trader's paintings were one size but had shrunk to the smallest, no longer filling the card's width. So the lead sent it back with `polish-followup-1.md`: taller trader cards with full-width paintings, the mend page treated the same with nine pairs kept, gear boxes that hold their words, and the crowded pile's small cards drawn as the deck picker's are. The harness's counters for this pass: 220 tool uses, about 87 minutes and 400,192 tokens. What it said, word for word:

---

Both changes are made in `C:\LCPPBBG\WITH AI\pilot-polish` on `polish`, uncommitted, and `.\check.ps1` passed. One part of the paintings change is left for you: a mend's pair and a crowded pile's smaller cards stay as they were, because no single painting size both fits their words and reads well.

**What changed**
- **The fight's end box is in the middle of the screen.** Its frame, words and sizes are unchanged. `END_BUTTON` in `src/screen/table/TableLayout.h` now sits so the 161-unit box's middle is the screen's middle (frame 279–440, button y 364). The final hand at rest is in sight below it (the hand's top is at 508). The browser check's button click moved to [640, 390] in `tests/BrowserPlay.mjs`.
- **Every trader's card has one painting size.** `run::drawCard()` now takes `wordLines` and leaves that much room under every painting, not just room for each card's own words. The reward and trader card sizes moved into `PlaceScreens.h`, with `OFFER_WORD_LINES = 3` and `WARE_WORD_LINES = 4`. Words stay Tiny, as before, and each name sits in one place on the painting's foot.

**How many paintings change size (146 cards, mended forms included)**

| Where | Before | After |
|---|---|---|
| Trader | 123 tall (58 cards), 106 (58), 86 (30) | all 86: **116 change** |
| Reward | all 145 | unchanged |
| Hand, played card, normal pile view | all 105 | unchanged |

No golden record, batch or View changed.

**Decision for you: the two sizes I left alone**
- **A mend's pair (140×152 per card).** Paintings there are 97, 81 or 61 tall. One size for all would have to be 61, for the 46 cards whose words take four Tiny lines (Rockfall, Flare, Belay Rig and others, with their mended forms). I built that and looked at it: the cost badge, kind tag and name banner leave almost none of the painting visible, so I took it out. I'd give the mend page two rows of pairs instead of three, so each card is tall enough for its whole painting with four lines under it.
- **A crowded pile view (110×150, when a pile has more cards than the full size holds).** No painting leaves room for the words of 66 cards (33 and their mended forms). Even with no painting, those 66 cards' words already run past the bottom of the card today. I'd draw that view's cards like the deck picker's small cards (name plus as many lines as fit), or show fewer, larger cards per page.

Both are written up in `docs/DECISIONS.md`.

**Tests, written first and seen failing on the old code**
- A new case in `tests/screen/table/EndBoxTests.cpp` checks the box is centred on the screen, below the top bar and clear of the hand. Before the change it failed on the centring and the hand overlap.
- The new `tests/screen/run/PaintingSizeTests.cpp` checks every card at each size a card is shown whole. Before the change the trader case failed with three painting heights. For the mend and crowded sizes it checks the words fit where they do, and reports the heights.
- Two older tests that said the box sits below every creature were updated to match the new place.

**Documents:** both READMEs (`src/screen/table`, `src/screen/run`), `docs/DECISIONS.md`, `docs/HANDOFF.md`, and the map, rewritten by the docs check.

**Pictures** are in `%TEMP%\wickdown-polish\pictures`, with a `README.txt`:
- `windows-before` and `windows-after`: the trader, reward, won and lost ends, plus the mend page, made with the look check's tools from your seed-2 cuts.
- `phone-before` and `phone-after`: the trader, reward, won and lost ends, in headless, muted Edge at phone size.
- `side-by-side`: each pair, with quarter-size copies.

The "before" pictures come from a scratch clone at `9da5521` in the same temp folder. Everything ran unseen and silent, pinned to 3 processors, and nothing in `C:\_tools` changed.

**Check:** the first `.\check.ps1` run failed on three length limits (a comment over 80 characters, `PlaybackTests.cpp` at 502 lines, `HANDOFF.md` at 102 lines). I fixed them, and the second run passed: "every preset built, and every check passed in each: windows-debug, windows-release, windows-asan, web", and the browser check passed in Edge. Building the three empty presets from scratch took the job past the hour and a half.
