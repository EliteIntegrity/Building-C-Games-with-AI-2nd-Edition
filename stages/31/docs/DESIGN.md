# Wickdown: The Design

Wickdown is a deckbuilder in which you lead an expedition down through a cave, with a lamp that burns down in every fight. This is its design, the brief that every part of the game is built from. The early chapters build exactly what's written here. Chapter 18's content instance writes the rest of the cards, enemies and finds from it, and Chapter 27's balance runs tune every number. Every name and number is the game's own.

## The Premise

Long ago, an expedition went down into a vast cave system and never came back. You follow their chalk marks down. What they left behind becomes your equipment, their journal pages become the discoveries you make, and at the bottom is whatever stopped them.

The tone is an eerie adventure, not gore. A suggested period: around a century ago, when cavers went down with rope, brass and a lamp that burned oil.

## A Run

- **One caver, one act:** twelve levels down, then the boss.
- **Three zones** on the way down, each with its own enemies and backdrop: the dry upper caves (levels 1 to 4), the flooded middle (5 to 8), and the deep (9 to 12).
- **The map is a side view of the cave.** Passages branch downward, and each passage leads to a place:

| Place | What happens |
|---|---|
| Fight | One or more enemies from the current zone |
| Hard fight | A tougher enemy, with a find as part of the reward |
| Discovery | A short scene with a choice, often from the first expedition's journal |
| Trader | Buy cards and finds, or leave a card behind |
| Camp | Choose one: rest, mend a card, or trim the lamp |
| Cache | A find, left by the first expedition |
| Boss | The bottom of the cave |

- **Map rules:** level 1 is all fights; hard fights only from level 4; every passage meets a cache at level 6; level 12 is all camps, just before the boss. No passage has two camps or two traders in a row. Passages only lead to the place below or one beside it, and they never cross.
- **You only see so far.** Your lamplight shows what lies in the next three levels; deeper places show as passages with no type until you get closer.
- **After a fight:** silver, and a choice of three cards (or none).
- **Health carries over** between fights. The caver starts with 50 health. The run ends at 0 health, or with the boss beaten, and writes an expedition log: the seed, how far you got, your deck and your finds.

## A Fight

- **Your turn:** gain 3 Stamina and draw 5 cards. When the draw pile runs out, shuffle the discard pile to make a new one. Play cards by paying their Stamina, then end your turn. Your hand is discarded, except cards marked Kept.
- **Guard** absorbs damage before health does. Whatever Guard you have left is lost at the start of your next turn.
- **The enemies' turn:** each enemy does what its intention showed, in order from left to right.
- **The fight ends** when every enemy is at 0 health, or you are.

**Damage, in whole numbers:** the card's damage, plus the attacker's Might, minus 2 if the attacker is Shaken, plus 2 if the target is Exposed, plus 2 if an enemy hits you in the Dark. It never goes below 0. Guard takes it first, then health.

**Every number explains itself.** An intention shows its parts as well as its total, such as Swoop 3 and Might 2. The fight's log, which you can open at any time, says how each hit came out: its parts, what your Guard stopped, and the health you lost.

## The Lamp

The lamp is the game's own idea, and it touches everything.

- **Light** runs from 0 to 10. Each fight starts at your lamp's level, which is 6 at the start of a run.
- **It burns down:** at the start of each of your turns after the first, Light drops by 1.
- **What you can see depends on it:**

| Light | Name | Effect |
|---|---|---|
| 4 to 10 | Bright | Enemy intentions show in full: the kind of move and its number |
| 1 to 3 | Dim | Intentions show only the kind of move: attack, guard or trick |
| 0 | Dark | Intentions are hidden, and every enemy hit deals 2 more damage |

- **Cards and finds change it.** Some raise the Light, some spend it, and some are stronger in the Dark.
- **The timing:** with no help, a fight goes Dim on turn 4 and Dark on turn 7. Normal fights should end in the Bright. Hard fights and the boss push into the Dim and the Dark.
- **The cold:** from turn 30 of a fight, as each of your turns starts, you lose 1 health, then 2, then 3 and so on, which Guard doesn't stop, so no fight goes on for ever, however well both sides guard. The lamp's tip says when it comes, and the fight's log names it. It's the owner's rule for long fights, from Chapter 27's first balance round.

