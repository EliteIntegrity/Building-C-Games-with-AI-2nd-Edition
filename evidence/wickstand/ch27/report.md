# The Balance Builder's Report, Wickstand's Chapter 27

27 November 2026. A fresh builder, from `brief.md`, measuring only, in a copy of `5149f0e` in the temp folder, with the repository untouched. The harness's counters at its hand-back stood at 154 tool uses, 322,920 tokens and 7,006,993 ms, about 117 minutes. What it said, word for word:

---

I measured everything the brief asked for and changed nothing in the game. The bot as it stands wins 63 of 500 runs, far below the design's aim. But it loses because of how it plays, not because of the game's numbers. A bot that plays more like you meets the aim already, so I don't propose making the game easier.

The repository is untouched: `git status` is clean at `5149f0e`. I didn't build in its `out` folder either.

**How I measured.** Every batch is 500 runs on seeds 1 to 500, played in a copy of `5149f0e` in the temp folder, with no sound or window. I added my own trial tool to the copy. It plays the same bot through the same flow and can change any number in `Tuning` for a run. It gives the same runs as `batch.exe` (checked on seeds 1 to 20). On seeds 1 to 100 the bot won 19, but over 500 it wins 63, so the first hundred were lucky ones.

## The design's aims, measured

| Aim | What I measured |
|---|---|
| A sensible bot wins 4 to 6 in 10 | The bot as it is: 63 of 500 (12.6%). Taking cards at random, as the aim words it: 40 (8.0%). **Not met.** |
| Standing still falls within 3 minutes | Falls at 1:57 on average, and 458 of 500 fall by 3:00. **Met.** |
| Drip Bats deal a quarter to a third of the damage | 3.3%. The bot steps out of 98.8% of swoops (352 hits in 29,695). Standing still, the bats deal 41% and hit 67% of swoops. **Not met.** |
| Taking any one upgrade wins 3 to 8 in 10 | Every upgrade is under 3 in 10, because the bot's normal rate is 12.6% (table below). |
| Every swoop can be dodged | The rules' test passes. |

**Where the runs fall, and to what:**
- **When:** 437 runs fell, at 4:53 on average. Four in five fell between 2:00 and 6:00, most often between 3:00 and 4:00.
- **The rings:** 105 fell within 30 seconds of a ring, mostly after the ones at 2:30 and 5:00.
- **The last blow:** Pale Crawlers 390, Elders 23, bats 24.
- **The first minute:** it costs the bot 33 of its 50 health, because it walks at crawlers out of time with its pick. After that it loses 12 to 25 health a minute.

## The bot's weakness, not the game's

Same seeds each time, changing only what the bot is slow to see:

