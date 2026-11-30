# Wickstand's Bats and Rings Builder, Chapter 11

20 November 2026. A fresh Claude instance (Claude Opus 5.5, as a Claude Code subagent), given Wickstand's folder with the contract committed as `04e9baa`, its standing orders, and the brief in `brief.md`, which it read from that file, word for word. The harness's counters at its hand-back stood at 175 tool uses, 579,957 tokens and 2,709,222 ms, about 45 minutes. What it said, word for word:

---

I've done everything in the brief. Nothing is committed, as the standing orders say.

**The rules.** The four declared systems now have code behind them: `bringRing`, `mostBatsAt` and `bringBats` in `src/rules/spawning.cpp`, and `moveBats` in a new `src/rules/bats.cpp`. I also made the changes the contract asks of existing systems:
- crawlers waiting in their ring don't move while the run goes on;
- the 300-creature limit counts bats too;
- a swooping bat can hit the caver;
- the pick and Hot Wick reach bats, in id order;
- a hit cuts a bat's turn short;
- a bat felled over a stalagmite drops its spark at the stalagmite's foot;
- when a bat dies, its mate shrieks;
- the play step's order, the first pair due at 0:45, bats moving after a fall or a win, and the fingerprint's new fields.

None of the contract's headers or tests changed. I added a few shared bat measures to the rules' own `src/rules/measures.h`, which the tests never include, and only private members to `src/look/look.h`.

All 238 test cases pass in both presets. As a check beyond the tests, a scratch program played 48 full ten-minute runs, about 3.5 million steps, and the bats kept to their rules throughout:
- never more than one bat in its tell or swoop at once;
- no bat inside the wall;
- no circling bat more than 160 pixels from the caver;
- no bat stuck flying in (the longest was 5.7 seconds).

**Golden runs.** Play changed on purpose, so I've saved new fingerprints for all five in `tests/records`. Debug and Release reach the same ones. They now cover the bats: `stand_still` sees 7 pairs and 15 swoops (10 of them hit) before its caver falls at 2:21, and the other lit runs see 1 to 3 pairs.

**The plain look** (`src/look/look.cpp`; words in `src/look/words.h`):
- **Bats:** dark bodies with beating wings and shadows when in the light. Out in the dark they show only as glowing amber eyes, as the design says.
- **The tell:** the eyes flare, the wings beat hard, and a ring closes in on the bat until it swoops.
- **The swoop:** wings swept back and a streak behind.
- **The waiting ring:** red eyes that blink.
- **Banners:** the first pair's, "They come from every side", and "The last minute" for the last ring.

One thing to know: "Drip Bats. Step aside when one hangs still." is 43 letters, too wide for the view at twice the size of SDL's 8-pixel font. So a banner that doesn't fit is drawn a sentence to a line. Your 7-pixel font should fit it on one line later.

**Docs.** Entries 13 (the 160-pixel limit wins over the light's edge) and 14 (late in a run the bats queue for their turns) are added to `docs/DECISIONS.md`. In `AGENTS.md` I corrected the Debug test time.

**How long the tests take** (four runs of `ctest` in each preset):

| Preset | Whole `ctest` run | `tests` program |
|---|---|---|
| Debug | 2.63 to 2.73 s | about 2.55 s |
| Release | 0.92 to 0.95 s | about 0.82 s |

**Two things for the balance runs to look at.** These come from crude scratch runs, not the bot:
- **Queuing:** with bats that couldn't be felled, a bat waited up to about 4 seconds beyond its own wait with six out, and about 7 with eight. Entry 14 cites this.
- **Damage share:** the pick fells bats so often that they rarely reached their limits. They dealt about 4 to 15% of the caver's damage, well short of the design's aim of a quarter to a third.

**To check it:**
- Run `cmake --build --preset windows-debug`, then `ctest --preset windows-debug`, and the same for `windows-release`.
- To see the bats, play `out\build\windows-debug\Wickstand.exe`. The first pair comes at 0:45, the first ring at 2:30, and the last at 9:00.

I never started the game itself. To see the look, a scratch program drew the real look offscreen, unseen and silent, and closed by itself. Its pictures are a quick preview, and the scratchpad may get cleared:
- `<scratchpad>\probe\shots\1-first-pair.png`
- `<scratchpad>\probe\shots\4-tell-late.png`
- `<scratchpad>\probe\shots\5-swoop.png`
- `<scratchpad>\probe\shots\8-ring.png`
