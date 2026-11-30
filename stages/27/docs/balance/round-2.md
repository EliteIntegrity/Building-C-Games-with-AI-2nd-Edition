# Balance Round 2

27 November 2026. The second round of measuring, as `docs/BALANCE.md` says, after Round 1's three changes, which the owner chose: the bot takes Gear, the cold ends long fights from turn 30, and the Heavy Hammer deals 14. Then the proposals for what's still off, for the owner to decide. Nothing in this round changed the game: every batch was played in a trial folder in the system's temporary folder, with a copy of the data and of the Release runner, and every change was tried on a copy of the data.

## How It Was Measured

- **The batches,** as in Round 1, with this build's Release runner and data: the base batch, `runner batch 10000 1`; the judging batch, `runner batch 2000 1`; every one of the 70 cards that can be offered, `--take` against `--never` over the judging seeds; every one of the 25 finds, by runs that start with it; `--stall`, with the Seep Flask and without it; and John's seed. Each counted with `runner numbers` and judged with `runner compare`.
- **The near verdicts of Round 1,** the 11 cards and 2 finds whose verdicts were near the line, judged again on the first 10,000 seeds, as the contract says.
- **How fast:** all 194 batches of this round, 586,001 runs, played 18 at once in 7 minutes, about 83,000 runs a minute, the 2,000-seed ones counted too, with the computer to themselves; among them, the judging batch played in 9.4 seconds and was counted in 23.7, and the base batch played in 50 seconds and was counted in 129. The 10,000-seed judgments need only `runs.txt`, so they weren't counted.
- **What a verdict means:** a card always taken is set against the bot's own pick in its place, since the bot takes one card a reward. So `worse` says the card loses runs against what the bot would have taken instead, which is how the contract judges "better left untaken".

## The Base Batch Against the Targets

| Target | Round 1 | Round 2 | Met |
|---|---|---|---|
| The bot wins 1 run in 5 to 1 in 3 | 886 of 10,000, 8.9% | 2,019, 20.2% | `target wins yes` |
| Losses mostly in the last third | 8,067 of 9,114, 88.5% | 7,079 of 7,981, 88.7% | `target losses yes` |
| No card in nearly every winning deck | none | none | `target decks yes` |
| No card better left untaken | 25 `worse`, 7 judging the bot | 25 `worse`, 7 judging the bot | no |

- **Where runs end:** none on levels 1 to 3, 6 or 12; 97 on 4, 316 on 5, 261 on 7, 228 on 8, 539 on 9, 555 on 10, 768 on 11, and 5,217 at the boss. 7,236 runs reached the boss and 2,019 beat it, 27.9%, against 11.9% in Round 1.
- **No run was stopped,** in any batch of this round: the cold ends every fight. In Round 1, 2 to 8 runs a batch were endless wherever Guard or the Seep Flask held.
- **The fights:** a `fight` lasts 3.2 turns on average in the upper caves, 3.9 in the flooded middle and 5.3 in the deep; the boss 9.1, at 32 health a fight, `boss deep fights 7236 won 2019 turns 66143 health 231062`.
- **The silver:** `silver start 500000 earned 938845 spent 449580 end 989265`. The bot now spends more on cards, 332,160 against 213,650, Gear mostly, and less on finds, 69,960 against 160,560; it still never pays to leave a card behind.
- **The cards the bot takes:** its own picks never take 18 of the 70, against 31: the lamp work, the darkening cards, spit_and_grip, eyes_adjust and four Bleed skills. Every Gear card is now in some decks: leather_apron in 1,892 runs, of which 720 were won.
- **John's seed,** 683113654: the bot won it, on level 13, as in Round 1, so the table in `docs/BALANCE.md` still holds.

## Round 1's Near Verdicts, on the First 10,000 Seeds

`runner compare never10k-<card> take10k-<card>`, the wins never taking it and always taking it, then a and b, the seeds only one of them won; for a find, the base batch against runs that start with it.

| Card or find | Round 1, 2,000 seeds | Round 2, 10,000 seeds |
|---|---|---|
| rockfall | `worse` | `worse`: 2,078, 1,931; 218 to 71 |
| blasting_charge | `better` | `same`: 1,994, 2,016; 109 to 131 |
| abseil | `worse` | `worse`: 2,018, 1,871; 313 to 166 |
| lantern_swing | `worse` | `worse`: 2,037, 1,942; 247 to 152 |
| limelight | `worse` | `worse`: 2,019, 1,948; 127 to 56 |
| strike_unseen | `worse` | `same`: 2,014, 2,008; 95 to 89 |
| embrace_the_dark | `worse`, judging the bot | `worse`: 2,019, 1,908; 151 to 40, judging the bot |
| hook_and_line | `worse` | `same`: 2,015, 2,039; 240 to 264 |
| gaff_hook | `worse` | `worse`: 2,053, 1,917; 280 to 144 |
| trotline | `better` | `better`: 1,942, 2,029; 149 to 236 |
| padded_harness | `worse` | `worse`: 2,129, 1,994; 295 to 160 |
| rusty_hooks | `better` | `better`: 2,019, 2,439; 605 to 1,025 |
| tally_stick | `better` | `better`: 2,019, 2,342; 647 to 970 |

