# The Contract Writer's Report, Chapter 7 (Pilot)

18 November 2026. A fresh Claude instance (Claude Opus 5.5, as a Claude Code subagent), given only the pilot's game as its own Chapter 6 left it (`2146614`), read-only access to the three files `contract-brief.md` hands over, its standing orders, and the brief. On this computer, the folder the brief calls `contracts/ch07/src/rules` is `contracts\src\rules`, and the instance was told so. The harness's counters at its hand-back stood at 134 tool uses, 465,894 tokens and 2,975,833 ms, about 50 minutes. What it said, word for word:

---

I've written Chapter 7's contract: the public headers and the tests, with no code behind the new declarations. Nothing is committed, per the standing orders. The full project builds under `/W4 /WX`. The game and runner link, and the test programs stop only at the 10 functions the builder still has to write. To confirm the tests' numbers are right, I wrote a throwaway implementation of the contract in the git-ignored `out/` folder and deleted it afterwards. All 73 tests pass against it in Debug and Release, as do the book's 12 Chapter 6 tests. I also planted 22 deliberate mistakes in it, and the tests caught every one.

**What I wrote**
- **The book's files:** `Rng.h`, `Rng.cpp` and `Hash.h` are copied into `src/rules`, identical apart from line endings. The book's folder holds them with CRLF endings, and this repo stores LF anyway. `Rng.cpp` is now built into the rules library.
- **Headers:** `Effect.h`, `Enemy.h`, `Catalog.h`, `Event.h` and `Fight.h` are changed, and `View.h` and `Record.h` are new. Every name in your brief is there.
- **Test helpers:** `setupWith()` now turns `shuffleDeck` off. I added `firstFight()`, `playSimply()` and a small `recordOf()`, plus made-up cards and enemies for the new effects, targets and moves. `checkEventsAddUp()` now follows the Light, shuffles and losing.
- **Tests:** 50 cases in five files, `Chapter07Tests.cpp` plus `Effect`, `Enemy`, `Lamp` and `Record` files. You named one file, but one would break the 500-line rule.
- **The golden record:** `tests/records/first_fight.txt`, seed 7 and 23 choices. It wins on turn 5 with 46 health, never leaves the Bright, and covers Trims that reshuffle mid-card, a Hunker and four reshuffles.
- **Build files:** the CMake lists include the new files, and `RECORDS_DIR` tells the tests where the records are. The include check now lists `View.h` as the View and `Record.h` as a front.

**Choices the brief didn't make**
1. **The View has its own header.** `MAX_LIGHT`, `BRIGHT_LIGHT` and `Visibility` live in `View.h`, so the bot can include it without the fight. `Fight.h` includes it.
2. **Random numbers:** shuffles use the `Shuffles` stream and random targets use the `Fights` stream, both made from the fight's seed. Both streams and the seed sit in `FightState`, so tests can read them and `describe()` shows how many numbers each has used.
3. **Random targets:** a random enemy is picked from the living, counted from the left, afresh for each hit. A number is drawn even when only one enemy is alive, and none when no enemy is.
4. **Start of a turn:** the hero's Guard goes first, then the lamp burns down. That way a find that gives Guard when the Light drops keeps it.
5. **The enemies' turn:** every enemy's Guard goes before any enemy moves. `EnemyMoved` carries the move's place in the enemy's list of moves.
6. **Losing:** at 0 health the rest of the choice is skipped. A card that did it still goes on the discard pile, so no card goes missing. `FightLost` comes last, and the hero has no `Died` event.
7. **Intentions:** the kind and number may each be absent, so a hidden part isn't in the View at all. An Attack's number is its first Damage, a Guard move's is its first Guard, and a Trick has no number.
8. **Effects that need no target:** Draw, GainStamina, ChangeLight and SetLight ignore their target, and cards aim them at Self.
9. **Shuffled:** the event only appears for a pile that has cards, so Chapter 5's empty-deck test still holds. `checkSetup()` now refuses a Light outside 0 to 10.
10. **Records as text:** `version N`, then `seed N`, then one line per choice: `end`, `play 3 0`, or `play 1` for a card with no target. Windows line endings are accepted. `replay()` refuses another version, another seed, or a fight already under way, and stops at the first choice the fight refuses.
11. **The hash:** FNV-1a over `describe()` plus every event. As in Chapter 6, the text's layout is the code's to choose.
12. **The deck and first fight:** `starterDeck()` is a free function in `Catalog.h`, in the design's order, which matters because the shuffle starts from it. `firstFight()` returns a setup with seed 7.
13. **Damage in the Dark:** the Dark's extra 2 damage is left to Chapter 11, as the design's chapter table says. No test counts damage dealt in the Dark, so Chapter 11 won't break them.

**Left for the builder**
- All the code behind the headers, listing the new `.cpp` files in `src/rules/CMakeLists.txt`.
- `tests/records/first_fight.hash`. Once every other test passes, the golden test fails and prints the hash to save there.
- The game and runner, which still build but show nothing new from this chapter yet.

**Decisions for you**
1. **The golden hash:** it depends on how `describe()` and the events are written out, so it can't exist before the code does. Every reader's hash will differ unless the contract fixes that text, which would override Chapter 6. Who should save the hash file: the builder, or would that count as editing a contract?
2. **The rules version:** `RULES_VERSION` is a single number, but the architecture wants it in two parts. Chapter 8 will have to change `Record.h`, and the golden record will need making again.

**Things the contract can't settle yet**
- **Records hold no setup:** that's as the brief asked, so a record only replays alongside its setup. Chapter 16 will need one.
- **Intentions show one number:** multi-hit attacks will need a hit count. Chapter 11 must say whether the number includes statuses and the Dark's extra damage.
- **No hand limit:** the architecture's tuning table expects one, but Draw has none yet.
- **Bad enemy data:** a move aimed at Chosen, or a pattern naming a missing move, isn't tested. Chapter 8's content checks should refuse both.

To check the contract yourself, configure and build. The only link errors should be `starterDeck`, `findMove`, `Fight`'s `view`, `visibility`, `seenIntention`, `seed` and `hash`, `Record`'s `toText` and `fromText`, and `replay`. Then `ctest --preset windows-debug -R includes` should pass.

The headers are in `C:\LCPPBBG\WITH AI\pilot\src\rules\`, the tests and helpers in `C:\LCPPBBG\WITH AI\pilot\tests\contracts\`, and the golden record is `C:\LCPPBBG\WITH AI\pilot\tests\records\first_fight.txt`.
