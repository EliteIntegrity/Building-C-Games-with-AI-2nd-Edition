Chapter 19 merged the run, the card table and the content, so the run can
now read the data that had to wait. Two builders work at once, each in a
working copy of its own. You're writing the content again, and the other
builder is working on the code. Yours are the files in `data/`, and
nothing else. If a test fails only because it pinned the old data, such
as a count, tell me which, and leave it alone.

- Give every enemy a place on the way down, in `encounters.json`: fights
  and hard fights in the zones `docs/DESIGN.md` gives, and The Unlit as
  the boss, alone or with company. The design doesn't place the enemies
  Chapter 18 added, so place them as their builder meant, which its report
  says, in `C:\LCPPBBG\WITH AI\evidence\ch18\pilot\builder-report.md`.
- Give every card that's offered a mended form, as the three starting
  cards have. A mended card is better, but it's still the same card.
- Bring the discoveries up to about eight, as the design says.
- The card table is new, so measure how much text fits on a card in the
  hand, and make every card's text fit, the mended forms' too.
- Tell me which you're least sure of, and why.

Run `.\check.ps1` before you finish.
