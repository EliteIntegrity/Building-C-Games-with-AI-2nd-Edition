# Balance Round 3

28 November 2026. The third round of measuring, as `docs/BALANCE.md` says, read from the long job of `docs/LONGJOB.md`, which played its 166 batches over 20,000 seeds each with the evening's better bot, at `bd5f750`, from 11:09 to 12:40. Then the proposals, for the owner to decide. The data is Round 2's, as the owner decided it, with the same fingerprint, `f197fe7a5a98e5d0`, that Round 2's long job played, so everything that moved between the two long jobs moved with the bot. Nothing in this round changed the game: every trial was played in a folder of its own in the system's temporary folder, `%TEMP%\wickdown-round3`, with a copy of the job's runner and data, and the one change to the bot was built into a runner of its own, from a copy of the source at `bd5f750`.

## The Four Endless Runs

The job's own check found one problem: in `take-limelight`, four runs were stopped as endless, seeds 1495, 9238, 17282 and 18190, each because one turn of a fight reached 1,000 choices.

- **They replay.** Each record replays with `runner run` to the hash on its line, and `runner batch 1 <seed> <folder> --take limelight` plays each again to the same stop.
- **What the records hold:** each ends with one choice made 993 to 996 times over, the Play of a Trim the Wick, the starting deck's "Gain 1 Light, then draw a card", which costs 0. Seed 1495 stopped at the boss, the Last Lamplighter, in turn 3; 9238 on level 4, against the Pale Crawler, in turn 3; 17282 on level 5, against a Gas Pocket, in turn 1; and 18190 on level 4, against the Rock Mimic, in turn 1.
- **What `runner show` shows,** at the first of those plays, is the same in all four: the Light at 10, its most; the draw pile empty; the discard pile holding one card, the other Trim the Wick; and two Limelights used up, one of them mended in 1495 and in 9238. Playing the Trim the Wick gains no Light, since the Light is at its most. Its draw finds the draw pile empty, so the discard pile is shuffled in, and it draws the other Trim the Wick. Then the one played goes to the discard pile. So the fight is just as it was, and the bot plays it again.
- **Why only with Limelight:** Limelight sets the Light to 10 and draws 3, and it's used up. So two of them early in a fight, in a deck not much bigger than the starting ten, empty the draw pile and leave the fight, and the only cards left to shuffle in are the Trims. In 17282 and 18190, the deck was the starting ten and two Limelights. In 9238 it was the same, with one Limelight mended to Limelight+, which draws 4, since the bot's camp rule mends its rarest card first. In 1495 it was those of 9238, a Scree, and a Pick Swing+ for one of the Pick Swings.

**It's the bot, not the game.** Ending the turn is always one of the choices, and a person would see that the Trim the Wick only draws back the other one. Nothing in the game makes the fight go on. It's the draw part of the bot's ready rule, `docs/BOT.md`'s "for a draw", which plays a card that draws whenever "there's a card to draw", counted as any card in the draw pile and the discard pile together. Here the only such card is the other Trim the Wick, so the same View comes back, and the bot, which keeps nothing between Choices, makes the same choice in it for ever.

**The shortest record:** 13 lines. It's the run from seed 18190, down to its first fight, against three Dust Beetles, with two Limelights given by the dev screen's command, so it needs no reward to take them:

```text
run
version 4
data f197fe7a5a98e5d0
seed 18190
path 2
give limelight
play 5
give limelight
play 8
play 2 0
play 2
play 6
play 8
```

The two Limelights draw the whole deck. Then Pick Swing spends the last Stamina, and the first Trim the Wick shuffles the Pick Swing back into the hand. After the twelfth line, `runner show` gives only two choices, `end` and `play 8`, Play Trim the Wick, with Stamina 0, the Light at 10, the draw pile empty and one Trim the Wick in the discard pile. After the thirteenth, it shows the same, word for word, and again after any number of `play 8` more. There, no rule before the draw part picks anything: no card finishes a Beetle, no Guard can be played with no Stamina, the Light is above `BRIGHT_LIGHT`, and no card in the hand is stronger in the Dark. So the bot picks `play 8`, as it did 996 times in the job's run of the same seed.

**The fix is the bot's,** so it's the owner's, in `docs/BOT.md`, and its test in `tests/contracts/Chapter28BotTests.cpp`. "How It Counts" would say: "**There's a card to draw** while the draw pile holds at least one card, or the discard pile holds one that doesn't draw." A card that draws is as the same paragraph already gives it, at the Light now. The new case: a View with the draw pile empty and only a card that draws in the discard pile, where the draw part picks nothing. It was tried, on a copy of the source at `bd5f750`, with that one change in `readyMore()`, in `src/bot/Bot.cpp`, built into a Release runner of its own:

- **The four seeds end:** 1495 lost on level 13, 9238 won on level 13, 17282 lost on level 13, and 18190 lost on level 13.
- **Nothing else changes:** its base batch, over the 20,000 seeds, has every line of the job's `runs.txt`, hash for hash, so `runner compare` gives `same`, 0 to 0. Its `take-limelight` differs from the job's in those four lines only, and its numbers have `endless 0`.
- **Limelight can be judged:** it's one of the 25 cards the bot's own picks never take, so its never batch is the base batch, line for line. Never taking it, 5,226 won; always taking it, 5,088; `worse`, 351 seeds to 213, with each half of the seeds `worse` too. That's Round 2's verdict, `worse`, 280 to 134. The bot played it 8,721 times and passed it 12.

With the fix, every play for a draw takes a card from the draw pile, or shuffles in one that doesn't draw. No other way for a turn to come back to the same View was found: each other card that costs 0 changes the Guard, the Light or an enemy's health as it's played, until its rule stops picking it or the fight ends.

**A question for the game, though it's not what stopped these runs.** A card that costs 0 and draws 2, played with a 0-cost attack, once the draw pile is empty, repeats for free, as long as the player likes. With two Trim the Wick+ and a Point Chisel in the hand and nothing in the draw pile, Point Chisel goes to the discard pile, and a Trim the Wick+ draws it back, with the other Trim the Wick+. A record of 41 lines, from the same first fight, with the dev screen's `give` for the cards, kills all three Dust Beetles in turn 1 that way, 2 damage and 2 Bleed a play, with its last Stamina unspent. The cards that draw 2 or more for 0 are Trim the Wick+, Feel the Way+, Burn the Oil and Burn the Oil+, whose Light can't fall below 0, and in the Dark Feel the Way and Night Work+; the 0-cost attacks are Thrown Rock, Knife in the Dark, Point Chisel and their mended forms. The record shows the first pair; the others are read from their cards. It ends fights rather than making them endless, so the batches can't find it, and the bot seldom has it, since its camps mend a starting card last. That's where Point Chisel+ costing nothing bites, below. Whether a card that costs nothing may draw more than one is the owner's question, and the design's. One answer is that no card costing 0 draws 2, such as Trim the Wick+ gaining 2 Light and drawing 1, which `tests/engine/MendedTests.cpp` still allows as better.

## Checking the Job's Numbers

Before believing any number, every check `docs/LONGJOB.md` lists was made again from the files, by a script written for this round, and a few were counted again with the runner, as Round 2's inspection did:

- **The same tools:** the job's copied runner has the Release build's hash, `965e9d95…`, its data is `data/` as it is, and `job.txt` names `bd5f750`, which is the repository's last commit.
- **All 166 batches finished:** each has its folder, `done.txt`, 20,000 records and no `playing.txt`, and no folder ends `.playing` or `.failed`.
- **The runs add up:** each `runs.txt` holds seeds 1 to 20,000 in order, and its ends are its summary's, which add up to 20,000. The only stopped runs are the four above.
- **The numbers add up:** each `numbers.txt` starts with its summary's lines. Its `lost on` lines are `runs.txt`'s lost runs, level by level, and its silver adds up. Its three targets are as they count again from its lines.
- **The data is as named:** every card's batches have the base batch's fingerprint, and every find's batch one of its own. Each find's copy differs from `data/` only in its `tuning.json`, which starts with that find alone.
- **The leanings held:** every never batch took its card 0 times, and every take batch took it. For the 25 cards the bot's own picks never take, the never batch's `runs.txt` is the base batch's, byte for byte.
- **The judgments:** all 95 were counted again seed by seed, from the two batches' `runs.txt`. Each matches what `runner compare` wrote in `judgments`, and the table in `results.txt`, notes too.
- **Counted again with the runner:** copies of three batches, `base`, `take-limelight`, with its four stopped runs, and `take-crowbar`, counted again with `runner numbers`, give a `numbers.txt` byte for byte the job's, which replays 60,000 records to their hashes. `runner compare`, run again on Shore Up's pair and Limelight's, gives the job's lines.
- **Played again:** 12 records, from 9 batches, find batches among them, replay with `runner run` to the hashes on their lines. Seeds 9001 to 9040 of `base`, 15001 to 15040 of `take-crowbar` and 1 to 30 of `find-chalk_bag`, played again with `runner batch`, give the same lines, and the records of the first 40 are byte for byte the job's.

So the job's numbers can be believed, with Limelight's verdict, `void`, read as `worse`, as above.

## The Table Against the Targets

| Target | Round 2's long job | Round 3's | Met |
|---|---|---|---|
| The bot wins 1 run in 5 to 1 in 3 | 4,302 of 20,000, 21.5% | 5,226, 26.1%, each half 2,600 and 2,626 | `target wins yes` |
| Losses mostly in the last third | 14,085 of 15,698, 89.7% | 13,001 of 14,774, 88.0% | `target losses yes` |
| No card in nearly every winning deck | Heavy Hammer the most, 40.0% | Heavy Hammer the most, 2,225 of 5,226, 42.6% | `target decks yes` |
| No card better left untaken | 35 `worse` | 36 `worse` and Limelight `void`, `worse` once fixed | no |