| The bot | Won of 500 |
|---|---|
| As it is: everything a quarter second late | 63 (12.6%) |
| Everything at once | 424 (84.8%) |
| The swarm at once, a bat's tell a quarter second late | 449 (89.8%), bats 0.3% of its damage |
| The swarm a tenth of a second late, a bat's tell a quarter second late | 357 (71.4%) |
| The same, taking cards at random (I'll call this the person-like bot) | 263 (52.6%) |
| As it is, but hunts only when its pick is ready | 97 (19.4%); first-minute damage falls from 33 to 3 |
| As it is, but never hunts | 218 (43.6%) |

The quarter second costs the bot almost nothing against the bats. It costs it nearly everything against the crawlers: it walks into crowds it sees too late, and it hunts out of rhythm with the pick.

A person notices a bat's tell late, because it's a surprise. But they follow a swarm they're already watching ahead of time, and they feel the pick's rhythm ("Weapons make a great rhythm"). Your wins in all three playtests you reported, and "a little too easy", fit a player who wins 70 to 90% of runs, not 13%.

**What this means for the aims:**
- **The win aim.** "About half" was measured in the prototype against a bot that acted at once. Read against the bot as it is, the aim says make the game about four times easier, which goes against your verdict. Read against the person-like bot, the game meets it now: 52.6%.
- **Choosing cards.** You choose your cards rather than taking them at random. The person-like bot choosing by its own rule wins 71.4%, which matches "a little too easy".
- **How fragile the number is.** The win rate swings from 90% to 71% to 13% as the bot's lag on the swarm goes from 0 to a tenth to a quarter of a second. So the aim only means something once the bot is set against your own play.
- **The bats' aim.** No bot can measure it. Any bot that reacts in a quarter second steps out of a 0.6-second tell. The bats' share depends only on how well the player dodges: 0.3% for the best bot, 41% standing still.

## Every upgrade

The bot as it is, taking each upgrade whenever it's offered against never taking it, on the same 500 seeds:

| Upgrade | Takes it | Never takes it |
|---|---|---|
| Second Wind | 24.4% | 6.6% |
| Bright Lamp | 15.8% | 6.8% |
| Heavy Pick | 13.0% | 9.4% |
| Lodestone | 12.0% | 10.2% |
| Stout Heart | 10.8% | 9.2% |
| Backswing | 12.0% | 13.6% |
| Light Boots | 9.8% | 15.0% |
| Wide Swing | 8.2% | 13.8% |
| Long Haft | 7.8% | 16.6% |
| Quick Hands | 6.6% | 12.8% |
| Hot Wick | 3.6% | 21.2% |

This bot can't fight well, so upgrades that keep it healthy or keep crawlers away beat upgrades that help it fight. With the person-like bot, the three I checked are all inside the aim:

| Upgrade | Person-like bot takes it | Never takes it |
|---|---|---|
| Quick Hands | 47.8% | 50.4% |
| Heavy Pick | 52.6% | 51.6% |
| Hot Wick | 43.4% | 59.2% |

- **Hot Wick** is the weakest for both bots. The bot's habit of walking after sparks isn't the cause: with that turned off, it still wins 8.4% taking it against 18.4% without. Hot Wick burns within the inner half of the light, which shrinks from 75 to 29 pixels by 10:00, so four levels of it fade as the lamp does.
- **Your Hot Wick and Bright Lamp pairing** fixes that: a bot taking those two first wins 54.0%, against 43.4% taking Hot Wick alone.
- I propose no upgrade changes. I didn't run the other eight upgrades with the person-like bot, so those are still open.

**What the numbers say of the Heavy Pick:**
- **Why it waits:** a Pale Crawler has 9 health plus 2 a minute, and a swing deals 12. So from 1:30 a crawler needs two swings, and each level of Heavy Pick keeps them to one swing about 1.8 minutes longer.
- **The bot as it is:** the first minute is no different with it (32 damage against 33), but from 5:00 the damage it takes each minute halves. 415 runs are still going at 3:30 with it, against 340 without; at 7:30, 131 against 71.
- **The person-like bot:** it wins no more often with it (52.6% against 51.6%), but it takes 30% less damage (99 a run against 140), from the first minute on.

So you're right that it's an investment that pays back later. But the payback starts at 1:30, when crawlers outgrow one swing, before the Elders come at 3:30. The bot as it is hardly fights Elders at all (0.3 killed a run). And for the person-like bot, what it buys back is health, not wins.

**Glowcaps** aren't in the game yet, so I added them to the copy as the design describes them. They don't change the win rates:
- the bot as it is eats 3.8 a run and still wins 12.6%;
- the person-like bot, walking to them as it does to sparks, eats 4.7 and wins 51.8%;
- walking over them only by chance, it eats 3.2 and wins 54.8%.

Runs end in sudden crowds, not a slow loss of health. So balancing doesn't need to wait for glowcaps.

## Proposals

Each was tried on the copy over seeds 1 to 500.

1. **Measure the aims with the person-like bot** (the bot's code only, not the game's). It would follow the swarm a tenth of a second late, still meet a bat's tell a quarter second late, and for the win aim take cards at random. The random choice would be drawn in `batch.cpp`, as the chance player's walking is. *Question: which player does "about half" mean?* Before: 12.6%. After: 52.6% (71.4% when it chooses its cards). This changes decision 32, which was your own decision.
2. **Set the bot against your own play.** Save each of your next few runs' records from the dev screen: F1, then its last line, which works over any screen, including the end of a run. Replaying them gives your damage a minute, where you fall and the bats' share against you. That fixes the bot's lag and is the only way to measure the bats' aim.
3. **Only if you want it harder: make the lamp shrink further,** `lampEndReach` 58 to 48. *Question: can the shrinking lamp press the player, as it didn't press you, so that the lost cavers' oil and Bright Lamp matter?*

   | Lamp at 10:00 | Person-like bot | Bot as it is |
   |---|---|---|
   | 58 (now) | 52.6% | 12.6% |
   | 48 | 40.4% | 8.0% |
   | 40 | 36.0% | not run |

   The dodge test still passes with the lamp at 40; I ran it in the copy. Alternatives:
   - Pale Crawler health growth from 2 to 3 a minute: 45.6% and 7.6%.
   - A quarter more crawlers: 53.2%, no change.

   `tuning.h` is in the contract, so the follow-up's brief would need to allow the change, and the golden runs' fingerprints would change with it.
4. **Bats: don't tune them to a bot.** Shortening the tell from 0.6 to 0.4 seconds changes nothing: the person-like bot wins 52.6% before and 55.2% after, with the bats dealing 0.9% and then 0.8% of its damage; the bot as it is wins 12.6% and 12.8%. I'd restate the aim as a person's share, measured from your records.

## For you to decide

1. Which bot measures the aims: the person-like bot, which I recommend, or the bot as it is with the aim lowered?
2. Will you save the records of three to five of your runs?
3. A harder game now (the lamp ending at 48), or wait for your records first?
4. Should the bats' aim be a person's share of the damage rather than the bot's?

Everything is in the temp folder:
- **The copy**, with my trial tool (`tools\tune.cpp`) and the dodge check (`tools\dodge_check.cpp`): `<scratchpad>\ws`
- **One CSV per batch:** `<scratchpad>\runs`
- **The scripts that turn them into these numbers**, `analyze.py`, `extra.py`, `sweep.py` and `final.py`: `<scratchpad>\`
