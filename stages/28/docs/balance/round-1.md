# Balance Round 1

27 November 2026. The first round of measuring, as `docs/BALANCE.md` says, by Chapter 27's builder, and its proposals, for the owner to decide. Nothing in the game's data or rules changed: every batch was played in a trial folder in the system's temporary folder, `%TEMP%\wickdown-trial`, with a copy of the data and a copy of the Release runner, and every change was tried on a copy, of the data, or for the bot and the rules, of the code, built into a runner of its own.

## How It Was Measured

- **The batches:** `round1`, a copy of the Release runner of this build and of `data/`: the base batch, `runner batch 10000 1`; the judging batch, `runner batch 2000 1`; for each of the 70 cards that can be offered, `--take <card>` and `--never <card>` over the judging seeds; for each of the 25 finds, the judging seeds with a copy of the data whose `tuning.json` gives it as `startingFinds`; `--stall` with and without the Seep Flask; and John's seed, `runner batch 1 683113654`. Each was counted with `runner numbers ... --data <its data>`, and judged with `runner compare`.
- **The trials:** `trials`, a runner built from a copy of `src/rules`, `src/content`, `src/bot` and `src/runner`, with three switches, each set by an environment variable and off by default: the bot handed its Choices in the book's order (`WT_ORDER`), a rule for long fights (`WT_COLD`), and a Dark that deepens (`WT_DEEPEN`). With every switch off, its judging batch's `runs.txt` is byte for byte the game's runner's. `hammer13` and `hammer14` are copies of the data with the Heavy Hammer retuned.
- **How fast:** alone, the Release runner played the judging batch, 2,000 runs, in 9.3 seconds, 12,940 a minute, into the temporary folder, and `runner numbers` counted it in 22.5 seconds, 5,339 a minute, so counting takes about two and a half times as long as playing. Round 1's other 169 batches, 344,001 runs, each counted too, played 18 at once in 12 minutes 24 seconds, about 27,700 runs a minute, played and counted, while another job of 16 threads shared the computer; the base batch alone took 77 seconds to play and 267 to count in that crowd. So a judgment of every card and find takes about a quarter of an hour, not the hour and a half the contract feared.

## The Base Batch Against the Targets

`runner batch 10000 1`, with the data as it is, exactly as the contract writer's throwaway runner measured it:

| Target | The numbers | Met |
|---|---|---|
| The bot wins 1 run in 5 to 1 in 3 | won 886 of 10,000, 8.9% | `target wins no` |
| Losses mostly in the last third | lost on 9 to 13: 467 + 483 + 579 + 0 + 6,538 = 8,067 of 9,114, 88.5% | `target losses yes` |
| No card in nearly every winning deck | none in 9 of 10 won decks | `target decks yes` |
| No card better left untaken | 25 cards judged `worse` taken, 7 of them judging the bot | no |

- **Where runs end:** none on levels 1 to 3, 6 or 12; 101 on 4, 362 on 5, 267 on 7, 317 on 8, and 6,538 at the boss. 7,424 runs reached the boss, and 886 beat it, 11.9%.
- **The fights:** a `fight` lasts 3 turns on average in the upper caves, `fight upper fights 27030 won 27030 turns 81635`, 3.4 in the flooded middle and 5 in the deep, and ends in the Bright 82% to 93% of the time, as the design means; hard fights last 8 to 12 turns, and the boss 9.8, `boss deep fights 7424 won 886 turns 73034 health 264541`, 36 health a fight.
- **The silver:** `silver start 500000 earned 938040 spent 421710 end 1016330`: runs end with more silver than they started with, 102 on average, and spend 45% of what they earn, `silver spent card 213650 find 160560 leave 0 discovery 47500`, never once to leave a card behind.
- **The places:** of the places the maps hold, the hero visits 37% of the fights, 24% of the hard fights, 32% of the discoveries, 29% of the traders, 27% of the camps and 34% of the caches.
- **The cards the bot takes:** of the 70 that can be offered, the bot's own picks never take 31, one more than the contract writer counted: all 13 Gear cards, the lamp work and the darkening cards, `spit_and_grip`, `eyes_adjust` and four of the Bleed skills.
- **John's seed:** `683113654 won 13`, as the contract writer found: the bot won the run he lost on level 13.

