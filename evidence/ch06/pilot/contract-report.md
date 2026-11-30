# The Contract Writer's Report, Chapter 6 (Pilot)

18 November 2026. A fresh Claude instance (Claude Opus 5.5, as a Claude Code subagent), given only the game as Chapter 5 left it, in `C:\LCPPBBG\WITH AI\pilot` on the branch `pilot`, its standing orders, and `contract-brief.md`. The harness's counters at its hand-back stood at 71 tool uses, 406,149 tokens and 2,668,875 ms, about 44 minutes. What it said, word for word:

---

The Chapter 6 contract is written and not committed. Everything compiles at `/W4 /WX`, Chapter 5's tests included. `tests.exe` fails to link on exactly three functions: `Catalog::findCard`, `needsTarget` and `FightState::describe`. The include check passes, and I didn't run the game.

To check that the tests are right, I wrote a throwaway implementation in my own folder under the git-ignored `out/`. Against it, all 22 test cases pass (Chapter 5's 5, Chapter 6's 17). I then planted 32 likely bugs one at a time, such as Stamina carrying over or Guard ignored, and some test caught every one. I've deleted that implementation, so the builder starts from nothing.

## What I wrote
- **New in `src/rules`:** `Card.h` and `Effect.h`, with the names from your brief.
- **Changed shared headers:** `Catalog.h`, `Choice.h`, `Event.h` and `Fight.h`. I took your brief as the OK for these. `Fight.h`'s comments now state the rules of a turn.
- **Tests:** `tests/contracts/Chapter06Tests.cpp`, 498 lines.
- **Test helpers:** `copies`, `setupWith` and `idsOf`, plus more (see below). `testCatalog()` gains made-up content.
- **Lists:** the new test file is in `tests/CMakeLists.txt`, the two headers are in `src/rules/CMakeLists.txt`, and both are on the include check's vocabulary list.

## What I chose that the brief didn't say
- **`describe()`** belongs to the state, `fight.state().describe()`, so a test can change one field of a copy and see the text change. The layout isn't fixed.
- **Card numbers** are each card's place in the setup's deck, from 0. Events carry a `Card`. Damaged's `amount` is the health lost, and `blocked` is the Guard used up, which never appears as GuardLost.
- **Order of a play's events:** Played, then StaminaChanged (skipped if the card costs 0), the effects' events, then Discarded. FightWon comes last.
- **Order of a turn:** the end-of-turn discards and the lost Stamina come between TurnEnded and the next TurnStarted. Unspent Stamina is lost as the turn ends. No event reports a change of 0.
- **Piles:** the draw pile's first card is drawn next. A played card's gap in the hand closes up, so hand places shift. The discard pile keeps the latest card last.
- **Targets:**
  - A card with no target must be given `NO_TARGET`, so each play has exactly one Choice.
  - A targeted card needs a living enemy.
  - A dead enemy keeps its place at 0 health.
  - A card's hits left over once its target dies are lost, not moved to another enemy.
- **`checkSetup()`** now also rejects unknown card ids. An empty deck is still allowed, because Chapter 5's setups have none.
- **Card text** is exactly the design table's: "Deal 5 damage" and "Gain 4 Guard". Both cards are Starter rarity.
- **Made-up test content:** a husk with 3 health, Shield Enemy (gives a chosen enemy 6 Guard, cost 0), Double Hit and Heavy Hit (cost 2). The two starting cards alone can't test Guard taking a hit, a card that hits twice, or costs other than 1. As a result, the contract requires every effect to work at any target.
- **More test helpers:** `refuses`, `choose`, `kindsOf`, `amountsOf`, `cardsOf`, `splitAt`, `checkEventsAddUp`, and a printer that shows a failed check's cards as `brace#3`. They keep the test file under 500 lines, and later contracts can reuse them.
- **`Choice::play()`** is defined in its header, like `endTurn()`.

## Left for the builder
- All the code behind the headers, with new `.cpp` files added to `src/rules/CMakeLists.txt`.
- What the fight does with an unknown card in its setup, and how `describe()` lays out its text.
- The game and the runner: they still build, but their setups have no deck, they print the new events as "Unknown", and the debug screen can't play a card.

## What the contract should settle but couldn't
1. **Chapter 7's shuffle.** Most tests rely on the deck being drawn in its given order, as you asked. If Chapter 7 shuffles the deck when a fight starts, those tests break. I suggest the setup's deck stays the first draw order, the run shuffles it before the fight, and the fight shuffles only the discard pile when the draw pile runs out.
2. **Running out of cards.** In Chapter 6 a turn draws only what the draw pile holds. With the design's deck as it stands (4 Pick Swing, 4 Brace), the game runs dry on turn 3, and 20 damage can't kill the 24-health Crawler, so the Chapter 6 game can't be won. The tests avoid that case. Should the debug fight get a bigger deck, or should the discard pile be reused in order until Chapter 7?
3. **Enemies' Guard.** Enemies have no turn until Chapter 7, so their Guard never runs out in Chapter 6. The tests only check that it isn't lost when the hero's turn starts.
4. **Retuning.** The tests check the design's numbers. If Chapter 27's balance runs retune a starting card, a contract test has to change.
5. **The draw pile's order** is now in the fight's state, which the View must later hide. Until the View exists, nothing stops the debug screen from showing it.

## How to check
Run `git status` in `C:\LCPPBBG\WITH AI\pilot`. Then build with the preset commands in `AGENTS.md` and expect the three link errors above. `ctest --preset windows-debug` reports the include check as passed and `tests` as "Not Run". The preset's build folder, `out/build/windows-debug`, is still there. I didn't change `AGENTS.md`, since I learned nothing new about building.
