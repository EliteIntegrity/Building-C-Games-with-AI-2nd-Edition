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

- **Map rules:** level 1 is all fights; hard fights only from level 4; every passage meets a cache at level 6; level 12 is all camps, just before the boss. No passage has two camps or two traders in a row. Passages only lead to the place below or one beside it, and they never cross. A fight never has the same enemies as the fight just before it, unless its zone has no other fight of its kind. Two encounters with the same enemies, such as the Swarm Mother's in the upper caves and in the flooded middle, count as the same fight.
- **You only see so far.** Your lamplight shows what lies in the next three levels; deeper places show as passages with no type until you get closer.
- **After a fight:** silver, and a choice of three cards (or none).
- **Health carries over** between fights. The caver starts with 50 health. The run ends at 0 health, or with the boss beaten, and writes an expedition log: the seed, how far you got, your deck and your finds.

## A Fight

- **Your turn:** your Stamina is refilled to 3, so any you didn't spend is lost, and you draw 5 cards. When the draw pile runs out as you draw them, shuffle the discard pile to make a new one. That's the only time it's shuffled back, so a card that draws when the draw pile is empty draws nothing. Play cards by paying their Stamina, then end your turn. Your hand is discarded, except cards marked Kept.
- **Guard** absorbs damage before health does. Whatever Guard you have left is lost at the start of your next turn.
- **The enemies' turn:** each enemy does what its intention showed, in order from left to right.
- **The fight ends** when every enemy is at 0 health, or you are.
- **Taking back:** in a practice fight, the cards played this turn can be taken back, the last first, as long as each showed nothing new. That means it drew no card, used no chance, raised no Light and showed no more of what the enemies will do. In a run, every play stands.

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

It does three jobs. It stops long, careful fights from being free. It makes two ways to play, keeping the light up or learning to fight in the dark. And the screen, the sound and the music can all follow it.

## Statuses

| Status | Effect | How long |
|---|---|---|
| Might | +1 damage on each hit, for each point | The whole fight |
| Footing | +1 Guard each time its holder gains Guard, for each point | The whole fight |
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
| Heavy Hammer | Attack | 2 | Deal 11 damage |
| Thrown Rock | Attack | 0 | Deal 3 damage to a random enemy |
| Chisel Strike | Attack | 1 | Deal 3 damage and apply 3 Bleed |
| Blind Swing | Attack | 1 | Deal 5 damage, or 12 in the Dark |
| Rockfall | Attack | 3 | Deal 9 damage to every enemy, and lose 2 Light |
| Rope Line | Skill | 1 | Gain 3 Guard, then draw a card |
| Lamp Oil | Skill | 1 | Gain 3 Light. Used up |
| Flare | Skill | 1 | Set the Light to 10, and every enemy is Exposed for 1 turn. Used up |
| Douse | Skill | 0 | Set the Light to 0, and gain 2 Stamina |
| Chalk the Wall | Skill | 0 | Gain 2 Guard. Kept |
| Belay Rig | Gear | 2 | At the start of each of your turns, gain 3 Guard |
| Night Eyes | Gear | 2 | The Dark's extra damage no longer hits you, and in the Dark your hits deal 2 more |

## Enemies

Each enemy follows a pattern of moves, a fixed cycle. It can also react once to what happens, by a simple rule such as "guard when it drops below half health". It plans its next move as your turn starts, and that move is its intention.

The upper caves' enemies only cycle, so a player can learn them, and they teach the player to read intentions. Tougher enemies also choose some moves by chance: every enemy from the flooded middle down, and every hard fight and boss. So in the long fights, where the lamp burns low, the Dark always hides something a good memory can't recover. The chance comes from the fights' own random stream, so replays and saves still come out the same.

**The first two, exactly** (Chapters 7 and 8 use them):

- **Pale Crawler:** 24 health. It cycles through Bite (6 damage), Bite (6 damage), and Hunker (gain 8 Guard).
- **Drip Bats:** a pair, each with 10 health. Each one does Swoop (3 damage) every turn. When one dies, the other gains 2 Might.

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
| Climbing Gloves | Start each fight with 1 Might, but Shaken for the first turn |
| Glowstone | Whenever the Light becomes 3, gain 5 Guard |
| Water Flask | Heal 4 health after each fight |
| Lucky Carabiner | Once per run, survive a killing blow with 1 health; then it breaks |
| Brass Compass | The map shows two more levels ahead |

## Camps, Traders, Caches and Discoveries

- **Camp:** choose one. Rest heals 15 health. Mend improves one card. Trim the Lamp raises your lamp's level by 1 for the rest of the run, up to 10.
- **Trader:** sells five cards and two finds for silver, and for a price lets you leave a card behind, removing it from your deck.
- **Cache:** one find.
- **Discoveries:** about eight short scenes, each with two or three choices. A few examples: the first expedition's old camp (take a find or some silver), a narrow squeeze (lose 6 health, or leave a card behind), still water (mend a card, or drink and heal), and a journal page (choose one of three cards).

## The Field Journal

The first expedition kept a journal of the creatures it met, and the caver keeps it going. Each creature has a page, which fills in as the caver learns about it, across every run:

- **Once met:** its name, its picture, and the part of the cave it lives in.
- **Each move,** once the caver has seen it made, with what it does.
- **Its health,** once the caver has beaten it.
- **Its habits,** once the caver has beaten it three times: the order of its moves, and what it does by chance or by rule.

The journal shows only what the caver has seen, so it learns from what each fight showed, as the screen does. It's knowledge, not power: it unlocks nothing, and the rules never see it. So a run plays out the same with a full journal or an empty one, and records replay the same either way.

## The Look

- **Lamplit pictures:** dark backgrounds, with warm light falling from one side. The card frames, panels and buttons are brass and leather. The pictures are paintings, and the browser loads smaller copies of them, a zone at a time, so its download stays small.
- **Type from an old book:** the game's name and every heading are in IM Fell English, from old printed books, and the rest is in Roboto Mono, like an expedition's typewritten notes.
- **The screen follows the Light.** It dims and closes in at the edges as the lamp burns down, and brightens when you trim it.
- **One layout:** landscape, drawn at a fixed size of 1280 by 720 and scaled to fit with bars at the edges. On a phone you hold it sideways.
- **About 95 pictures** (cards, enemies and finds), plus three zone backdrops, the map, the title screen, the frames, and icons for the statuses and intentions.

## Sound and Music

Drips, echoes, the lamp's hiss and its flicker as it runs low, with each zone sounding different. The music is in layers that fall away as the Light drops, so the Dark is nearly silent.

## Rules for the Rules

These make the game testable, and they become the contracts in Chapters 6, 7, 11 and 12.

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
| 12 | Enemies that plan their moves, choose some by chance, react by rules, and call others in |
| 14 | The dev screen |
| 16 | The map, rewards, silver, camps, the trader, caches, discoveries and saving |
| 17 | The card table, and the screen that dims with the Light |
| 18 | The full pool of cards, enemies and finds |
| 19 | The run and the card table together, every enemy placed on the way down, the hard fights and the boss, each card's mended form, and the rest of the discoveries |
| 20 | The sound, and the music's layers |
| 21 | The art |
| 26 and 27 | The bot and the balance runs, which tune every number here |
| 28 | The Field Journal |
| 29 | Settings, the expedition log, and shipping |

## Left Out on Purpose

One caver with no other characters to choose, one act, no potions or other one-use supplies, no unlocks between runs, and no multiplayer. Each one makes a good small adventure for readers to direct on their own in the last chapter.