## Every Card, by Its Take and Its Never

Over the judging seeds, `runner compare never-<card> take-<card>`, so `better` means taking it won more. The first numbers are the wins never taking it and always taking it, and a and b the seeds only one of them won; then, from the take batch's `numbers.txt`, how often the card was played and passed.

**Better taken, 14:** spit_and_grip (192, 235; 15, 58), blasting_charge (178, 193; 10, 25), sure_footing (178, 237; 18, 77), hold_fast (168, 240; 5, 77), polish_the_glass (175, 214; 22, 61), point_chisel (170, 226; 13, 69), barbed_hook (184, 203; 11, 30), carbide_lamp (192, 222; 17, 47), hobnail_boots (192, 243; 7, 58), whetstone (192, 212; 9, 29), polished_mirror (192, 226; 13, 47), rock_sack (192, 224; 17, 49), trotline (192, 208; 22, 38) and leather_apron (192, 271; 5, 84), seven of them Gear. But sure_footing's and hold_fast's take batches each had 2 runs stopped as endless, seeds 482 and 1417, and 545 and 1535, so as the contract says, they judge nothing until the rule for long fights below; with it, both are still `better`.

**Worse taken, 25.** Seven judge the bot, not the card, as "The Bot Before the Game" says, since the bot passed them at least as often as it played them, never playing any of them at all: douse (0 played, 2,986 passed), burn_the_oil (0, 5,004), magnesium_flash (0, 526), feel_the_way (0, 4,835), night_work (0, 5,108), snuff_the_wick (0, 925) and embrace_the_dark (0, 2,077), every one a card that darkens, or works only in the Dark. The other 18 judge the card: heavy_hammer (213, 180; 52, 19), rockfall (199, 186; 23, 10), rope_line (186, 160; 37, 11), lamp_oil (192, 152; 56, 16), flare (192, 173; 24, 5), abseil (193, 178; 31, 16), by_lamplight (195, 174; 30, 9), lantern_swing (200, 179; 41, 20), light_the_way (192, 162; 36, 6), limelight (192, 179; 18, 5), strike_unseen (193, 180; 21, 8), lights_out (199, 181; 28, 10), splinter (196, 176; 27, 7), hook_and_line (191, 175; 33, 17), unseen_hooks (192, 172; 30, 10), gaff_hook (194, 179; 33, 18), ear_trumpet (192, 159; 46, 13) and padded_harness (192, 172; 38, 18).

**The same, 31:** the rest. Eleven verdicts were near the line, (b − a)² between 1 and 2 times 4(a + b): rockfall, blasting_charge, abseil, lantern_swing, limelight, strike_unseen, embrace_the_dark, hook_and_line, gaff_hook, trotline and padded_harness, and among the finds rusty_hooks and tally_stick. As the contract says, they're judged again on the first 10,000 seeds, which this round left for the next, for time.

## Every Find, by Runs That Start With It

`runner compare judge find-<find>`, the wins without it and with it, and a and b. None of the 25 batches had a stopped run.

- **Better, 19:** tin_reflector (192, 619; 38, 465), obsidian_charm (192, 573; 53, 434), knotted_cord (192, 503; 54, 365), seep_flask (192, 464; 68, 340), smelling_salts (192, 416), chalk_bag (192, 341), climbing_gloves (192, 334), field_notebook (192, 291), echo_whistle (192, 288), water_flask (192, 278), lucky_carabiner (192, 275), shuttered_lantern (192, 264), old_helmet (192, 261), blasting_caps (192, 260), leather_sling (192, 252), oilskin_coat (192, 244), string_of_bells (192, 236), rusty_hooks (192, 230) and tally_stick (192, 229).
- **Worse, 1:** oil_can (192, 139; 131, 78). A find that loses runs is one no player should take; it's judged by its verdict alone, as the contract says of a find whose worth the bot may not count, and it's the first find to look at.
- **The same, 5:** spare_wick, canary_cage, glowstone, brass_compass and glowworm_jar, each a perk or a moment the bot doesn't weigh: the Dim's intentions, the map, the Light. They wait for a second player.

