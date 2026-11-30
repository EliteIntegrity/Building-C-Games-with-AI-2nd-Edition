# Job 5's Builder's Report, the Cave's Life, Chapter 29

29 November 2026. One of four builders at once, from `look-jobs-brief.md`, in the worktree `pilot-look-ambience`, on the branch `look-ambience`. The lead committed it on its branch, to merge with the other three. On its questions, the lead's decisions: yes to light that adds, a change to `Canvas.h` made in the seams pass with the lead's OK; yes to blows aimed at the middle of the painted figure; sparks only from the caver's tools, as in the first build; and the first build's other effects wait for a later job. The harness's counters: 275 tool uses, about 93 minutes and 542,590 tokens. What it said, word for word:

---

Job 5, the cave's life, is done and not committed. `.\check.ps1` passed on all four presets (windows-debug, windows-release, windows-asan, web) and the browser check in Edge, in 25 minutes at 4 processors. No golden record or batch changed. It took about an hour and a half of the 2½ hours.

## What the cave does now
- **Dust in the lamplight:** about three specks per point of Light, so none in the Dark. Each is a soft glow that drifts and fades in and out.
- **Drips:** a drop falls from the roof every 0.9 to 2.2 seconds and splashes on the floor. This happens in the Dark too.
- **Grit trickling down:** every 2.5 to 6 seconds, with a pebble about half the time that lands in a puff.
- **Embers:** they rise from the cap lamp at 0.7 a second per point of Light. There are none in the Dark and none once the caver has fallen.
- **At blows:** every blow throws grit and a puff of dust, which fall to the floor. A blow at the caver also kicks up dust at its feet. The grit comes off the side the blow strikes and flies back toward the striker. If it started from the middle, the card played at an enemy (which waits over its figure) would hide it.
- **Sparks:** a pick, hammer, blade or charge strikes sparks, each a short streak with a glow at its head. They're drawn with the blow's mark, over everything, so the waiting card never hides them and they stay bright in the Dark.
- **Crumbs at a death:** they spread out from under the card, with grit at the creature's feet.
- **Left out:** the three dark scratches at every blow.
- **Own dice:** keyed by the seed, what made a speck and when, never the run's dice. The cave's life looks the same however often it's updated. A repeated time changes nothing, a clock jump makes nothing that would already be over, and going back starts it again from then.
- **Draw calls:** each speck is one draw call, and there are never more than 150 specks. The busiest frame the tests found had 71: Light 10, with a Blasting Charge felling four Drip Bats beside the Swarm Mother. Sparks add two calls each, up to 20 for a Blasting Charge's ten, and they last 240 ms.

## Files
- **Mine:**
  - `src/screen/table/TableAmbience.h` and `TableAmbience.cpp`.
  - `TableAmbienceDraw.cpp` (new).
  - `BlowShapes.cpp`: one include and one call to `drawSparks()`.
- **Tests:** `tests/screen/table/AmbienceTests.cpp`. One file would have run to 626 lines, over the 500-line rule, so I split it, adding `AmbienceBlowTests.cpp` and `AmbienceHelpers.h`. Those two weren't in the brief.
- **Shared, kept small:**
  - One line in `src/screen/table/CMakeLists.txt` and three in `tests/screen/table/CMakeLists.txt`.
  - The table's `README.md`, a new entry in `docs/DECISIONS.md`, and `docs/HANDOFF.md` (still 100 lines).
  - `docs/MAP.md`, written by the docs check.

**Tests:** there are 12 new cases. I wrote 11 of them first, and all 11 failed against stub code (25 failed assertions). The 12th checks that on the table, grit is drawn under the lamplight and sparks over everything. I wrote it later, while finding out why sparks didn't show in the pictures, so it never failed first. All 871 tests pass.

## Pictures
The 13 pairs are in `%TEMP%\wickdown-job5-pairs`, before (f207a80) on the left and after on the right, each with a `_small` copy. They cover:
- one, three and five enemies;
- the Dim and the Dark;
- the practice fight at turns 1 and 4;
- a Pick Swing landing and 80 ms later;
- the Crawler's bite on the caver;
- a death, at two moments;
- the lost fight.

The raw pictures and my copy of Job 0's tools are in `%TEMP%\wickdown-job5`. The picture program runs in real time and each save takes about a second, so each moment of a blow or a death is its own run. The stills mostly show dust. Drips, grit and embers show only in motion.

## Beside the first build's
- **Same as the first build:** the dust density, drip and trickle timings, ember rate and grit counts.
- **Softer:** dust and embers. The canvas's glow blends as every color does rather than adding light, so embers are faint against the orange wall by the lamp.
- **Stronger:** sparks are stronger and read in the Dark, but they aren't the caver's alone.
- **Different:** grit flies back toward the striker rather than onward.
- **Not brought over:** the floor marks (pebbles, scuffs, cracks, damp patches). They weren't in the brief, and they'd be marks nothing explains.

## For you to decide
1. **Light that adds, for embers and sparks.** This is a `Canvas.h` change, which `docs/DECISIONS.md` says waited on the owner. My recommendation is yes, since embers are hard to see as plain blends.
2. **Where a blow lands.** `TableBlows.cpp`, not my file, aims at 42% down a creature's square. For a flat creature like the Pale Crawler that's above its body, by its name plate, so the sparks and mark appear there. Aiming at the middle of the painted figure, as my grit does, is a small change. My recommendation is yes.
3. **Sparks for enemies.** Sparks go to a kind of blow, whoever strikes it, so an enemy's sting, brand, crush or burst strikes them too. In the first build, only the caver's pick did.
4. **The first build's other effects:** the smoke wisp as the Light falls, the glint on gaining Guard, Rockfall's rocks and Black Powder's flash. None were in the brief; they could be a later job.

One rule slip: a single-process picture run overlapped a 4-processor build a couple of times, for a few minutes.