- **Where runs end:** none on levels 1 to 3, 6 or 12; 338 on level 4, against 151 in Round 2; 616 on 5, 453 on 7, 366 on 8; 650, 724 and 893 on 9 to 11, against 1,006, 1,116 and 1,463; and 10,734 at the boss. 15,960 runs reached the boss, against 14,802, and 32.7% of them won, against 29.1%.
- **One thing went the other way:** the upper caves' hard fight, the Moth Queen, won 1,546 of its 1,884 fights, against 1,733, which is why level 4's losses doubled.
- **The fights:** a `fight` in the upper caves cost 46,808 health over 54,035 fights, against 86,671, and the hero ended 80% of all fights in the Bright, as in Round 2.
- **The silver:** the bot spends less on cards, 541,450 against 673,550, as it takes less Gear, and more on finds, 238,920 against 137,160.
- **The verdicts:** of the 70 cards, 21 `better`, 12 `same`, 36 `worse` and 1 `void`, against 19, 16 and 35. Of the 25 finds, 22 `better`, 2 `same` and 1 `worse`, against 23, 1 and 1.

### What Moved Since Round 2

Every move is the bot's, since the data is the same:

- **No longer worse:** Heavy Hammer, Sledgehammer and Follow Through are `same`; Lantern Swing and Gaff Hook are `better`, z 2.6 and 3.8. Round 2's changes to them hold, now that the bot's other picks are better too.
- **Now worse:** Blasting Charge, Clove Hitch, Aimed Blow, Strike Unseen, Hide in the Dark and Smoked Goggles, from `same`, and Boulder Wall, from `better`. A card always taken is set against the bot's own pick in its place, and with the bot winning more on its own picks, that's a higher bar.
- **The rest that moved:** Catch Your Breath, Turn Up the Wick and Knife in the Dark went from `better` to `same`, and Scree, Eyes Adjust, Stone Saw and Whetstone from `same` to `better`.
- **What the evening's three changes did to the cards they meant to help:** Feel the Way is played now, 72,419 times, passed none, and went from z −14.0 to −3.2, still `worse`; Follow Through went to `same`. But Rope Line and Abseil, which draw too, went from −8.9 and −10.0 to −11.1 and −12.6. The Light's cards and the darkening cards are as `worse` as before, and Lights Out more so, −11.3 to −20.5. Only one of them, Feel the Way, left the "bot holds it" list.
- **The finds:** Spare Wick went from `same`, −1.6, to `worse`, −4.3; Oil Can from `worse`, −7.4, to `same`, −0.1; and Brass Compass from `better` to `same`. Seep Flask, 9,410 won, and Tin Reflector, 9,280, are still the strongest. Still off among the finds is Spare Wick alone; Canary Cage and Glowworm Jar are `better` over all the seeds, z 2.3 and 2.6, but neither half alone says so.

### Which Verdicts Judge the Bot

By the contract's own test, a card passed at least as often as it's played, six judge the bot, as in Round 2 but for Feel the Way: Douse, Burn the Oil, Magnesium Flash, Night Work, Snuff the Wick and Embrace the Dark. The bot now plays the Light's cards, the darkening cards and the draws, as the evening meant, so the other 30, and Limelight, pass that test. But the test is only how often the bot plays a card, not whether it plays it well. Reading what the bot counts against what these cards do, three of the bot's blind spots still judge most of them:

1. **The bosses' triggers and rules.** The Last Lamplighter gains 2 Might as each turn starts with the Light at 8 or more. The Unlit gains 2 Might as each turn ends in the Dark, and in the Dark its move is Devour, 24 damage. The bot counts no trigger, as `docs/BOT.md` says, and nothing tells it that putting the lamp out makes the Unlit Devour. Its hit and block rules play a card that lowers the Light for its damage or Guard, whatever the Light it costs. Three pairs show where the runs go. Each won run of the seeds only one batch of a pair won ends at a boss, and `runner show`, given its record less its last choice, names the boss:

   | The pair, first against second | Only the first won: at the Lamplighter, at the Unlit | Only the second won: at the Lamplighter, at the Unlit |
   |---|---|---|
   | The base batch, against starting with Spare Wick | 401, 1,424 | 41, 1,535 |
   | Lights Out never taken, against always taken | 89, 651 | 28, 107 |
   | Lamp Oil never taken, against always taken | 155, 998 | 56, 584 |

   One run in three meets the Lamplighter, and two in three the Unlit, alone or with a Wick Moth. So Spare Wick, 2 more Light as each fight starts, loses its runs at the Lamplighter, and only there: against the Unlit, it's a little better than none, 1,535 seeds to 1,424. Lights Out loses most of its runs at the Unlit, which Devours in the Dark. That judges the bot's play as much as the card: a player who knew the Unlit would hold Lights Out there, and might want Spare Wick anywhere but the Lamplighter. Close the Shutter, Rockfall, Blasting Charge and Magnesium Flash lower the Light the same way, and are read the same, from their cards. Lamp Oil loses at both bosses, so its trouble isn't only the bosses: below.
