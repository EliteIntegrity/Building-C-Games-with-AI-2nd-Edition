# The Bot Builder's Report, Chapter 28's Evening

28 November 2026. A fresh builder, from `evening-brief.md`, in `pilot-bot` on the branch `bot`, one of three at once. The harness's counters: 124 tool uses, about 52 minutes and 245,760 tokens. What it said, word for word:

---

`.\check.ps1` failed, as it has to while the other two builders' parts are unfinished. It stopped at the windows-debug preset with "check.ps1 FAILED: the windows-debug preset failed, as shown above, and nothing after it was run." 14 of that preset's 15 CTest entries passed. Only `tests` failed: 13 of its 780 cases, and none of them are the bot's. Because it stopped there, I ran the other three presets by hand:

- **windows-release and windows-asan:** each passes 13 of 13 checks, and `book_tests` passes.
- **web:** 18 of 18 checks pass, and `book_tests` passes in Node.
- **`tests`:** in every preset, Node included, the same 13 cases fail and no others.

Nothing is staged or committed, and I used about an hour.

## What I built
Only the files the owners table gives me changed, plus `docs/MAP.md`, written again by the docs check.

- **ready** (`src/bot/Bot.cpp`): when there's no Gear, Might or Footing to play, the bot now plays, in this order:
  - a card for the Light, when the Light is at most 4 and no card in the hand is stronger in the Dark;
  - a card that puts the lamp out, when a card stronger in the Dark is in the hand and both can be paid for;
  - a card that draws without lowering the Light, if it costs 0 or less than the Stamina and there's a card to draw.
- **lean** (`src/bot/RunRules.cpp`): it takes only Gear with a TurnStart trigger.
- **camp** (`src/bot/RunRules.cpp`): it mends the rarest card that isn't a starting card, then the dearest, then the first. With none, it trims the lamp; with neither, it mends the first card it may.
- **Counting** (`src/bot/Count.h` and `Count.cpp`): the new "How It Counts" terms. I also brought `src/bot/README.md` up to date.
- **Tests first:** `tests/engine/BotRulesTests.cpp` has 8 cases of my own, and `tests/engine/BotGearTests.cpp` is rewritten for the narrower lean. With the old bot built against them, every one of those cases failed. Now they pass, as do all 5 of the contract's bot cases and all of Chapter 26's.
- **Golden batch:** `tests/batches/seeds-1-10.txt` is made again with the Release runner (4 won, 6 lost). It matches in all four presets. No other golden file reaches the bot's play.
- **How fast:** in Release, `runner batch 1000 1 out\speed` took 3,635 ms, 16,506 runs a minute. Other builders were using the machine at the same time.

## The base batch, new bot against old, seeds 1 to 10,000
These were played with copies of the Release runner in `%TEMP%\wickdown-trial\bot-evening`; the `numbers.txt` for each is under `old\base` and `new\base`.

| | Old bot | New bot |
|---|---|---|
| Runs won | 2,118 (21.2%) | 2,598 (26.0%) |
| Runs stopped | 0 | 0 |
| Lost on levels 9 to 13 | 7,070 of 7,882 | 6,500 of 7,402 |
| Reached the boss | 7,389 | 7,977 |
| Health lost in upper-cave fights | 43,464 | 23,268 |

- **The targets:** `target wins`, `target losses` and `target decks` are all `yes`. No card is in more than 44% of won decks; the Heavy Hammer is in 1,127 of 2,598.
- **`runner compare` (old, then new):** `better`, 1,400 seeds to 920.
- **No card better left untaken:** not measured. That needs the long job run again with the new bot.
- **Time:** the batch took 36 seconds, 16,474 runs a minute, and `runner numbers` 147 seconds.
- **One move the other way:** hard fights in the upper caves are won less, 830 of 910 against 742, and losses on level 4 doubled, 80 to 168. Every other level improved.
- **What the bot never takes:** Gear without a TurnStart trigger (the Ear Trumpet, Padded Harness, Leather Apron, Polished Mirror, Smoked Goggles, Night Eyes and Trotline) and every lamp card. Only take batches judge them. Trim the Wick is never passed now; it was passed 7,667 times before.
- **John's seed, 683113654:** still won on level 13, hash 698d9e6426185deb.

## What waits for another builder
The 13 cases that fail are the journal builder's 7 and the words builder's 6, the same ones that failed before I started, with the same failure counts. Nothing of mine waits on either of them.

After the merge, two of their cases, "A real fight's choices note what the caver saw" and "A camp's mend shows what it makes of each card", will play runs with the new bot, through `playedTo()`. So they should be checked against the merged bot.

## For you to decide or add
1. **A card that puts the lamp out and is also stronger in the Dark** counts its own cost twice in the Stamina check, because `docs/BOT.md` says "a card in the hand". No real card is both today. A case in `BotRulesTests.cpp` holds that reading.
2. **Plays that need a target:** when the bot plays one for the Light or for a draw, such as Lantern Swing or Follow Through, it aims at the leftmost living enemy, the first such Play in the list, not the enemy nearest death. That's the contract read literally; you may want it worded as "at the enemy nearest death".
3. **For the docs:**
   - In `docs/BALANCE.md`, John's seed table should now say the new bot still wins on level 13.
   - In `docs/HANDOFF.md`, the long job's "35 are worse when taken" was measured with the old bot. Round 3's proposals need the long job run again before you act on them.