It does three jobs. It stops long, careful fights from being free. It makes two ways to play, keeping the light up or learning to fight in the dark. And the screen, the sound and the music can all follow it.

## Statuses

| Status | Effect | How long |
|---|---|---|
| Might | +1 damage on each hit, for each point | The whole fight |
| Footing | +1 Guard from each card that gives Guard, for each point | The whole fight |
| Bleed | At the end of its holder's turn, loses health equal to its Bleed, ignoring Guard; then Bleed halves, rounding down | Until it reaches 0 |
| Shaken | Deals 2 less damage on each hit | 1 turn per point |
| Exposed | Takes 2 more damage from each hit | 1 turn per point |

"1 turn per point" means the number drops by 1 at the end of its holder's turn.

## Cards

- **Three kinds:** an Attack deals damage, a Skill does anything else, and Gear stays in play for the rest of the fight.
- **Two keywords:** Used up means the card leaves the deck for the rest of the fight once played, and Kept means it isn't discarded at the end of your turn.
- **Rarity:** common, uncommon and rare. Each card also has an improved version, made at a camp by mending it.
- **About 60 cards** in six groups: picks and hammers (damage), ropes and bracing (Guard), lamp work (Light), dark work (stronger in the Dark), chisels and hooks (Bleed), and gear.

**The starting deck, exactly** (the first chapters test these):

| Card | Kind | Cost | Effect | Copies |
|---|---|---|---|---|
| Pick Swing | Attack | 1 | Deal 5 damage | 4 |
| Brace | Skill | 1 | Gain 4 Guard | 4 |
| Trim the Wick | Skill | 0 | Gain 1 Light, then draw a card | 2 |

**Examples from the pool** (Chapter 18 writes the rest):

| Card | Kind | Cost | Effect |
|---|---|---|---|
| Heavy Hammer | Attack | 2 | Deal 14 damage |
| Thrown Rock | Attack | 0 | Deal 3 damage to a random enemy |
| Chisel Strike | Attack | 1 | Deal 4 damage and apply 3 Bleed |
| Blind Swing | Attack | 1 | Deal 5 damage, or 12 in the Dark |
| Rockfall | Attack | 3 | Deal 9 damage to every enemy, and lose 2 Light |
| Rope Line | Skill | 1 | Gain 3 Guard, then draw a card |
| Lamp Oil | Skill | 1 | Gain 3 Light. Used up |
| Flare | Skill | 1 | Set the Light to 10. Expose every enemy. Used up |
| Douse | Skill | 0 | Set the Light to 0, and gain 2 Stamina |
| Chalk the Wall | Skill | 0 | Gain 2 Guard. Kept |
| Belay Rig | Gear | 2 | At the start of each of your turns, gain 3 Guard |
| Night Eyes | Gear | 2 | In the Dark, take no extra damage, and hit for 2 more |

## Enemies

Each enemy follows a pattern of moves: a fixed cycle, or a simple rule such as "guard when below half health". Its next move is its intention.

The upper caves' enemies only cycle, so a player can learn them, and they teach the player to read intentions. Tougher enemies also choose some moves by chance: every enemy from the flooded middle down, and every hard fight and boss. So in the long fights, where the lamp burns low, the Dark always hides something a good memory can't recover. The chance comes from the fights' own random stream, so replays and saves still come out the same.

**The first two, exactly** (Chapters 7 and 8 use them):

- **Pale Crawler:** 24 health. It cycles through Bite (6 damage), Bite (6 damage), and Hunker (gain 8 Guard).
- **Drip Bats:** a pair, each with 10 health. Each one does Swoop (3 damage) every turn. Whenever another enemy dies, each Drip Bat still alive gains 2 Might, so the Swarm Mother's death angers every bat she called.

**The rest of the roster** (Chapter 18 writes them):