2. **Every enemy at once.** The hit rule weighs a card's harm on the enemy nearest death alone. So a card that hits every enemy is weighed as though it hit one, and in fights of two or three enemies the bot plays a Pick Swing, 5, before a Splinter, 2 and 2 Bleed. That's Splinter most; Rockfall, Lights Out and Blasting Charge hit hard enough on one enemy to be played anyway.
3. **What a card does next turn, and Gear's perks.** The bot counts Exposed on an enemy that has it, never ahead as a card gives it, so Crowbar is weighed as 4 damage, less than a Pick Swing. It counts no perk, and its ready rule plays Gear before it attacks, for 1 or 2 Stamina, every fight. That's Crowbar, and the Gear the bot can't weigh: Ear Trumpet, Padded Harness, Night Eyes and Smoked Goggles.

The Light's own cards, Lamp Oil, Flare, Light the Way and Limelight, are another case. The bot plays them for the Light only when it's at 4 or less, and 80% of fights end in the Bright, since the lamp burns down 1 a turn and fights last 3 to 5 turns, at the boss 11. So they sit in the hand most turns: Lamp Oil, always taken, was drawn 80,540 times and played 18,944. That judges the cards under this lamp more than the bot, and whether the Light should matter more often is the design's question. By Lamplight and Aimed Blow, whose damage needs the Light, the bot counts fully, so they judge the cards.

The cards stronger in the Dark, Blind Swing, Strike Unseen, Hide in the Dark and Unseen Hooks, are another case. Fights end in the Dark 8% of the time, so with the bot taking them whenever offered, and seldom a card to put the lamp out, they're a Pick Swing or a Brace most turns, or less. That judges a deck built at random as much as the cards, and a player who built for the Dark would judge them better. The draws, Rope Line and Abseil, and Feel the Way, pass the test, and their numbers judge the cards. But `docs/BALANCE.md`'s list of the bot's weaknesses, written before the evening, still names draws, and Rope Line and Abseil moved further from the line once the bot played them for their draws, so they wait for a second player too.

That leaves the cards the bot counts fully, damage, Guard and Bleed on one enemy, which judge the cards: Shore Up, Double Jack, Feather and Wedge and Boulder Wall, which are well off the line or both halves agree; and Chisel Strike, Clove Hitch, Aimed Blow, Handful of Hooks and Open the Seam, which sat near it, z between −2.2 and −3.0, with only one half of the seeds `worse` for four of them, and neither for Aimed Blow. Judged again with the other changes, all five were still `worse`, z −2.1 to −4.0, so Round 3 proposes a change to each of them but Handful of Hooks.

So the 36 cards `worse` when taken, and Limelight, are judged by:

| What judges them | The cards |
|---|---|
| The bot, by the contract's test: it holds them | Douse, Burn the Oil, Magnesium Flash, Night Work, Snuff the Wick, Embrace the Dark |
| The bot, which counts no boss's trigger, nor the Light a card costs | Lights Out, Close the Shutter, Rockfall, Blasting Charge |
| The bot, which weighs a card on one enemy | Splinter |
| The bot, which counts no status ahead and no perk | Crowbar, Ear Trumpet, Padded Harness, Night Eyes, Smoked Goggles |
| The cards, under a lamp that seldom burns low | Lamp Oil, Flare, Light the Way, Limelight, By Lamplight |
| A deck that isn't built for the Dark | Blind Swing, Strike Unseen, Hide in the Dark, Unseen Hooks |
| The cards, but they draw, so a second player first | Rope Line, Abseil, Feel the Way |
| The cards | Shore Up, Double Jack, Feather and Wedge, Boulder Wall, Chisel Strike, Clove Hitch, Aimed Blow, Handful of Hooks, Open the Seam |

### John's Two Points, from His Seventh Playtest

- **The Rock Mimic's 11 in the first fight.** The Mimic is one of the upper caves' seven fights, each as likely, so about one first fight in seven is the Mimic. It Settles, for 10 Guard, then Slams, for 11, and so on in turn. That's the biggest single blow in the upper caves' fights by far: the Pale Crawler's Bite deals 6, the Cave Cricket's Kick 5, each of two Wick Moths 4, and each of three Dust Beetles 3. The design says the Mimic "hits hard every other turn", and a starting hand's Brace stops 4 of the 11. The bot loses no `fight` in the upper caves, but the Mimic costs it health, as below, and proposal 2 makes the Slam 8.
- **Point Chisel+ costing nothing.** Point Chisel costs 0, and a mended card costs no more than its plain one, as `tests/engine/MendedTests.cpp` holds, so Point Chisel+ costs 0 too. By the targets, it's not off: always taken, it's `better`, 5,115 against 5,453, 499 seeds to 837, z 9.2, as in Round 2; it's in 1,929 of the base batch's decks, 620 of them won, 11.9% of the wins; and in the base batch the bot plays it in 93% of its draws. So no change to it is proposed. Where costing nothing matters is the free repeat above, with a card that draws 2 for nothing, and that's the question to answer, not Point Chisel's cost.

