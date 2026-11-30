# The Fidelity Builder's Report, from John's Fourth Playtest

26 November 2026. A fresh builder, from `brief.md`, on `pilot`, with one follow-up. The harness's counters: 173 tool uses, about 62 minutes and 461,051 tokens. Its last report, word for word:

---

Both extra changes are done, and `.\check.ps1` passed at the end: "check.ps1 passed: every preset built, and every check passed in each: windows-debug, windows-release, windows-asan." Nothing is staged or committed, and no rule or record changed.

1. **An enemy's rising numbers:** a hit, a Guard or a status on an enemy now appears just under its panel, over its figure, and sinks as it fades, so it never covers the name. Where many enemies share two rows of smaller boxes, the numbers start over the figure, below the name's row. The caver's numbers and the lamp's note are unchanged. The work is in `TableEffects.cpp`, with the sink distance in `TableLayout.h`.
2. **Smooth paintings:** SDL's best smoothing for paintings is its linear scaling, but on its own it looks rough when a picture is shrunk a long way. So when a painting first loads, the canvas makes a chain of half-size copies with that scaling. It then draws from the copy nearest the painting's size on screen, so it is never shrunk by more than half in one step. Cut-out figures keep clean edges, with no dark rim. The work is in `SdlPictures.cpp`.

A new test, added to `tests/canvas/CanvasScaleTests.cpp`, checks that a fine-lined picture shrunk to a quarter comes out an even grey. The READMEs, the map and the handover are up to date.

**Pictures:** in `C:\LCPPBBG\WITH AI\pilot\out\playtest4\pictures\compare`:
- `12_enemy_float_landed.png` and `13_enemy_float_later.png` show the enemy's numbers before and after.
- `14_painting_fig_zoomed.png` and `14_painting_card_zoomed.png` show the paintings zoomed 3x; the after is visibly less grainy.

The raw frames for both are in `C:\LCPPBBG\WITH AI\pilot\out\playtest4\pictures\after2`.