| Enemy | Where | The idea |
|---|---|---|
| Wick Moth | Upper caves | Drawn to the lamp: steals 1 Light a turn, and bites for 4 |
| Rock Mimic | Upper caves | Looks like a boulder: guards heavily, then hits hard every other turn |
| Cave Spider | Upper caves | Bites for a little and applies Bleed |
| Glowworm Swarm | Flooded middle | Weak hits, but you gain 1 Light each time it's hurt |
| Gas Pocket | Flooded middle | Swells for three turns, then bursts for heavy damage and puts the lamp out, unless it's killed first |
| Tunnel Worm | Flooded middle | Hits hard, then burrows behind a big Guard, in turn |
| Blind Eel | The deep | Hits harder in the Dark |
| Lost Prospector | The deep | One of the first expedition, changed by the deep: hits and applies Shaken |
| The Lamp Thief | Hard fight | Steals 2 Light a turn, and gains Might each time it does |
| Deep Warden | Hard fight | Gains Guard every turn and swings slowly but hard |
| Swarm Mother | Hard fight | Calls two Drip Bats every third turn |
| The Unlit | Boss | Smothers the lamp every third turn, setting the Light to 0, and grows stronger in the Dark |

## Finds

Finds are passive items left by the first expedition, about 20 of them. Each one hooks into a moment of the game, so they're where the item system gets tested. Examples:

| Find | Effect |
|---|---|
| Spare Wick | Start each fight with 2 more Light |
| Canary Cage | In the Dim, intentions still show in full |
| Old Helmet | Start each fight with 6 Guard |
| Climbing Gloves | Start each fight with 1 Might |
| Glowstone | Whenever the Light drops to 3, gain 5 Guard |
| Water Flask | Heal 4 health after each fight |
| Lucky Carabiner | Once per run, survive a killing blow with 1 health; then it breaks |
| Brass Compass | The map shows two more levels ahead |

## Camps, Traders, Caches and Discoveries

- **Camp:** choose one. Rest heals 15 health. Mend improves one card. Trim the Lamp raises your lamp's level by 1 for the rest of the run, up to 10.
- **Trader:** sells five cards and two finds for silver, and for a price lets you leave a card behind, removing it from your deck.
- **Cache:** one find.
- **Discoveries:** about eight short scenes, each with two or three choices. A few examples: the first expedition's old camp (take a find or some silver), a narrow squeeze (lose 6 health, or leave a card behind), still water (mend a card, or drink and heal), and a journal page (choose one of three cards).

## Supplies

From Chapter 31, as its lead designed them, on a branch of their own:

- **A supply is a card the caver carries in the pack, not the deck,** and only a card marked Used up can be one, such as Lamp Oil, a Flare or a Blasting Charge. In the deck, a Used-up card is gone for one fight. In the pack, it's gone for good once it's played. A card in the deck is help the caver hopes to draw, and a supply is help the caver chooses the moment for.
- **Getting one:** wherever cards are offered to choose from, after a fight or on a discovery's journal page, a Used-up card among them can go in the pack instead of the deck. It's one choice from the offer: take a card, pack one, or neither.
- **The pack holds two.** A full pack takes no more, and nothing in it can be thrown away to make room, so a supply is for using, not for saving.
- **Using one:** as each fight starts, before the first draw, every supply comes out of the pack into the hand. It stays there, as a Kept card does, until it's played. It's played as the card it is, for its cost, and at an enemy if its card needs one, and then it's used up, as its card says. Once the fight is over, a supply that was played is gone from the pack. One that wasn't goes back in the pack for the next fight.
- **The caver can always tell.** The hand marks a supply, so it's never mistaken for the same card drawn from the deck, and the cards offered say what the pack holds and what packing does.

## The Look

- **Lamplit pictures:** dark backgrounds, with warm light falling from one side. The card frames are brass and leather.
- **The screen follows the Light.** It dims and closes in at the edges as the lamp burns down, and brightens when you trim it.
- **One layout:** landscape, drawn at a fixed size of 1280 by 720 and scaled to fit with bars at the edges. On a phone you hold it sideways.
- **About 95 pictures** (cards, enemies and finds), plus three zone backdrops, the map, the title screen, the frames, and icons for the statuses and intentions.

## The Field Journal

From Chapter 28, from John's fourth playtest: a bestiary that fills in as the caver meets each enemy. Each enemy has an entry once it's been met, with its name and painting, and each of its moves once the caver has seen that move made in the light, with the words the card table's tips give it; and a move's tip in a fight says what it does once the caver has seen it before. It's kept across runs, and the title opens it. It unlocks nothing and changes no rule, only what the caver is told. Its rules are in `docs/JOURNAL.md`.

## Settings and the Expedition Log

From Chapter 30, as the owner decided, and as `docs/SHIP.md` says:

- **Settings:** a screen of its own, opened from the title, holds the music's and the sounds' volumes, full screen, which Windows and a browser both have, and the card table's pace, normal or fast. The fast pace plays the table's events out in half the time, beat for beat; it changes only how long the table takes, never the rules, so a record replays the same at either pace. The title holds the volumes no longer.
- **The expedition log:** a screen from the title lists every finished expedition, newest first, the last 50 kept, in a browser too: each one's seed, how far the caver got and how it ended, and opened, its deck and its finds, as "A Run" gives an expedition's log, and the version it was played with.
- **The version** shows on the title, as in "Version 1.0.0".

## Sound and Music

Drips, echoes, the lamp's hiss and its flicker as it runs low, with each zone sounding different. The music is in layers that fall away as the Light drops, so the Dark is nearly silent.

## Rules for the Rules

These make the game testable, and they become the contracts in Chapters 6, 7 and 11.

- **Whole numbers only,** with flat bonuses and penalties, and halves rounded down.
- **Separate random streams,** each seeded from the run's seed: one each for the map, rewards, shuffles, fights and discoveries. Adding a card reward never changes the map.
- **One kind of record for everything.** A replay, a saved game and a bug report are the same thing: the seed and the list of choices. Loading replays them. A save from an older version of the rules says so and starts a new run instead.
- **The bot sees only what you see.** In the Dark, it can't read hidden intentions either.
- **A fixed list of effects:** deal damage (to one enemy, all of them or a random one, any number of times); gain Guard; apply a status; draw cards; gain Stamina; change the Light; add a card to your hand or discard pile; heal, up to full health; and call enemies into the fight, who join at the right-hand end, up to the most a fight can hold, and don't act in the turn they arrive. Any of these can depend on a condition, such as "in the Dark" or "with at least 5 Light".
- **A fixed list of moments for finds, Gear and enemies to hook into:** the fight starts, a turn starts or ends, a card is played, the Light changes, someone is hurt, an enemy dies, the fight ends, and you arrive at a place.
- **A fixed list of perks,** for finds and Gear that change a rule for as long as you have them, instead of acting at a moment: the Dark's extra damage doesn't hit you; your hits deal a set amount more in the Dark; intentions show in full in the Dim; the map shows a set number of levels further ahead; and you survive one killing blow with 1 health, after which the find breaks. Night Eyes has the first two, Canary Cage the third, Brass Compass the fourth and Lucky Carabiner the fifth.
- **A fixed list of outcomes for places:** heal, up to full health; lose health; gain silver; pay silver, if you have enough; gain a find; add a card to your deck (a given one, your pick of a few, or none); leave a card of your choice behind; mend a card of your choice; and trim the lamp. The rewards after a fight, and every camp, trader, cache and discovery, are made from these.

## Where Each Piece Arrives

| Chapter | The game gains |
|---|---|
| 3 | The throwaway prototype: Pick Swing and Brace against a Pale Crawler, vibe-coded |
| 6 | Pick Swing and Brace, with their tests |
| 7 | The whole fight: Stamina, drawing and shuffling, Trim the Wick, the Pale Crawler's intentions, winning and losing, and the lamp burning down, with what you can see following it into the Dim and the Dark |
| 8 | Cards and enemies as data, and the Drip Bats, so there's more than one target |
| 11 | Statuses, Gear, the first finds, the Dark's extra damage, and the Drip Bats' frenzy |
| 14 | The dev screen |
| 16 | The map, rewards, silver, camps, the trader, caches, discoveries and saving |
| 17 | The card table, and the screen that dims with the Light |
| 18 | The full pool of cards, enemies, finds and discoveries, the hard fights and the boss |
| 19 | The sound, and the music's layers |
| 20 | The art |
| 26 and 27 | The bot and the balance runs, which tune every number here |
| 29 | The card table's look, restored from the first build's |
| 30 | Settings, the expedition log, and shipping |
| 31 | One-use supplies, on a branch of their own, by a lead that runs its own builders |

## Left Out on Purpose

One caver with no other characters to choose, one act, no unlocks between runs, and no multiplayer. Each one makes a good small adventure for readers to direct on their own in the last chapter. One-use supplies were left out too, until Chapter 31's lead put them in on a branch of their own, as "Supplies" says.
