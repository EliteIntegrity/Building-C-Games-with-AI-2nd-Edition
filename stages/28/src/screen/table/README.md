# src/screen/table

## What It Does

The card table, from Chapter 17, in the namespace `screen::table`: a fight
as the player sees it, drawn through a Canvas in the palette's colors, lit
by the lamp, and played with a mouse or a finger alike, through points
rather than SDL's events, at times the caller gives, so a test can play it
with no window and no clock. Every fight is shown on it, in a run and in
the practice fights, through the fight screen's door in `screen/debug`.

The table paints the fight's cave over the whole screen, as
`CardTable::setCave()` is told, the upper caves' until then: the game tells
it the run's zone's, or the boss's, every frame, and the practice fights
keep the upper caves'. The cave's floor is `FLOOR`, 452 units down, as the
art orders painted it, and the caver stands on it in `CAVER_BOX`, beside
its panel, and each enemy under its panel, in a square box from
`figureBox()`, bigger the more health it has. The cave, the caver and the
enemies are drawn before the lamplight, and every number, word and card
after it, so the lamp never darkens them. The figures' moves are in
`TableFigures.cpp`: from playtest 7, an enemy rises where it stands as it
makes its move, by `RISE`, and leans toward the caver only as its blow
crosses the table, so a move that isn't a blow never looks like one. A card's picture is on top of
the card, at its shape, with its cost, its kind and its name over its
edges; a card too small for one, as the card played at an enemy is, has
none. Each hit whose attacker isn't its target is a blow, which crosses the
table from the attacker's chest to the target's in the `BLOW` before its
beat, in `TableBlows.cpp`, so it changes no beat's time; a Bleed isn't one.
From playtest 4, each blow is drawn as the kind it is, in `Blows.h`: the
card's or the move's id says which, in `BlowKinds.cpp`, as a Pick Swing
swings and a Bite bites, and `BlowShapes.cpp` draws each kind with the
canvas's lines, and the mark it leaves for `IMPACT` once it lands. Blows are
drawn over the panels and the hand, so the card played at an enemy, which
waits over its figure, never hides one.

From Chapter 28, the hand is fanned as a hand of cards is held, as the
first build's was. Its cards lie on an arc along the bottom, each turned as
the arc turns where it rests, by `cardTurn()`, and lower toward the ends,
`CARD_STEP` apart, or closer as the hand grows, so the ends are never more
than `FAN_WIDTH` apart and a full hand still fits between the piles. Each
card is over the one before it. Every name shows whole in a hand of six,
and its start in one of ten; the bot's hands held at most eight in its
first 40 runs. The ends rest partly below the screen's edge, never their
names. The card the pointer is on rises out of the fan, upright and whole,
as the card picked up does, its top `LIFT` above `HAND_TOP`, so its words
read as plainly as they did in the flat hand; it stays risen while the
pointer is in its place in the fan too, so it never drops and rises again
as the pointer moves, and the card picked up is drawn lighter, as before.
A press finds a card where it's drawn: one at rest by its turned shape,
`onCard()`, and a risen one by its upright box, so a click and a touch land
on the card as drawn. What's drawn on top takes the press: the hand is
drawn over the buttons and the piles, so a card picked up or risen near
the fan's right end, which covers part of Undo, takes a click there, and
Undo isn't lit under it; and a card flying into the hand is found only once
it has landed, never in the gap it's flying to. A card picked up from the
fan, by a click, a drag
or a touch, hits the enemy drawn where it's aimed, as `enemyAt()` finds
it, even once another has fallen. A card flying into the hand, or out of
it, turns as it goes. The table turns a card with the canvas's own `turn()`
and `unturn()`, in `screen/draw/Canvas.h`, which the real canvas follows
and the recording canvas records, so the tests see a card drawn turned at
rest and upright once it's risen. The run's screens draw a card with
`drawCard()` upright, as before, since only the hand turns it.

The table plays out what a choice did one event at a time, each at its
beat, as `Timings.h` gives them, so numbers change one at a time, in
order. It plays each event's cue as that event's beat comes; what it
finishes at once, as a press does, or plays out later than `LATE_CUE` in
`Timings.h`, as under the fight's log, plays nothing. From playtest 4, the
hand answers at once while a choice plays out: a press on a card that can
be played, and that no beat still to come takes from the hand, picks it up
or drags it, and with a card picked up, a press where it can be played
plays it, and the playing out runs on. Only the cards about to leave the hand, as at a turn's end, and
presses anywhere else, still finish it at once. The hand as shown and the
View's differ while it plays out, so a card picked up is kept by its place
in the View's hand, and found in the hand as shown by its number.

The buttons, End Turn, Undo and the log's, are drawn as every button is,
in `screen/Buttons.h`, lit while the pointer is on one. The lamp's note as
the Light changes slides out from the lamp along the bar, rather than
rising past the screen's top edge, and an enemy's numbers start over its
figure, from playtest 7 under its next move's plate, and sink as they
fade, so they never cover its name, as rising from its health bar did, nor
its next move.

