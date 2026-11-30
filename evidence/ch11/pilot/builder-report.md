# The Builder's Report, Chapter 11

19 November 2026. A fresh Claude instance (Claude Opus 5.5, as a Claude Code subagent), given the book's game with Chapter 11's contract committed as `88af468`, its standing orders, and the brief in `brief.md`, which it read from that file, word for word. The brief is the first build's, less the two jobs the contract writer had already done and the first build's change to the Glowstone. The harness's counters at its hand-back stood at 263 tool uses, 691,387 tokens and 2,920,837 ms, about 49 minutes. What it said, word for word:

---

Done. All three parts of the brief are in. Every test passes, the earlier ones included, in both Debug and Release: CTest's four checks pass, and `tests.exe` runs 242 test cases. Nothing is committed.

**1. The design's other cards.** `data/cards.json` now has the twelve cards from Heavy Hammer to Night Eyes, with the design's exact names, costs and texts.
- The design gives no rarities, so I picked them; a new test, `tests/engine/DesignCardTests.cpp`, pins them along with everything else on each card.
- Night Eyes' text is one JSON string of 82 characters, so that one data line runs past 80. Fitting it would mean changing the design's wording.

**2. The rules.** All of Chapter 11's contract passes: 101 test cases, with the golden records keeping their hashes. Each rule lives in one place:
- `StatusRules.cpp`: the five statuses.
- `PerkRules.cpp`: the five perks, plus the Dark's extra damage.
- `Moments.cpp`: who acts at each moment, and in what order. Each moment is raised from exactly one spot.
- `FightSteps.cpp` has the turns and `FightEffects.cpp` the effects.

`content` now loads `finds.json`, triggers, perks and the new effect fields, with the problems worded exactly as `docs/DATA.md` gives them. The only shared header I touched is `Fight.h`: one private member (the next number for an added card), in the part its comment leaves to the implementation.

**3. The screen and saves.**
- **Before a fight** you choose the enemies, the deck (starting deck or one of every card), and one find or none, then press Start. The choices stay set for the next fight.
- **During a fight** the screen shows statuses on you and each enemy, your finds (broken ones marked), the Gear in play and the cards used up. Where long card texts, long status lists or a crowded hand wouldn't fit, the text is drawn at half size.
- **Saves.** I left the shared `Record.h` alone. A save is now three lines (`foe`, `deck`, `finds`) followed by the record exactly as before. A record on its own, like the golden one, still replays: with the starting deck and no find.
- **The runner** takes the foe named on its command line first, then the save's own `foe` line, then the file's name.
- I replayed two saves the game made, and the runner reached a hash both times. `tests/CheckRunner.cmake` now also checks a save that names its foe.

**Decisions for you:**
- **Where saves keep how a fight began.** It sits in lines before the record rather than inside the record. `docs/ARCHITECTURE.md` describes the record as holding how the run began, so you may want it moved into the record when runs arrive in Chapter 16. `docs/DECISIONS.md` doesn't record this choice yet.
- **The "one of every card" deck follows `cards.json`.** It's every card there, sorted by id, so adding cards in Chapter 18 will change what old saves replay. Retuning a card has the same effect today, until the data's fingerprint joins the record.

**How to check it:**
1. Run `ctest --preset windows-debug` after the build commands in `AGENTS.md`.
2. Play `Wickdown.exe`: try both decks and a few finds.
3. Replay a save with `runner.exe replay out\build\windows-debug\saves\<file>`; it should print a hash.

I also updated `AGENTS.md` with the choice screen, the save format, the runner's foe order and where each rule lives.

To look at the screens offscreen, I built a throwaway program in `out\scratch\shots` (git ignores `out\`), outside the project. Its pictures are in `C:\LCPPBBG\WITH AI\pilot\out\scratch\shots\pictures`, including one with every status, a broken find and an eight-card hand. That folder and `out\scratch\build.ps1` can be deleted whenever you like.