## Stalling

With the Seep Flask from the start, over the judging seeds: without `--stall` 464 won, with it 19, `worse`, 1 seed to 446; and the `fight` kind's fights cost far more health with it, 8,485, 19,068 and 22,085 by zone against 2,041, 3,193 and 4,038, in fewer fights. Without the flask, `--stall` won none of 2,000. Over the first 10,000, exactly as the contract writer measured, the flask won 2,277, with 2 runs endless, seeds 3644 and 6980, and with `--stall` 116, with 8 endless. So stalling as `--stall` does it doesn't pay: the lamp burns to the Dark while the hero waits, as the design means.

But endless fights aren't the flask's alone. Always taking Sure Footing or Hold Fast stopped 2 runs each in the judging seeds, at turn 101, and the bot handed its Choices in the book's order stopped 1 and 2 in the first 10,000, all with the data as it is: a hero with Guard enough to stop every hit, against an enemy whose Guard stops the hero's, never ends the fight, whatever heals him.

## The Proposals

Each answers a question, with its numbers before and after over the same seeds, tried on a copy. Bot changes first, then rules, then data, as "The Bot Before the Game" asks.

### 1. The bot takes Gear (a change to `docs/BOT.md`)

**The question:** does the bot's low win rate judge the game or the bot? The bot never takes Gear: the suit rule takes only an attack or a card that gives Guard, so all 13 Gear cards are never in its decks, and the base batch says nothing of them.

**The change:** the suit rule, in the Reward phase and at a trader, takes a Gear card the deck doesn't hold before an attack or a Guard card, the most expensive first. Tried as the leanings `--take` for every one of the 13, which take every Gear card offered, copies too, so the rule as proposed would take fewer.

**The numbers:** over the judging seeds, 192 won, and taking every Gear card 383, `better`, 95 seeds to 286, 19.2% of the runs; boss fights won rose from 192 of 1,484 to 383 of 1,412. Taken alone, 7 of the 13 are `better`, 4 the same, and 2 `worse`: ear_trumpet and padded_harness, which the trial took too.

**Weighed:** this alone brings the bot to the edge of the 1 in 5 target, without one number of the game changing, so the targets aren't to be met with the data until the bot plays the cards it's offered.

### The bot's fallback, given the book's order: weighed, and not proposed

**The question:** as the second check found, where no rule fits the bot takes the first Choice, which in a fight ends the turn and between fights takes nothing; does another order, the book's, win more?

**Tried three ways** on the trials' runner, `WT_ORDER`: in a fight, ending the turn last, so the fallback plays the first legal card; between fights, the Choices by their kind, so the fallback takes the first card offered, buys the first card, and rests before mending; and both.

**The numbers:** over the judging seeds, in a fight only, 189 won against 192, `same`, 20 to 17; between fights only, 204, `same`, 95 to 107; both, 213, `same`, 94 to 115. Over the first 10,000, between fights only, 1,041 won against 886, `better`, 450 to 605, and both 1,049, `better`, 453 to 616, so all of it is the run's order. But those two batches had 1 and 2 runs stopped as endless, seeds 9956, and 617 and 2865, so they judge nothing as they are. With the cold from turn 30, below, none is endless: between fights only, over the judging seeds, 204, `same`, 95 to 107. And with the Gear of proposal 1 and the cold as well, 384 won, against 383 for the Gear alone, `same`, 95 to 96.

**Weighed:** the fallback in a fight is no weakness worth fixing: playing whatever's left wins nothing. Between fights, taking what's offered rather than nothing wins a little more, but only because the suit rule never takes Gear: once the bot takes Gear, the order adds nothing. So no change to the fallback is proposed; proposal 1 is the weakness the second check saw.

### 2. The cold: a rule for long fights (a new rule, the owner's)

**The question:** how does a fight that neither side can win end? With the Seep Flask, or Guard enough, some never do, which blocks any verdict on those finds and cards, as the contract says, and would hang a player's run too.