It draws up to three enemies in one row of tall boxes, each panel over its
figure, and more, as the Swarm Mother's calls make, in two rows of short
boxes, the first row holding the extra one, each figure at its box's left
and its panel and plate beside it, in smaller text. Only the living have
places on the table, and a dead one only while it falls, as `onTable()`
in `Shown.h` says, so once its fall is done the rest share the row again,
even while later beats are still to come. From Part 5's review, every
enemy is drawn, aimed at and pointed at where one layout puts it at that
time, `enemyPartsNow()`: a click, a drop and the enemy lit as a card is
aimed land on the enemy whose box, as drawn, holds the point, by
`enemyAt()`, as the table was when it last took the fight in. From
playtest 7, an
enemy's panel holds only what's true of it now, as the caver's does: its
name, its health as "X / Y health", its Guard on a row of its own, "Guard
0" dimmed when it has none, and its statuses, each a chip of a swatch in
its color and its name and points, as in "Bleed 3", the caver's too. Its
intention, what it will do next, is under the panel, on a plate of its
own, darker than the panel, edged in chalk dashes, as the first build's
bubble was, and captioned "Next move", with a tail toward the figure, as a speech bubble
has, so the Guard it will gain is never taken for the Guard it has, as
`docs/DECISIONS.md` says; once the enemy has moved, it says "Done", with
no plate. The figure's place starts at the same height whatever the panel
holds, so a status never moves it. The intention says its kind in words,
as "Attack 6", with no icon. An enemy that won't act shows "Won't act" on
its plate, whatever the Light, and one that has arrived since your last
turn ended has an "Arrived" tab. Where the lamp shows a
move in full, its intention names it, and under the number come the move's
name, from the catalog, and the number's parts, in Tiny text, as a line of
spans, as in "Swoop 3 + Might 2", the parts after the first in brass. A
Trick, which has no number, shows only its name. An attack whose hit lands
more than once says so under them, as in "hits twice". From Part 5's
review, `enemyParts()` lays out the panel and the plate together, without
a canvas, as the chips are, each Tiny character `CHIP_CHARACTER` wide, so
the plate's tip covers the plate just as it's drawn: each part stays whole
on a line where it fits, and one too long for a line wraps at its spaces.
A short box holds its whole panel and plate: the plate's caption, kind and
hits come first, then as many chips as leave room for them, the rest
stood for by one chip saying how many, as in "+2", whose tip explains each
of them, and then the lines of the parts there's room for, each part whole
or not at all, since the intention's tip says the rest. With a card that
needs a target picked up, each enemy it can be played at is edged in
brass, and from playtest 7, the one it's aimed at, where the pointer is or
the card is dragged, which it would hit, is lit all round in the lamp's
color, and washed with it. Pointing at
anything, or a long press on it, shows its tip, since a finger can't hover.
From Chapter 23, the long press is the contract's,
`Pointed::LONG_PRESS_TIME`, as `LONG_PRESS` in `Timings.h` says, and the
game calls the table's `leave()` when the pointer goes, which puts away
any tip, a long press's among them, until the pointer moves or presses
again, and ends no press.

From Chapter 28, it tells a player what `docs/WORDS.md` says, in the words
part's, `src/words`: every tip is its words, an intention's said with the
Field Journal the game hands the table with `keepJournal()`, so a move the
journal has seen says what it does. The lamp says its Light alone, as in
"Light 6", over the three bands' labels, the one the Light is in lit; and
once a LightChanged's beat comes, what changed the Light, and why, shows
below the lamp, as a tip does, until the next one's beat comes or the
playing out ends, as the owner decided, so there's time to read it.

## What It May Use

What every screen may, as the screen part's README says: the rules'
shared headers, from Chapter 28 `words`, `screen/draw`, `sound`,
`platform` and SDL, but never SDL's drawing. The run's screens show a fight on the card table, with the
dev screen over it, so the public parts of `screen/debug/FightScreen.h` and
`screen/debug/DevScreen.h` stay as they are. From playtest 8, the run's
screens draw a mend's cards with `drawCard()`, in `Cards.h`, as the hand
does, so a change to how the hand draws a card changes them too.

## Where to Start Reading

`CardTable.h`, the table's front, then `CardTable.cpp` and
`CardTableInput.cpp`. Then how a choice plays out: `Shown.h`,
`Playback.h` and `Timings.h`. Then where everything goes, `TableLayout.h`,
and how it's drawn, `TableDraw.h`, with `TableHero.cpp`,
`TableEnemies.cpp`, `TableFigures.cpp`, `TableEffects.cpp` and
`TableBlows.cpp` behind it, and
`Cards.h`, `Icons.h` and `Tips.h`.

## Its Files

- `BlowKinds.cpp`: which kind of blow each card and move strikes.
- `BlowShapes.cpp`: how each kind of blow is drawn, and its mark.
- `Blows.h`: the kinds of blow.
- `CMakeLists.txt`: the card table's files, in the screen part's library.
- `CardTable.cpp`: following the fight, and playing out its events.
- `CardTable.h`: the card table.
- `CardTableInput.cpp`: the mouse, a finger and Ctrl+Z.
- `Cards.cpp`: drawing a card and a pile.
- `Cards.h`: how the table draws a card, and a pile looked through.
- `Icons.cpp`: drawing the icons.
- `Icons.h`: the table's icons.
- `Playback.cpp`: playing out a choice's events, beat by beat.
- `Playback.h`: the playing out of what a choice did.
- `Shown.cpp`: the fight as shown, event by event.
- `Shown.h`: the fight as the table shows it.
- `TableBlows.cpp`: the caver, and the blows that cross the table.
- `TableDraw.h`: how the table draws each of its pieces.
- `TableEffects.cpp`: the numbers that float up, and the banners.
- `TableEnemies.cpp`: drawing the enemies' panels and next moves.
- `TableFigures.cpp`: the enemies' figures, and how they move.
- `TableHero.cpp`: drawing the caver's side.
- `TableLayout.cpp`: where the enemies, cards and statuses go.
- `TableLayout.h`: where everything on the table goes.
- `Timings.h`: every timing of the table.
- `Tips.cpp`: what each tip says, and how it's drawn.
- `Tips.h`: what pointing at something explains.
