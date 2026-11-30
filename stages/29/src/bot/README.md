# src/bot

## What It Does

The bot, from Chapter 26: a player in code that picks one of the legal
Choices its caller gives it, from a fight's View or a run's, and the
catalog, by the ten rules of thumb in `docs/BOT.md`, like a careful
beginner. It keeps nothing between Choices and uses no clock and no chance
of its own, so a run it plays is a record that replays. The runner plays
whole runs with it in batches, and from Chapter 27 leans on named cards
with `bot::Leanings`, to measure the balance. From Chapter 27's first
balance round, its lean rule takes every Gear card offered too, after any
its leanings take, as `docs/BOT.md` says, and from Chapter 28 only Gear
that acts as each turn starts. From Chapter 28, too, its ready rule plays
a card for the Light, to put the lamp out for a card stronger in the Dark,
or to draw, aiming one for the Light or a draw at the enemy nearest death,
as it aims its other attacks, and its camp rule mends the rarest card that
isn't a starting card, then the dearest, and with none trims the lamp.
From the third balance round, it draws only while the draw pile holds a
card, or the discard pile one that doesn't draw, so a Trim the Wick is
never played only to draw back the other, which made four of the runs in
`docs/balance/round-3.md` endless. From Part 5's review, it counts what a
card does to the Light all together, with `lightAfter()`, so a card that
gains 1 Light and loses 1 raises nothing, and isn't played for the Light.

A fight's five rules, finish, block, ready, hit and light, are in
`Bot.cpp`, and a run's five, lean, path, suit, camp and option, in
`RunRules.cpp`, each a function that picks a place in the legal list or
nothing, weighed in the order of `bot::RULES`. What they count, a card's
hit, harm, Guard and damage, what's coming and when the hero is hurt, is
in `Count.h`, exactly as "How It Counts" in `docs/BOT.md` gives it, from
Chapter 28's darkening, draws, Gear that acts as each turn starts and
rarity too. Where that left a choice, in the Dark an enemy's strongest
attack is the move that deals the most with the Dark's extra damage on
each of its own hits, as `tests/engine/BotCountTests.cpp` holds it. From
Chapter 28, the cards stronger in the Dark that putting the lamp out must
leave Stamina for are all those in the hand, as `docs/BOT.md` words it,
the card that puts it out among them, as `tests/engine/BotRulesTests.cpp`
holds it, with the builder's other cases of the three changed rules.

## What It May Use

The rules' Views, `rules/View.h` and `rules/RunView.h`, `rules/Choice.h`
and the vocabulary, the catalog among it, as the include check allows: no
front, so it never sees past a View, and no content, SDL or screen. It's in
the parts that decide a game, so the same-order check reads it, as
`docs/SAME.md` says.

## Where to Start Reading

`Bot.h`, the bot's shared header, with `docs/BOT.md`, which gives every
rule, then `Count.h`, how it counts, and `Bot.cpp` and `RunRules.cpp`, its
rules, then `Count.cpp`.

## Its Files

- `Bot.cpp`: the bot's rules of thumb for a fight, and their names.
- `Bot.h`: the bot, its rules' names and its leanings. A shared header.
- `CMakeLists.txt`: the bot's library.
- `Count.cpp`: how the bot counts, carried out.
- `Count.h`: how the bot counts, as "How It Counts" in `docs/BOT.md` says.
- `RunRules.cpp`: the bot's rules of thumb for a run, outside its fights,
  with the leanings.
