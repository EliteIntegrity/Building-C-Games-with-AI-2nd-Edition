# The Seams Builder's Report, Chapter 28's Evening

28 November 2026. A fresh builder, from `seams-brief.md`, on `pilot` after the evening's three branches merged as `bfe3413`. The harness's counters: 252 tool uses, about 53 minutes and 389,703 tokens. What it said, word for word:

---

`.\check.ps1` passed. Its last line was: "check.ps1 passed: every preset built, and every check passed in each: windows-debug, windows-release, windows-asan, web." The browser check passed in Edge too. Nothing is staged or committed.

## What the merge had hidden
- **Only one case failed after the merge.** It was Chapter 23's title count, 8 buttons where the test wanted 7. The seen move's tip and the two cases that play runs with the new bot already passed as merged, on Windows and in Node.
- **The browser check had never run on tonight's work.** Each builder's `check.ps1` stopped at windows-debug, so the browser check never ran. It has now, and it passes.
- **The words part had two copies of each status's name.** Each builder wrote one, in `Moves.cpp` and in `Words.cpp`. There is now one, `statusName()`, in `Naming.h`.
- **A discovery's mend used the deck picker's old mending flag too.** The camp's new hook would have dropped its "To Firm Brace" captions. The discovery now hands the picker a face of its own that keeps them, and a check holds them.
- **`docs/ARCHITECTURE.md` still pointed at the owners table.** That line is fixed.

## What I changed
- **Chapter 23's test** now counts 8 buttons. I rewrote the hash list, and only three entries changed: that test, `docs/BOT.md` and `docs/BALANCE.md`.
- **The bot** aims a card it plays for the Light or a draw at the enemy nearest death, and `docs/BOT.md` says so. The golden batch is byte for byte the same, and John's seed still ends `won 13` with the same hash. Over seeds 1 to 10,000 it won 2,600, against 2,598 as merged.
- **The Light's words** stay up from their beat until the next Light change or the end of the playing out.
- **The camp** draws its mend page through the deck picker. `DeckPicker::open()` now takes a `CardFace` hook in place of its `mending` flag, and the camp's copy of the picker is gone.
- **`src/screen/EnemyName.h` is deleted.** The four screens that used it now call `words::enemyName()` and `words::theEnemy()`, and `EnemyNameTests.cpp` tests those directly. I fixed line 187 of `docs/DECISIONS.md`.
- **The lamp** says "Light 6".
- **Documents:**
  - `AGENTS.md`: the owners table is out, and the words part is described.
  - READMEs: words, screen, run (with the journal's button), table and bot.
  - `docs/HANDOFF.md`: brought up to date, at exactly 100 lines.
  - `docs/BALANCE.md`: John's seed is still won on level 13 by the new bot.
  - The map is written again.

I wrote a test that failed first for:
- the bot's aim (`BotRulesTests.cpp`);
- the Light's words held (`ToldTests.cpp`);
- "Light 0" (`FightScreenTests.cpp`);
- the picker's hook (`RunScreenTests.cpp`, which didn't compile without it).

Deleting `EnemyName.h` and merging the status names change nothing a player sees, so no test could fail first; the existing tests cover them.

## Decision for you
`docs/WORDS.md` line 31 still says the table shows the Light's words "for as long as the beat shows". That no longer matches your decision. Your OK covered only Chapter 23's test and `docs/BOT.md`, so I left this contract file alone. I recommend changing it to "from its beat until the next LightChanged's, or the end of the playing out". Yes or no? A yes needs the hash list written again.

A smaller point: a discovery's mend still shows only "To X" under each card, not the mended text in full as the camp now does. Matching the camp would be a small change if you want it.

Files are in C:\LCPPBBG\WITH AI\pilot:
- src\bot\Bot.cpp
- src\screen\run\ButtonScreen.h
- src\screen\run\RewardCamp.cpp
- src\screen\table\TableEffects.cpp
- docs\WORDS.md