**The rule:** from turn 30 of a fight, as the cave's cold sets in, at the start of each of the hero's turns, after the Light burns down, the hero loses 1 health on turn 30, 2 on turn 31, and 1 more each turn after, which Guard doesn't stop. So a fight past turn 30 costs 66 health by turn 40, and every fight ends, with no find or card changed. It belongs beside the lamp: it's what "It stops long, careful fights from being free" asks once the lamp is out.

**Tried on the trials' runner,** `WT_COLD=30`, and at turn 20, `WT_COLD=20`, and against a Dark whose extra damage grows by 1 each turn past turn 7, `WT_DEEPEN=7`:

| Batch, over the judging seeds | As it is | Cold from 30 | Cold from 20 | Dark deepens from 7 |
|---|---|---|---|---|
| The data as it is | 192 won | 191, `same`, 1 to 0 | 186, `worse`, 6 to 0 | 175, `worse`, 17 to 0 |
| Starting with the Seep Flask | 464 | 464, `same`, 0 to 0 | 448, `worse`, 16 to 0 | 409, `worse`, 55 to 0 |
| `--take sure_footing` | 237, 2 endless | 235, none endless | 225, none endless | |
| `--take hold_fast` | 240, 2 endless | 239, none endless | 224, none endless | |

Over the first 10,000 with the Seep Flask, as it is, 2,277 won and 2 were endless; with the cold from turn 20, 2,198, `worse`, 79 to 0, none endless; from turn 30, 2,273, `worse` at the very edge, 4 to 0, none endless. With `--stall` as well, 116 won and 8 were endless, and with the cold from turn 30, 29, none endless, so stalling still doesn't pay. With the cold, Sure Footing and Hold Fast can be judged, and both are `better` taken: 178 to 235, 18 to 75, and 168 to 239, 5 to 76.

**Weighed:** the cold from turn 30 ends every fight that was endless and changes almost nothing else, a run or two in 2,000, since the bot's fights that end are over long before; from turn 20 it starts to cost hard fights and the boss. A Dark that deepens costs more, and doesn't end a fight whose enemy doesn't attack. So the proposal is the cold from turn 30, the same 30 turns as `--stall`'s, a constant of the rules', and with it, stalling stays what the design means it to be. As a change to the rules, `RULES_VERSION` goes up, and the golden records are made again, as the runner's README says.

### 3. The Heavy Hammer deals 14 (data)

**The question:** is the Heavy Hammer worth taking? It's the bot's favourite attack, the most damage, so its own picks take it 4,519 times in the base batch, yet never taking it wins more.

**The change:** in `cards.json`, `heavy_hammer`'s Damage `amount` from 11 to 14, and its text from "Deal 11 damage" to "Deal 14 damage". Its cost stays 2.

**The numbers,** over the judging seeds, never against take, each on its own copy of the data: at 11, 213 against 180, `worse`, 52 to 19; at 13, 213 against 193, `worse`, 47 to 27; at 14, 213 against 208, `same`, 46 to 41. Played 5,338 times in the take batch at 14 and passed none, so the verdict judges the card.

**Weighed:** at 14 it's no longer better left untaken. Raising it changes the bot's own picks too, which take it most, so the base batch is measured again with it.

## Left for a Second Player, or Round 2

- **The darkening cards,** douse, burn_the_oil, magnesium_flash, feel_the_way, night_work, snuff_the_wick and embrace_the_dark: the bot never plays a card for darkening, so their `worse` judges the bot. No change is proposed to them until a fresh instance, playing through `runner show`, or John, plays runs with them on the same seeds.
- **The other 17 cards judged `worse`,** beside the Heavy Hammer, the Light's cards among them (lamp_oil, flare, light_the_way, limelight, by_lamplight, lantern_swing), wait for the bot's change: once the bot takes Gear, its decks change, and each card is judged again. Those near the line are judged on the first 10,000.
- **Oil Can,** the one find that loses runs, and the five finds judged the same, which are all perks the bot doesn't count.
- **The placeholders:** runs end with more silver than they start with, 102 on average, and never pay to leave a card, so the prices and `leavePrice` may be too high, or the bot too careful a buyer; that waits for the bot that buys.
- **The boss:** 6,538 of the 9,114 losses are at The Unlit, and 11.9% of the runs that reach the boss win. Only once the bot plays its cards is the boss's share of the losses the game's.
