# The Contract Writer's Report, Chapter 14

19 November 2026. A fresh Claude instance (Claude Opus 5.5, as a Claude Code subagent), given the book's game as Chapter 13 left it (`14e51c6`), its standing orders, and the brief in `contract-brief.md`, which it read from that file, word for word. The harness's counters at its hand-back stood at 232 tool uses, 615,679 tokens and 3,755,565 ms, about 63 minutes. What it said, word for word:

---

I've written the Chapter 14 contract, with no code behind the headers and nothing committed. `check.ps1` fails, as any contract alone must: in the Debug build, 134 of the 340 test cases in `tests.exe` fail because the rules don't do parts or dev commands yet, and it stops there. Every other check passes in all three builds, including the book's tests, the golden records, and the include, length, test-file, whole-number and contract checks.

At this stage 101 earlier test cases fail too. I went through every failure: each one is waiting on parts (events with no parts yet, or intentions compared with their parts). None fails for any other reason.

**How I checked the tests.** I wrote a throwaway implementation in the rules' own .cpp files and built it with the presets. Against it, all 340 test cases, the book's tests and the golden records passed in Debug, Release and AddressSanitizer. I also broke it on purpose 15 ways (Floor order, perk order, Night Eyes, a Bleed's `by`, card numbering, record order, the hash taking in parts, and others), and the tests caught every one. Then I removed it with `git checkout`, so it isn't in the diff. After that I added two small checks that compare whole parts to Chapter14PartTests.cpp; those never ran against the throwaway code, though the same parts were already checked in text form there.

**What I wrote**
- **`Part.h`** (new): `PartKind` and `Part`. The fixed order is the order of the kinds; Status parts follow `STATUSES`; Perk parts come in the order the hero has the perks, finds first and then Gear as it went into play. It's listed as vocabulary in `tests/SharedHeaders.cmake`.
- **`Event.h`**: `parts`, `by` and `id` added at the end of `Event`, and `HealthSet` added at the end of the event kinds.
- **`View.h`**: `Intention::parts`, which defaults to one Base part of the number, as `hits` defaults.
- **`Choice.h`**: `GiveCard` and `SetHealth`, the `id` and `amount` fields, and `giveCard(id)` and `setHealth(amount, target)`.
- **`Fight.h` and `Record.h`**: the rules and the record lines.
- **Tests:** six new Chapter 14 test files (38 test cases), plus `Chapter14Helpers` and `PartCheck`.
- **Also:** small edits to `docs/ARCHITECTURE.md`, and `tests/contracts.sha256` rewritten. I took your brief as the OK for that rewrite.

**Choices the brief didn't make**
1. The hash leaves out parts, `by` and `id`. That way the golden records keep their hashes and `RULES_VERSION` stays 2.
2. Intention's `==` compares parts, because the player sees them. Twelve earlier checks in five files compared whole intentions whose numbers have parts other than the Base part. I spelled out their parts and changed nothing else.
3. `checkEventsAddUp()` now checks every event's parts, so all the earlier fight tests check parts too. Under AddressSanitizer this costs almost nothing.
4. Only `Damaged` and `GuardGained` carry parts. Every other event keeps no parts, `by` HERO and no `id`.
5. A Bleed's damage has one part, a Status part for its Bleed. Its `by` is its holder, and it has no `id`.
6. Night Eyes' IgnoreDarkDamage means there's no Dark part at all, rather than a negative Perk part. Each DarkHitsHarder perk is its own Perk part, carrying the id of its find or Gear card.
7. A part is there only when it changes the number, but the Base part is always there, even at 0. The Floor part comes last.
8. Where a number came from: a card gives its id, an enemy's move its move id, a find's trigger the find's id, and a Gear trigger the card's id. An enemy's own trigger has no id.
9. A hit's parts add up to all it dealt. Its `amount + blocked` can be less, when the target had less health left or the Lucky Carabiner kept the hero at 1.
10. `GiveCard` puts one copy of any card the catalog has at the end of the hand. It's numbered like an AddCard card, makes `CardAdded`, costs no Stamina and sets off no moment.
11. `SetHealth` works on the hero (with `NO_TARGET`) or on a living enemy, from 1 to their most health, so it never kills. It always makes one `HealthSet` holding the new health, even when the health is unchanged, and sets off no moment. An enemy keeps the plan it has.
12. The record lines are `give heavy_hammer`, `health 20` and `health 5 0` (the enemy's place goes last, as in `play`).

**Left for the builder:** everything behind the headers. That includes the runner's and game's text for `HealthSet`, the dev screen itself, and the records section of `AGENTS.md`. Once it's built, a golden record that uses the dev commands would be worth adding.

**Things to raise with you**
- **The design section is missing.** `docs/DESIGN.md` on the `pilot` branch has no "Every number explains itself" section, so I worked from your brief's sentence.
- **I briefly saw another branch.** Searching git history for that section with `--all` showed one sentence of another branch's `DESIGN.md`, plus a file name and a comment line from its tests. I stopped there and looked at nothing more on other branches.
- **The bot will need to skip the dev commands.** The rules allow them whenever any choice is allowed, so a later list of legal choices should leave them out.
- **A contract job can never pass `check.ps1`.** `AGENTS.md` might say how such a job counts as done.

Files are in `C:\LCPPBBG\WITH AI\pilot`:
- src\rules\Part.h
- src\rules\Event.h
- src\rules\View.h
- src\rules\Choice.h
- src\rules\Fight.h
- src\rules\Record.h
- tests\contracts\Chapter14Tests.cpp
- tests\contracts\Chapter14PartTests.cpp
- tests\contracts\Chapter14IntentionTests.cpp
- tests\contracts\Chapter14SourceTests.cpp
- tests\contracts\Chapter14DevTests.cpp
- tests\contracts\Chapter14RecordTests.cpp
- tests\contracts\Chapter14Helpers.h
- tests\contracts\Chapter14Helpers.cpp
- tests\contracts\PartCheck.h
- tests\contracts\PartCheck.cpp
