# The Contract Writer's Report, Chapter 12

19 November 2026. A fresh Claude instance (Claude Opus 5.5, as a Claude Code subagent), given the book's game with the design's change on chance committed as `3c78265`, read-only access to the two files its brief hands over, its standing orders, and the brief in `contract-brief.md`, which it read from that file, word for word. The harness's counters at its hand-back stood at 199 tool uses, 701,459 tokens and 3,472,440 ms, about 58 minutes. What it said, word for word:

---

I've written the Chapter 12 contract and committed nothing. On its own it builds with no warnings, the include check passes, and the five `pick()` tests pass. Everything else fails until it's built: the current loader refuses the new `chances` field and the `summon` effect. That's the same state Chapter 11's contract was in.

To check the tests themselves, I wrote a throwaway implementation. Against it, all 300 test cases passed (57 of them new), the book's tests passed apart from their one marked failure, and all four CTest checks passed, both golden hashes included. Then I put the 12 builder files back exactly as committed, and a search confirms none of that code is left. I also worked out the `pick()` places separately and they match the book's code.

**What I wrote**
- **Copied unchanged:** `Rng.h` and `Rng.cpp`, byte for byte.
- **Shared headers, no code behind them:**
  - `Enemy.h`: `Pick`, `ChanceDef`, `When`, `RuleDef`, and `chances` and `rules` on an enemy.
  - `Effect.h`: `Summon`, the effect's `enemy`, and `MOST_ENEMIES = 5`.
  - `Fight.h`: an enemy's `planned` and `rulesUsed`, with the rules for planning, calling and winning.
  - `Event.h`: `Arrived`. `View.h`: `Intention::acts`. `Record.h`: a note that `RULES_VERSION` stays 2.
- **`docs/DATA.md`:** every new field, and the exact words of each new problem.
- **`data/enemies.json`:**
  - Tunnel Worm: 36 health. Its pattern is a chance between Crush (12 damage, weight 2) and Lash (6 twice, weight 1), then Burrow (14 Guard).
  - Swarm Mother: 60 health. Sting (8) or Shelter (6 Guard to every enemy) by chance, twice, then Call the Swarm (two Drip Bats). That calls every third turn.
  - Neither has a rule, because the design gives them none.
- **Tests:** 12 new files covering everything the brief listed, including where plans, calling and rules meet the statuses, the Dark and the moments. I updated the test helpers so the event check follows `Arrived`.

**What I chose that the brief didn't say**
- **When plans are made:** once the TurnStart moment is done, so plans see the Light after it burns down. Only enemies already there when the turn started plan.
- **Rules:**
  - A rule's move takes its turn's place in the pattern, and the pattern moves on as usual. That keeps "every third turn" on schedule.
  - The first rule that hasn't acted and holds wins, one per plan.
  - "Below half" means twice the health is less than the most.
- **Calling:**
  - `Arrived` carries the new enemy's place and its health.
  - The limit counts only living enemies.
  - An enemy called in doesn't act at the moment it arrived in.
  - One called during the enemies' turn has its statuses tick with the rest.
  - Nothing joins at FightEnd.
  - A call in the step the last enemy died in keeps the fight going.
  - `summon` is allowed on cards, moves and triggers.
- **Data words:**
  - A chance can't share an id with one of its enemy's moves, and a pick names only moves.
  - The pattern's problem words now say "moves or chances".
- **Golden records:** `describe()` writes plans and used rules only when there are some. So both golden records keep their hashes, and the version stays 2.

**Decisions for you**
- **Earlier tests had to change.** No default for `acts` keeps every earlier check passing, because "it shows whatever the Light" contradicts the old "in the Dark nothing shows". I made `Intention{}` mean "nothing at all". Four checks now expect `Intention{.acts = true}` in the Dark: in `Chapter07LampTests.cpp`, `Chapter11DamageTests.cpp`, `Chapter11FindTests.cpp`, and the copy of the book's test in `tests/book/Chapter07Tests.cpp`. Separately, the effect-kind list in `Chapter08EffectTests.cpp` and the pattern words in `Chapter08EnemyTests.cpp` changed to match the new format. Do you accept these changes, including the one to the book's copy?
- **Where the enemy limit lives.** `docs/ARCHITECTURE.md` says the most enemies a fight can hold belongs in `tuning.json`, but the brief made it the constant `MOST_ENEMIES`. A constant can't be tuned in Chapter 27 without a rebuild. I left the architecture doc as it was; should the limit stay a constant?
- **Field names the brief didn't fix:** `Pick` has `move` and `weight`, `ChanceDef` has `id` and `picks`, and `RuleDef` has `when` and `move`. The book's later tests may name them differently.
- **"Arrived after the turn began":** I read the turn as starting at TurnStarted, so an enemy called in during the turn's start waits a turn.

**Left for the builder**
- **All the code:** plans, chances, rules, calling, intentions and `describe()` in the rules; the new fields and fingerprint in the loader; and `Arrived` in the game's and runner's event names.
- **Two traps the throwaway hit:**
  - Enemies can now be added in the middle of an effect, which can leave references into the enemy list pointing at nothing.
  - The loader needs the enemy ids before it reads `cards.json`, without changing the order problems come in.
- **Not done yet:** the game and runner can't offer the new enemies as foes yet.

**How to check:** build and run the tests as `AGENTS.md` shows. To see the parts that pass now, run `.\out\build\windows-debug\tests.exe --source-file=*Chapter12RngTests*`.

Everything is in `C:\LCPPBBG\WITH AI\pilot`. The new tests are the files named `tests\contracts\Chapter12*`.