## The Proposals

In short, each against the 20,000 seeds of the job, never taken against always taken for a card:

| | The change | As it is | With the change |
|---|---|---|---|
| 1 | The bot's draw counts only what's worth drawing (the bot's) | 4 runs endless | none; every other run the same |
| 2 | The Rock Mimic's Slam, 11 to 8 | base 5,226 | 5,282, `better` |
| 3 | Shore Up, 11 Guard to 15 | `worse`, z −6.8 | `same` |
| 4 | Double Jack, 6 twice to 7 twice | `worse`, z −3.5 | `same` |
| 5 | Feather and Wedge, 5 Bleed to 6 | `worse`, z −4.4 | `same` |
| 6 | Boulder Wall, 15 Guard to 20 | `worse`, z −2.3 | `same` |
| 7 | Chisel Strike, 3 damage to 4 | `worse`, z −2.2 | `same` |
| 8 | Clove Hitch, 5 Guard to 6 | `worse`, z −2.8 | `better`, z 2.5 |
| 9 | Aimed Blow, 10 damage to 11 | `worse`, z −2.2 | `same` |
| 10 | Open the Seam, 12 Bleed to 15 | `worse`, z −2.7 | `same` |
| | 2 to 10 together | base 5,226, 26.1% | 5,475, 27.4%, every target met |

Each is the owner's to decide. Each answers a question, with its numbers before and after over the same seeds, the job's 20,000. Every batch was played with a copy of the job's runner, and the bot's fix with a runner built from a copy of the source. The commands, in the trial folder, were these, with `<card>` and `<trial>` as each proposal says:

```powershell
$env:SDL_VIDEO_DRIVER = "offscreen"; $env:SDL_AUDIO_DRIVER = "dummy"
.\runner.exe batch 20000 1 b\take-<trial> --take <card> `
    --data trials\<trial>\data
.\runner.exe compare C:\Temp\wickdown-longjob\batches\never-<card> `
    b\take-<trial>
```

For a card, the change can't change its never batch, since that never takes it: over the first 2,000 seeds, the never batch of Crowbar played with Crowbar changed has every line of the job's, hash for hash. So each card's trial is its take batch with the change, against the job's never batch. A card's trial changes the plain card alone; the batches of the changes together change the mended forms too, as each proposal says.

### 1. The bot's draw counts only what's worth drawing (the bot)

**The question:** what made four runs endless, and does fixing it change anything else?

**The change:** in `docs/BOT.md`, "There's a card to draw while the draw pile holds at least one card, or the discard pile holds one that doesn't draw", and its case in `tests/contracts/Chapter28BotTests.cpp`, as above.

**The numbers:** with the change, the base batch is the job's, every line, `same`, 0 to 0; `take-limelight` has no endless run, and Limelight is judged `worse`, 5,226 against 5,088, 351 to 213. Without it, `take-limelight` is `void`.

### 2. The Rock Mimic's Slam deals 8 (data)

**The question:** is the Mimic's 11 too much for a first fight?

**The change:** `rock_mimic`'s `slam` Damage `amount` from 11 to 8, in `enemies.json`. A move has no text, so nothing else changes.

**The numbers,** over the 20,000 seeds, the base batch against the base batch with the change:

| | As it is, Slam 11 | Slam 9 | Slam 8 |
|---|---|---|---|
| Won | 5,226 | 5,257 | 5,282 |
| `runner compare` with the base | | `better`, 48 to 79 | `better`, 64 to 120 |
| `fight upper` health lost | 46,808 | 38,013 | 33,671 |
| Lost on level 4 | 338 | 337 | 335 |

So at 8 the upper caves' fights cost the bot 28% less health, and it wins 56 runs more. Every target is still met at both, `target wins yes`, `target losses yes`, `target decks yes`. At 8 the Slam is still the upper caves' biggest blow, as the design means. A Mimic later in the upper caves gets easier too, since it's one encounter for levels 1 to 4. A Mimic of the first fight only would be a rule, not data.

### 3. Shore Up gains 15 Guard (data)

**The question:** is Shore Up worth taking? Its 11 Guard for 2 Stamina is only 3 more than two Braces give, where the Heavy Hammer's 14 damage, which is `same`, is 4 more than two Pick Swings.

**The change:** `shore_up`'s Guard `amount` from 11 to 15, and its text to "Gain 15 Guard". Its mended form, `shore_up_mended`, from 15 to 19, so it stays better.

**The numbers,** never against always taken: as it is, 5,280 against 5,036, `worse`, 757 to 513, z −6.8; at 14, 5,206, still `worse`, 702 to 628, z −2.0; at 15, 5,256, `same`, 684 to 660; at 16, 5,319, `same`, 667 to 706.

### 4. Double Jack deals 7 twice (data)

**The question:** is Double Jack worth taking? Its 12 damage for 2 Stamina is less than the Heavy Hammer's 14.

**The change:** `double_jack`'s Damage `amount` from 6 to 7, its `times` still 2, and its text to "Deal 7 damage twice". Its mended form deals 8 twice already.

**The numbers:** as it is, 5,246 against 5,150, `worse`, 424 to 328, z −3.5; at 7, 5,201, `same`, 401 to 356.

### 5. Feather and Wedge applies 6 Bleed (data)

**The question:** is Feather and Wedge worth taking? The bot's own picks never take it, since it's a skill with no damage or Guard. Always taken, it's played 24,384 times, and never held as a turn ends while it could be played, so it's judged on the card.

**The change:** `feather_and_wedge`'s Bleed `amount` from 5 to 6, and its text to "Apply 6 Bleed. Kept". Its mended form applies 7 already.

**The numbers:** as it is, 5,226 against 5,092, `worse`, 522 to 388, z −4.4; at 6, 5,197, `same`, 496 to 467; at 7, 5,304, `better`, 468 to 546.

### 6. Boulder Wall gains 20 Guard (data)

**The question:** is Boulder Wall worth taking, and is it still, once Shore Up gives 15 every time, where Boulder Wall gives 15 once a fight?

**The change:** `boulder_wall`'s Guard `amount` from 15 to 20, and its text to "Gain 20 Guard. Used up". Its mended form, from 20 to 25.

**The numbers:** as it is, 5,245 against 5,177, `worse`, 468 to 400, z −2.3; at 20, 5,217, `same`, 459 to 431.

### 7. Chisel Strike deals 4, with 3 Bleed (data)

**The question:** is Chisel Strike worth taking? It's one of the design's own cards, and the bot counts its damage and its Bleed.

**The change:** `chisel_strike`'s Damage `amount` from 3 to 4, its Bleed still 3, and its text to "Deal 4 damage and apply 3 Bleed". Its mended form, 4 and 5 Bleed, stays better.

**The numbers:** as it is, 5,205 against 5,125, `worse`, 731 to 651, z −2.2; as it is, but with proposals 2 to 6 and Crowbar and Splinter changed, 5,638 against 5,511, `worse`, 789 to 662, z −3.3. At 4, with proposals 2 to 6, 5,354 against 5,424, `same`, 696 to 766; with proposals 2 to 9, 5,429 against 5,498, `same`, 701 to 770.

### 8. Clove Hitch gains 6 Guard (data)

**The question:** is Clove Hitch worth taking? It's a Brace that's kept, for 1 more Guard.

**The change:** `clove_hitch`'s Guard `amount` from 5 to 6, and its text to "Gain 6 Guard. Kept". Its mended form, 7, stays better.

**The numbers:** as it is, 5,261 against 5,161, `worse`, 673 to 573, z −2.8; with the other changes, as for Chisel Strike, 5,675 against 5,573, `worse`, 717 to 615, z −2.8. At 6, with proposals 2 to 6, 5,424 against 5,512, `better`, 620 to 708, z 2.4; with proposals 2 to 9, 5,473 against 5,566, `better`, 621 to 714, z 2.5, one half of the seeds `same`. At 5 it's `worse` and at 6 `better`, each near the line, so 6 is the step.

### 9. Aimed Blow deals 11 (data)

**The question:** is Aimed Blow worth taking? Its 10 damage for 1 Stamina comes only with at least 4 Light, which the bot counts.

**The change:** `aimed_blow`'s Damage `amount` from 10 to 11, still with at least 4 Light, and its text to "With at least 4 Light, deal 11 damage". Its mended form, 14, stays better.

**The numbers:** as it is, 5,183 against 5,110, `worse`, 598 to 525, z −2.2; with the other changes, 5,605 against 5,534, `worse`, 632 to 561, z −2.1. At 11, with proposals 2 to 6, 5,324 against 5,356, `same`, 579 to 611; with proposals 2 to 9, 5,379 against 5,406, `same`, 579 to 606.

### 10. Open the Seam applies 15 Bleed (data)

**The question:** is Open the Seam worth taking? Its 12 Bleed, for 2 Stamina, once a fight, comes over the enemy's turns, 12, 6, 3 and 1 as it halves, past Guard, where the Heavy Hammer's 14 lands at once, every time it's drawn.

**The change:** `open_the_seam`'s Bleed `amount` from 12 to 15, and its text to "Apply 15 Bleed. Used up". Its mended form from 16 to 19, keeping its 4 more. It's rare, so the bot's camps mend it first.

**The numbers:** as it is, 5,226 against 5,162, `worse`, 310 to 246, z −2.7; with the other changes, 5,651 against 5,567, `worse`, 342 to 258, z −3.4. At 15, with proposals 2 to 9 and its mended form as it is, 5,475 against 5,479, `same`, 299 to 303; and with its mended form 19 too, in every change together, 5,475 against 5,503, `same`, 291 to 319.

### The changes together

Proposals 2 to 6 together, with the mended forms as each says, on one copy of the data, over the same seeds, and then 2 to 10:

- **Proposals 2 to 6 together:** the base batch won 5,385 of the 20,000, 26.9%, each half 2,682 and 2,703, against 5,226: `better`, 107 seeds to 266. Every target is still met: `target wins yes`; `target losses yes`, with 12,919 of the 14,615 runs lost on levels 9 to 13, 88.4%; and `target decks yes`, the Heavy Hammer the most, in 42.3% of the won decks.
- **Each card, judged again with the others changed,** never against always taken: Shore Up 5,394 against 5,384, `same`, 693 to 683; Double Jack 5,376 against 5,322, `same`, 412 to 358, z −1.9, near the line, with the second half of the seeds `worse`, while at 8 twice, its mended form 10, it's `better`, 5,461, 351 to 436, z 3.0, so 7 is the step; Feather and Wedge 5,385 against 5,379, `same`, 498 to 492; and Boulder Wall 5,393 against 5,369, `same`, 460 to 436.
- **Proposals 2 to 10 together** won 5,475, 27.4%, each half 2,729 and 2,746, against 5,226: `better`, 178 seeds to 427. Every target is still met: `target wins yes`; `target losses yes`, with 12,867 of the 14,525 runs lost on levels 9 to 13, 88.6%, 10,771 at the boss; and `target decks yes`, the Heavy Hammer the most, in 42.2% of the won decks. The cards of proposals 7 to 10, judged again in it, are as their proposals say: Chisel Strike, Aimed Blow and Open the Seam `same`, and Clove Hitch `better`, near the line.
- **No run stopped,** in any of the 75 batches of this round's trials, but the job's own four.
- **John's seed,** 683113654: won, on level 13, as before, with the data as it is, with proposals 2 to 6, and with 2 to 10, so the table in `docs/BALANCE.md` still holds.

### Tried, and waiting for a second player

These change cards whose worth is partly what the bot can't weigh, so by `docs/BALANCE.md`'s "A second player" they wait for a run played by a fresh instance through `runner show`, or by the owner, on the same seeds. Their numbers are here for that run to sit beside:

- **Crowbar dealing 6,** not 4, its mended form 8: as it is, 5,292 against 5,026, `worse`, 681 to 415, z −8.0; at 5, 5,214, `worse` at the line, 617 to 539; at 6, 5,474, `better`, 531 to 713. The bot weighs it as 4 damage, never its Exposed ahead.
- **Splinter dealing 4 and applying 3 Bleed to every enemy,** not 2 and 2, its mended form 5 and 4: as it is, 5,249 against 4,999, `worse`, 491 to 241, z −9.2; at 3 and 3, 5,169, still `worse`, 412 to 332; at 4 and 3, 5,217, `same`, 396 to 364. The bot weighs it on one enemy.

With both added to the five above, the base batch won 5,651, against 5,226, `better`, 194 seeds to 619, and every target is still met, with 12,816 of the 14,349 runs lost on levels 9 to 13, 89.3%, and the Heavy Hammer in 41.9% of the won decks. Judged with proposals 2 to 5 and each other changed, Crowbar at 6 is still `better`, 5,539 against 5,728, 552 to 741, and Splinter at 4 and 3 `same`, 5,601 against 5,631, 383 to 413.

### Tried, and not proposed

- **Unseen Hooks applying 5 Bleed,** not 3, still 7 in the Dark: still `worse`, 5,226 against 4,938, 525 to 237, z −10.4, against −12.7. Its Bleed outside the Dark isn't what's wrong. It's a card for the Dark, so it waits with the others for the Dark.
- **Handful of Hooks applying 2 Bleed 4 times,** not 3, its mended form 3 Bleed 3 times as it is: with proposals 2 to 9, 5,475 against 5,779, `better`, 584 to 888, z 7.9. Applying 3 Bleed 3 times, its mended form's, with proposals 2 to 6: 5,385 against 5,872, `better`, 546 to 1,033, z 12.3. As it is, with the other changes, `worse`, z −4.0. One more hook or one more Bleed is far too much, so a smaller step, if the card has one, is for Round 4.

## Left for Round 4, a Second Player or the Owner

- **The bot's three blind spots,** above, are the owner's to decide, in `docs/BOT.md`, since data tuned to them would be tuned for no player. Of the three, the bosses' triggers and rules are the plainest in the numbers: Spare Wick loses only at the Lamplighter, and Lights Out mostly at the Unlit.
- **The lamp's pace,** for the design: the Light's own cards sit in the hand because fights seldom outlast the lamp.
- **For a second player:** Crowbar and Splinter, as tried; the draws, Rope Line, Abseil and Feel the Way; the cards for the Dark; the Gear the bot can't weigh; the six cards the bot holds; and Spare Wick.
- **Handful of Hooks,** still `worse` with the changes, z −4.0, for which no step tried lands at `same`, as "Tried, and not proposed" says.
- **The Moth Queen,** in the upper caves' hard fight, which the evening's bot loses more often than Round 2's, 338 runs lost on level 4 against 151, for a look at what the bot does there.
- **The free repeat,** a 0-cost card that draws 2 with a 0-cost attack, which is the owner's question, and the design's.

## What Was Decided, and What It Measured

The owner chose proposals 1 to 10, as `evidence/ch28/pilot/round3-decisions.md` in the book's evidence says, and nothing else: Point Chisel+ still costs nothing, the free repeat stays for John to judge in play, and Crowbar, Splinter and Spare Wick wait, with the other cards the bot judges rather than the game. They're made:

- **The bot's draw,** in `docs/BOT.md`'s "How It Counts", with the owner's OK: there's a card to draw while the draw pile holds one, or the discard pile holds one that doesn't draw. It's `cardToDraw()` in `src/bot/Count.cpp`, which `readyMore()` asks with the catalog. The contract's draw case in `tests/contracts/Chapter28BotTests.cpp` has a View with only cards that draw left to shuffle in, and the hash list is written again. The shortest record above, from seed 18190, is our own test in `tests/engine/BotRulesTests.cpp`: with the real data, the bot ends that turn rather than play `play 8`, which it did before the fix.
- **The Rock Mimic's Slam** deals 8, in `data/enemies.json`.
- **The eight cards,** in `data/cards.json`, each with its text: Shore Up 15 Guard, Double Jack 7 twice, Feather and Wedge 6 Bleed, Boulder Wall 20 Guard, Chisel Strike 4 damage, Clove Hitch 6 Guard, Aimed Blow 11 and Open the Seam 15 Bleed; and the mended forms the proposals give, Shore Up+ 19, Boulder Wall+ 25 and Open the Seam+ 19, so each is still better than its plain card, as `tests/engine/MendedTests.cpp` holds. Chisel Strike is one of the design's cards, so `docs/DESIGN.md` gives its 4 too, as Round 1 did the Heavy Hammer's 14, and so does `tests/engine/DesignCardTests.cpp`; and `tests/screen/table/EnemyPanelTests.cpp` reads the Mimic's next move as "Attack 8". The data is the trial's of proposals 2 to 10 together, field for field, with its fingerprint, `d8bfc859b594fc32`.

`RULES_VERSION` stays 4, as `docs/BALANCE.md`'s "After a Change" says: a change to the data changes its fingerprint, the version's other part, instead. The bot isn't the rules, so its change replays every record as before. The golden files are made again, in a set of their own. The golden batch changed in nine of its ten lines. `run-22.txt` has the new fingerprint, and every one of its choices plays as before, to a new hash, since its fight is against the Rock Mimic, so it ends with 50 health rather than 47. The browser's run is a new one, from seed 2219190621. The fight records, and the book's, are unchanged.

Measured again with the game's own data, with a copy of the Release runner and the data in the system's temporary folder, `%TEMP%\wickdown-round3-changes`:

- **The base batch,** over the job's 20,000 seeds: 5,475 won, 27.4%, each half 2,729 and 2,746, as the trial of proposals 2 to 10 together said. Its `runs.txt` and `numbers.txt` are byte for byte the trial's, whose runner had no fix to the bot, so the fix changes none of the base batch's runs, as proposal 1 found. Against the job's base batch, `runner compare` says `better`, 178 seeds to 427.
- **The targets,** all met: `target wins yes`; `target losses yes`, with 12,867 of the 14,525 runs lost on levels 9 to 13, 88.6%, 10,771 at the boss; and `target decks yes`, the Heavy Hammer the most, in 2,312 of the 5,475 won decks, 42.2%. No run stopped.
- **The upper caves:** a `fight` there cost 33,444 health over 54,037 fights, against 46,808, and 322 runs were lost on level 4, against 338.
- **The four endless runs,** each played again as `runner batch 1 <seed> <folder> --take limelight`: 1495 lost on level 13, 9238 won on level 13, 17282 lost on level 13 and 18190 lost on level 13, as in the bot's trial, and none was stopped.
- **John's seed,** 683113654: won, on level 13, as before, with the hash the trial's had.

This round ends Part 5's balance. The base batch's three targets are met. The fourth, no card better left untaken, isn't measured again here: the eight cards changed were `same` or `better` in their trials, and the other cards `worse` in the job wait on the bot's limits, the lamp's pace and a second player, as "Left for Round 4, a Second Player or the Owner" says.