## Every Card, by Its Take and Its Never

Over the judging seeds, as in Round 1: the wins never taking it and always taking it, and a and b.

- **Better taken, 11:** chalk_the_wall (401, 438; 43, 80), spit_and_grip (406, 447), sure_footing (396, 498), hold_fast (392, 479), polish_the_glass (400, 434), point_chisel (399, 426), carbide_lamp (380, 403), hobnail_boots (361, 414), polished_mirror (355, 408), rock_sack (373, 404) and leather_apron (334, 419). Sure Footing and Hold Fast can now be judged, with no run endless.
- **Worse taken, 25.** Seven judge the bot, played never and passed in thousands of turns, as in Round 1: douse, burn_the_oil, magnesium_flash, feel_the_way, night_work, snuff_the_wick and embrace_the_dark. The other 18 judge the card: rockfall, rope_line, lamp_oil, flare, night_eyes, single_jack (412, 382; 66, 36), double_jack (412, 388; 40, 16), follow_through, abseil, by_lamplight, light_the_way, lights_out, splinter, handful_of_hooks, feather_and_wedge, unseen_hooks, ear_trumpet and padded_harness.
- **The same, 34:** the rest, the Heavy Hammer among them, at 14: never 411, always 403, 71 to 63, so it's no longer better left untaken.
- **Near the line this round,** for Round 3 on the first 10,000 seeds, those not judged there already: follow_through, double_knot, aimed_blow, by_lamplight, light_the_way, point_chisel, handful_of_hooks, feather_and_wedge and carbide_lamp, and among the finds spare_wick, canary_cage, oil_can and string_of_bells.

## Every Find, by Runs That Start With It

The judging batch, 406 won, against each find's: 18 `better`, the Seep Flask the most, 826, with no run endless now, then tin_reflector 713, chalk_bag 710 and knotted_cord 708; 5 `same`, canary_cage, glowstone, brass_compass, glowworm_jar and string_of_bells; and 2 `worse`, oil_can (358; 190 to 142) and spare_wick (373; 152 to 119), both finds of the Light.

## Stalling

With the Seep Flask from the start, over the judging seeds: without `--stall` 826 won, with it 51, `worse`, 3 seeds to 778. Without the flask, `--stall` won 2 of 2,000. With the cold, no stalling run is endless, and stalling still doesn't pay: the lamp burns to the Dark, and then the cold sets in.

## The Proposals

Each answers a question, with its numbers before and after over the same seeds, tried on a copy of the data; each is a change to one card in `cards.json`, its text and its effect together. No bot change and no rule is proposed: the targets are met, and what's still off is cards.

### 1. Lantern Swing deals 5 (data)

**The question:** is Lantern Swing worth taking? It's Pick Swing's cost and 1 damage less, for 1 Light the bot seldom needs.

**The change:** `lantern_swing`'s Damage `amount` from 4 to 5, and its text from "Deal 4 damage and gain 1 Light" to "Deal 5 damage and gain 1 Light".

**The numbers,** over the first 10,000 seeds, never against take: as it is, 2,037 against 1,942, `worse`, 247 to 152; at 5, 2,037 against 1,998, `same`, 223 to 184.

### 2. Single Jack deals 4 twice (data)

**The question:** is Single Jack worth taking? Two hits of 3 for 1 Stamina is Pick Swing's 5 and a little, and it lost runs against the bot's own picks.

**The change:** `single_jack`'s Damage `amount` from 3 to 4, its `times` still 2, and its text from "Deal 3 damage twice" to "Deal 4 damage twice".

**The numbers,** over the judging seeds: as it is, 412 against 382, `worse`, 66 to 36; at 4, 412 against 393, `same`, 62 to 43. Played 4,654 times in its take batch, and passed none.

### 3. Gaff Hook deals 12 (data)

**The question:** is Gaff Hook worth taking? At 2 Stamina it dealt 8 and 3 Bleed, where the Heavy Hammer now deals 14.

**The change:** `gaff_hook`'s Damage `amount` from 8 to 12, its Bleed still 3, and its text from "Deal 8 damage and apply 3 Bleed" to "Deal 12 damage and apply 3 Bleed".

