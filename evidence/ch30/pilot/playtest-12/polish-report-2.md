# The Polish Builder's Second Report, from John's Twelfth Playtest

30 November 2026. The same builder, resumed with `polish-followup-1.md`, in `C:\LCPPBBG\WITH AI\pilot-polish`. The lead looked at its pictures, kept in `polish-pictures`. The trader's cards now have one painting size at the card's full width, and the gear boxes hold their words. The crowded pile's small cards hold their words but have lost their paintings, costs and kinds' colors. Rather than send it back again, the lead merged it and left that, and the mend page's paintings, for John's next playtest to judge. The harness's counters for this pass: 94 tool uses, about 70 minutes and 509,991 tokens. What it said, word for word:

---

The trader's cards and the crowded pile view are fixed, but the mend page isn't: no layout with three rows of pairs, twelve or nine to a page, gives every painting its card's full width. `.\check.ps1` passed on its final run. Nothing is committed, and the end box is unchanged from the first pass.

**What changed in this pass**
- **Trader cards.** They are now 273 units tall instead of 236. Every painting fills the card's width at one size, 164 by 123. Under it there is room for four lines of words at the size they use now. 88 of the 146 cards get a larger painting (58 were 106 tall, 30 were 86); the other 58 were already full size. The reward and the hand were already one size at full width.
- **Gear boxes.** The gear row starts lower, at 486 units down. Each box is 100 tall instead of 92, which holds a name and three lines. Lucky Carabiner's words, and the Field Notebook's (which also overflowed), now stay inside. The two buttons haven't moved, on Windows or the phone-sized page. The "what you did here" lines start lower, under the gear prices, so they now have room for five lines instead of six.
- **Crowded pile view (more than 14 cards).** Cards are now drawn like the deck picker's small cards: name, then as many lines as fit, 158 by 112, 28 to a view. No words run out of a card; before, 66 cards' words ran past the card's bottom. I used the deck picker's size because at the old 110-unit width "Sledgehammer" broke in the middle of the word. Drawing piles moved into a new file, `src/screen/table/PileView.cpp`, to keep `Cards.cpp` under 500 lines.

**Tests.** `tests/screen/run/PaintingSizeTests.cpp` now checks every card at each size it's shown whole: one painting size, at the card's width (within one unit of rounding), with its words inside the card. It also checks the trader's layout above the buttons, every piece of gear holding its words, and every card drawn small in a crowded pile. I saw these fail with the old sizes temporarily put back before running them with the fix. All 935 tests pass.

**Decision for you: the mend page.** On a card 140 wide, a full-width painting is 97 tall. The wordiest cards' four lines under it make the card 188 tall, and no card width does better: wider cards get taller paintings faster than they lose lines of words. Nine pairs (three by three) would make each card 192 by 207. Three rows of 188 plus gaps need 588 units, and the page has 500 between the heading and Back. The page holds twelve pairs now, four by three, not nine, and neither fits. I left it as it was. I'd use two rows of four pairs, eight to a page, each card 140 by 188.

**Seeing whole words from a crowded pile.** Nothing lets a player do that. The view has no tips, and a click anywhere closes it. Whole words show only in the hand and in a pile of up to 14 cards. If you want it, I'd make a press on a small card show it at the hand's size.

**Also found, not fixed:** the deck picker's own small cards draw the name on one line, so 21 names, such as "Catch Your Breath+", run past the card's right edge.

**Pictures** are in `%TEMP%\wickdown-polish\pictures`, before and after, on Windows (2560×1440) and the phone-sized page:
- trader, mend page, and a crowded pile, which is seed 3 at choice 210 with the 18-card discard pile open
- the earlier reward, won and lost pictures are unchanged
- the pairs are in `side-by-side`, and `README.txt` says what each is.

**Check.** The first full run failed only in the browser check, which plays a new random run each time: "nothing went on from the place on level 3". On Windows I replayed the browser check's clicks on a trader screen with the new layout; it bought a card and left as it should. The browser check alone then passed, and a second full `.\check.ps1` passed: "every preset built, and every check passed in each: windows-debug, windows-release, windows-asan, web", with the browser check passing in Edge. No golden record, batch or View changed.

The documents (`docs/DECISIONS.md`, both READMEs, `docs/HANDOFF.md`, and the map, rewritten by the docs check) are up to date. Everything ran pinned to 3 processors, unseen and silent. This pass took well over the hour, mostly the two full checks.
