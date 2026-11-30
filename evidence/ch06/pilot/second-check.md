# The Second Check, Chapter 6 (Pilot)

18 November 2026. After the pilot's Chapter 6 was committed as `b31d681`, a fresh Claude instance was asked to run the book's own Chapter 6 tests against the pilot's game. It was given the pilot's folder, read-only access to `contracts\ch06`, its standing orders, and this brief, word for word:

---

The book this game follows has its own tests for Chapter 6, in its repository at `C:\LCPPBBG\WITH AI\contracts\ch06\tests\Chapter06Tests.cpp`, with its helpers in `TestHelpers.h` and `TestHelpers.cpp` beside it. Our Chapter 6 contract was written separately, from the same brief, so the book's tests won't compile here as they are. I want them as a second check on our game.

Copy `Chapter06Tests.cpp` into a new folder, `tests/book`, and change only what it takes to compile against our contract: names, and conventions the two contracts chose differently, such as where `describe()` lives or the number a card's numbering starts from. Never change what a test checks. If a book helper is missing here, write it in `tests/book`, not in our contract's helpers. Add the folder to the build as a test program of its own, `book_tests`, which CTest runs beside the others. Then build it and run it.

Tell me which of the book's tests pass and which fail. For each change you made, and each failure, say whether it's a different name, a different convention or a different rule, and for a different rule, which game is right by `docs/DESIGN.md`, or whether the design leaves it open.

---

## Its Report

The harness's counters at its hand-back stood at 44 tool uses, 163,256 tokens and 467,846 ms, about 8 minutes. What it said, word for word:

All 12 of the book's Chapter 6 tests pass against our game, with 90 of 90 checks. `ctest` passes all three entries (`tests`, the new `book_tests` and the include check) in both the Debug and Release builds. No rule difference came up, so the question of which game `docs/DESIGN.md` favours didn't arise. I didn't start the game and didn't commit anything.

**Passing:** all 12.
- The starting cards are the ones in the design
- checkSetup() says what's wrong with a setup
- Pick Swing deals 5 damage for 1 Stamina
- Brace gives 4 Guard for 1 Stamina
- A card can't be played without enough Stamina
- A refused choice changes nothing
- An attack needs an enemy, and a skill takes no target
- A dead enemy can't be targeted
- Guard runs out at the start of the next turn
- Each turn starts with 3 Stamina and 5 cards drawn
- Killing the last enemy wins the fight, and ends it
- A play is logged as events, in order

**Failing:** none. The one failure along the way was a convention, not a rule. With only the changes needed to compile, 11 passed. "A play is logged as events, in order" failed with `CHECK( -1 == 2 )`, because the book's StaminaChanged event gives the Stamina left (2) and ours gives the change (-1). Both mean 1 of 3 was paid, so I translated it.

**Changes to the copy:** the copy is `tests/book/Chapter06Tests.cpp`.

| Change | Lines | Kind |
|---|---|---|
| `Choice::play(n)` becomes `Choice::play(n, NO_TARGET)` | 5 | Convention: the book's `play()` fills in no target by default; ours must be told |
| `fight.describe()` becomes `fight.state().describe()` | 2 | Convention: where `describe()` lives. Both describe the whole fight state, so the check is the same |
| `event.id` becomes `event.card.id` | 2 | Name: our Event holds the whole card |
| `guarded` becomes `blocked` | 1 | Name |
| StaminaChanged `amount == 2` becomes `== -1` | 1 | Convention: the Stamina left against the change. The line has a short comment saying so |
| The comment "an attack needs a target" moved to its own line | 1 | Layout only: the longer call would have taken the line past 80 characters |

**Helper:** the book's `setupWith()` puts one dummy in the fight when it's given no enemies, and ours always needs the enemies. That's a convention, so I wrote the one-argument version in `tests/book/TestHelpers.h` and `.cpp`. That header includes our `tests/contracts/TestHelpers.h`, so the copy's own `#include "TestHelpers.h"` stays as the book wrote it. The other helpers (`testCatalog()`, `copies()`, `idsOf()`, `lastEvent()`) already exist in ours under the same names. Our `testCatalog()` also has a husk and three made-up cards, which no book test notices.

The card numbering you mentioned didn't need a change: the book counts cards from 1 and ours from 0, but none of the book's Chapter 6 tests read a card's number.

**Files:**
- New, in `C:\LCPPBBG\WITH AI\pilot\tests\book\`: `Chapter06Tests.cpp`, `TestHelpers.h`, `TestHelpers.cpp`.
- `C:\LCPPBBG\WITH AI\pilot\tests\CMakeLists.txt`: the new `book_tests` program, which CTest runs.
- `C:\LCPPBBG\WITH AI\pilot\CMakeLists.txt`: only the opening comment, which counted three programs.
- `C:\LCPPBBG\WITH AI\pilot\AGENTS.md`: the build section now names four programs and says CTest runs `book_tests.exe`. The standing orders ask for notes like this for the next session.
- Nothing in `src/`, `tests/contracts/` or the book's repository changed.

`docs/ARCHITECTURE.md` still says the tests are one console program. I left it alone because it's your map of the code.

**To check:** in the developer PowerShell, run `cmake --build --preset windows-debug`, then `ctest --preset windows-debug`. To see every change to the book's file in one place, run `git diff --no-index "C:\LCPPBBG\WITH AI\contracts\ch06\tests\Chapter06Tests.cpp" tests\book\Chapter06Tests.cpp`.
