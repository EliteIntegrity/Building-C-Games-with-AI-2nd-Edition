# Job 3's Builder's Report, the Bubble, Chapter 29

29 November 2026. One of four builders at once, from `look-jobs-brief.md`, in the worktree `pilot-look-bubble`, on the branch `look-bubble`. The lead looked at its pictures and committed it on its branch, to merge with the other three. On its questions, the lead decided: "Now" in the Dark still says "Hidden"; the icon beside the caption, in a row of five with long words, stays; and the tail explaining the move when pointed at stays. The harness's counters: 185 tool uses, about 66 minutes and 442,647 tokens. What it said, word for word:

---

Job 3, the bubble, is finished in `C:\LCPPBBG\WITH AI\pilot-look-bubble` on `look-bubble`, not committed. It took about 3 hours, over the 2.5 I was given: building three presets from scratch for `.\check.ps1` took 41 of those minutes. That full check passed on every preset and in Edge, with one gap: I made the attack icon bolder while it was running, after its debug build. So the release, asan and web presets checked the final code, and the debug preset checked the code just before that edit. I rebuilt the debug tests afterwards and all 865 pass, but `.\check.ps1` hasn't run end to end on the final code.

**What a player sees now**
- **The bubble:** each next move is in a rounded bubble edged in chalk dashes, with a tail down to the creature's name and a small "Next move" caption. The words ("Attack 6") and the move's name ("Bite 6") are in the move's color; parts such as "+ Might 2" keep their own colors. Everything is centered, at the book's text sizes.
- **Icons beside the words, never in place of them:**
  - a blade for an attack;
  - a filled shield with a plus for a Guard move;
  - a star for a trick;
  - a ring with "?" beside "Hidden" in the Dark;
  - a pause sign beside "Won't act".
- **Never read as the creature's own Guard:** the Guard move's filled shield looks nothing like the outlined shield beside "Guard 0" under the feet. All icons are filled shapes, never lines, because red lines on the table only ever mean a blow.
- **"Now":** while an enemy makes its move, from its move until the next enemy's or the caver's turn, the caption says "Now", the edge is solid in the move's color and the fill takes a tint of it. After that it says "Done", as before.
- **A row of five:** the bubbles fit inside their places with the icon beside the words. Words of nine characters, such as "Attack 12", don't leave room for it there, so the icon moves beside the caption instead.

**Files**
- Mine: `Icons.h`/`.cpp`, `TableBubble.h`/`.cpp` (`BubbleBox`'s comment is updated and its `compact` field is now marked as always false and unused), and `tests/screen/table/NextMoveTests.cpp`.
- `TableLayout.cpp`: only `layOutPlate()`. The bubble's box now includes its tail, and the words row has room for an icon.
- `tests/screen/table/EnemyPanelTests.cpp`: a two-line change, which no job owns. Its plate finder only looked for square boxes, so it now also accepts a rounded one.
- Documents: the table's `README.md`, a new 29 November entry in `docs/DECISIONS.md`, `docs/HANDOFF.md` (kept at 100 lines), and `docs/MAP.md`, rewritten by the docs check.
- Tests first: I wrote 10 new cases, and all 10 failed against the old code with empty stand-ins (log in `%TEMP%\wickdown-job3\tests-before-change.log`). I then folded them into 7, all passing. No golden record or batch changed.

**Pictures:** the pairs are in `%TEMP%\wickdown-job3-pairs`, before (f207a80) on the left and after on the right, each with a `_small` copy and described in `compare.txt`:
- one enemy, three, five, the Dim, the Dark, aimed, practice turns 1 and 4, a lost fight, and the phone;
- `09_now`, from a new plan that ends a turn and catches the enemy mid-move;
- close-ups at full size of three, five, the Dark and "Now".

The tools are my copy of Job 0's, in `%TEMP%\wickdown-job3`. The before phone page is Job 2's, whose card table looks the same as f207a80's.

**Beside the first build:** it now reads like the first build's bubble: rounded, chalk-dashed, captioned, with an icon and a tail, one per creature even in a row of five. The words stay at the book's sizes, so they read on a phone, where the first build's caption and parts didn't. And "Hidden" stays in words, beside its icon.

**For you to decide**
1. **"Now" in the Dark** still says "Hidden", keeping what the lamp hid hidden, as `docs/JOURNAL.md` does. The first build named the move being made whatever the Light. I'd keep it as it is.
2. **Fallback icon:** in a row of five, words of nine characters put the icon beside the caption rather than the words. The alternative is leaving it out there.
3. **Tip area:** pointing at the bubble's tail now explains the move too, since the tail is inside the box the layout hands the bubble.