**The numbers,** over the first 10,000 seeds: as it is, 2,053 against 1,917, `worse`, 280 to 144; at 10, 2,053 against 1,981, still `worse`, 258 to 186; at 12, 2,053 against 2,021, `same`, 249 to 217.

### The three together

On the base batch's seeds, with all three, 2,118 won against 2,019, `better`, 75 seeds to 174, 21.2%: every target is still met, `target wins yes`, `target losses yes` (losses on levels 9 to 13: 516, 531, 752, 0 and 5,271) and `target decks yes`. The cards are taken more: Gaff Hook in 1,879 decks against 1,580, Single Jack 1,628 against 1,464, Lantern Swing 1,176 against 1,072.

### Tried, and not proposed

- **Rockfall at a cost of 2,** not 3: still `worse` over the first 10,000, 2,078 against 1,944, 214 to 80, hardly moved. Its cost isn't what's wrong. It takes 2 Light, which the bot never weighs, so it waits for a second player.
- **Padded Harness gaining 6 or 8 Guard,** not 4: still `worse` over the first 10,000, 283 to 189 at 6 and 274 to 205 at 8. Its worth is a trigger, at being hurt, which the bot doesn't count, so it waits too.

## Left for a Second Player, or Round 3

- **What the bot can't weigh,** for a fresh instance through `runner show`, or John: the seven darkening cards; the Light's cards, lamp_oil, flare, light_the_way, limelight, by_lamplight, rockfall and lights_out, and the Light's finds, Oil Can and Spare Wick; the draw cards, rope_line, abseil and follow_through; and the Gear whose worth is a perk or a trigger, night_eyes, ear_trumpet and padded_harness, which the bot now takes, as it takes all Gear.
- **Plain cards still `worse`,** for Round 3, after these three: double_jack and splinter, and the three Bleed skills the bot never takes, handful_of_hooks, feather_and_wedge and unseen_hooks.
- **The near verdicts of this round,** above, on the first 10,000 seeds.
- **The mended Heavy Hammer,** `heavy_hammer_mended`, still deals 15, only 1 more than the Hammer now. The contract's batches don't judge a mended form, so it's for the owner to say whether it rises with it, to 18, say.
- **The boss:** 5,217 of the 7,981 losses are at The Unlit, and 27.9% of the runs that reach it win, so the deep and the boss are where runs end, as the targets ask.

## What Was Decided, and What It Measured

The owner chose all three proposals, and the mended Heavy Hammer from 15 to 18, keeping its 4 over the plain one, as `evidence/ch27/pilot/decisions-2.md` in the book's evidence says. They're in `data/cards.json`: Lantern Swing deals 5, Single Jack 4 twice, Gaff Hook 12, and Heavy Hammer+ 18. Measured again with the game's own data, with the Release runner, on a copy in the system's temporary folder:

- **The base batch,** the first 10,000 seeds: 2,118 won, 21.2%, as the trial of the three together said, so the mended Hammer changed none of these runs; 7,882 lost, 7,070 of them on levels 9 to 13, 5,271 at the boss; no run stopped. `target wins yes`, `target losses yes` and `target decks yes`.
- **Single Jack,** over the judging seeds: never 426, always 410, `same`, 62 to 46, as its trial said.
- **Lantern Swing,** over the first 10,000 seeds: never 2,139, always 2,070, `worse`, 263 to 194, where its trial alone said `same`.
- **Gaff Hook,** over the first 10,000 seeds: never 2,122, always 2,077, `worse` at the edge, 265 to 220, where its trial alone said `same`.
- **John's seed:** won, on level 13, as before.

The two that moved back did so because a verdict is against the bot's own pick in a card's place: each trial changed its card alone, and with all three stronger, never taking one leaves the bot the other two, so its never batch won more, Lantern Swing's 2,037 to 2,139 and Gaff Hook's 2,053 to 2,122, while always taking it won more too, 1,998 to 2,070 and 2,021 to 2,077, but not as much. So a card judged alone and a card judged with the others changed can differ, and Round 3 judges the cards with these numbers. The mended forms didn't move with them: `single_jack_mended` deals 4 twice, as Single Jack now does, `gaff_hook_mended` 11 and 4 Bleed, less damage than Gaff Hook's 12, and `lantern_swing_mended` 5 and 2 Light. That's for the owner; nothing more is proposed in this round.

After this round, the owner made the three mended forms better than their plain cards again, as `evidence/ch27/pilot/decisions-3.md` says: Single Jack+ deals 5 twice, Gaff Hook+ 15 and 4 Bleed, and Lantern Swing+ 6 and 2 Light, and `tests/engine/MendedTests.cpp` holds every mended card to being better, field by field. The base batch over the first 10,000 seeds is unchanged by them, 2,118 won, 21.2%, every run as it was, since the bot's camps mend the first card in the deck, a starting one, so every target is still met.
