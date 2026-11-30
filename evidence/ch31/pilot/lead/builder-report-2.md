# The Builder's Second Report, Chapter 31

30 November 2026, 04:00. The same builder, resumed with `builder-followup-1.md`. It sent its report to the lead as a message as it finished, and then handed back a version of it as its final word, so both follow. The lead read the soak's diff, committed it as `80d343f` on `supplies-pack`, merged it into `supplies` as `9df305a`, brought the handover up to date as `64c4090`, and ran the one command on `supplies`. The harness's counters for this pass: 46 tool uses and 1,734,426 ms, about 29 minutes; its token figure, 479,777, is the whole session's. What it said, word for word:

---

The soak now checks what each fight's start and end make of the pack, and each of your two wrong rules fails it. `.\check.ps1` passed on every preset: windows-debug, windows-release and windows-asan 16 of 16 each, web 20 of 20 in Node, and the browser check in Edge. Nothing is committed, and `src/` is exactly as at c2a4a3a.

**What I changed in `tests/engine/SupplySoakTests.cpp`:**
- **The two checks you asked for:**
  - As each fight starts, right after its shuffle, the pack's cards come into the hand in order, numbered from the deck's size, as the fight's supplies say.
  - As each fight ends, won or lost, the pack is the pack it started with, less each supply whose number a Played event of that fight has, in order.
- **Two changes to the runs**, needed because the by-id rule passed without them:
  - Each run's deck also starts with a Lamp Oil and a Flare.
  - Every other fight keeps its supplies (the random pick leaves supply plays out), so a deck copy of a card gets played while the supply of the same card stays in the hand.
- **The counts now:** 24 of 60 runs pack, 27 supplies are played, and 62 fights end with something in the pack. Every run still ends, adds up and replays to its hash.

**What the planted rules did**, each put into `endFight()` / `unplayed()` in `src/rules/RunSteps.cpp`, run, then taken out:
- **Played supplies never leave the pack:** the soak fails, with 32 failed assertions on the first version and 29 on the final one.
- **Supplies leave by card id, not by number:**
  - Against your two checks alone it still passed: in random play, no fight played a deck copy of a card while its supply stayed unplayed.
  - With the extra Lamp Oil and Flare in the deck, it still passed.
  - Once every other fight keeps its supplies, the soak fails, with 2 failed assertions, at the end-of-fight pack check.

**Docs:** `docs/HANDOFF.md` now says the build is committed as c2a4a3a and merged into supplies as 7e7685d, that this soak gap is what's under way, and that your handover is next (it's at the 100-line limit). I also brought the soak's descriptions up to date in `docs/ARCHITECTURE.md` (the Soak row) and `docs/DECISIONS.md` (the Chapter 31 entry, which now records your two answers), and the docs check rewrote `docs/MAP.md`. Chapter 16's soak and `docs/WORDS.md` are untouched, as you decided.

---

Its final word, as it handed back, word for word:

I closed the gap the reviewer found in the soak test, and both wrong rules you asked me to plant now make it fail. `.\check.ps1` passed on every preset, including the browser check in Edge. Nothing is committed, and the game's code is exactly as you committed it at `c2a4a3a`.

**What changed in `tests/engine/SupplySoakTests.cpp`:**
- **Your two checks:**
  - As each fight starts, the pack's cards come into the hand, in order.
  - As each fight ends, the pack is what it started with, minus each supply that fight played, matched by card number.
- **Two changes to the runs.** The by-id rule slipped past your two checks until I made them:
  - Each run's deck also starts with a Lamp Oil and a Flare.
  - Every other fight never plays its supplies, so a deck copy can be played while the supply of the same card stays in the hand.
- **Counts now:** 24 of 60 runs pack a card, 27 supplies are played, and 62 fights end with something in the pack. Every run still ends, adds up and replays.

**What the planted rules did.** I put each one into the end-of-fight code, ran the soak, then took it out:

| Planted rule | Result |
|---|---|
| Played supplies never leave the pack | Soak fails: 32 failed checks on the first version, 29 on the final one |
| Supplies leave by card id, not by number | Passed with your two checks alone, and again with the extra deck cards; fails (2 failed checks) once every other fight keeps its supplies |

**Docs.** I updated `docs/HANDOFF.md`, which is now exactly at the 100-line limit. It says the build is committed as `c2a4a3a` and merged into `supplies` as `7e7685d`, that this soak work is what's under way, and that your handover is next. I also updated the soak's description in `docs/ARCHITECTURE.md` and the Chapter 31 entry in `docs/DECISIONS.md`, which now records your three answers. The docs check rewrote `docs/MAP.md`. Chapter 16's soak and `docs/WORDS.md` are untouched, as you decided.

**`.\check.ps1`:**

| Preset | Checks passed |
|---|---|
| windows-debug | 16 of 16 |
| windows-release | 16 of 16 |
| windows-asan | 16 of 16 |
| web, in Node | 20 of 20 |
| Browser check, in Edge | passed |

I've also sent this report to the lead's session.
