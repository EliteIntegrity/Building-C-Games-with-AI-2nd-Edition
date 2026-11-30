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
art orders painted it, and from the look survey's Job 2 the caver stands on
it free, in `CAVER_BOX`, 162 tall, as the first build's did, and each enemy
in one row with it, in a square at a size of its own, from the table of
creatures' sizes in `CreatureSizes.cpp`, as the first build's were. The cave, the caver and the
enemies are drawn before the lamplight, and every number, word and card
after it, so the lamp never darkens them. The figures' moves are in
`TableFigures.cpp`: from playtest 7, an enemy rises where it stands as it
makes its move, by `RISE`, and leans toward the caver only as its blow
crosses the table, so a move that isn't a blow never looks like one. A card's picture is on top of
the card, at its shape, with its cost, its kind and its name over its
edges; a card too small for one, as the card played at an enemy is, has
none. From the owner's twelfth playtest, every card's picture at the
hand's size is one size, 105 units tall, as wide as the card, whatever its
words, as `tests/screen/run/PaintingSizeTests.cpp` checks; a mend's pair's
smaller cards, where no page of three rows holds a picture as wide as the
card with the wordiest card's words under it, are as they were, a question
for the owner, as `docs/DECISIONS.md` says. A pile looked through with
more cards than the hand's size holds shows them small, in
`PileView.cpp`, as the deck picker's small cards are: each its name and as
many lines of its words as fit, so none runs out of its card. Each hit whose attacker isn't its target is a blow, which crosses the
table from the attacker to the target in the `BLOW` before its beat, in
`TableBlows.cpp`, so it changes no beat's time; a Bleed isn't one. It
leaves and lands at the caver's chest, and from the look survey's seams,
at the middle of what's painted of a creature, as its grit is thrown from,
so a flat creature's blow lands on its body, not by its name.
From playtest 4, each blow is drawn as the kind it is, in `Blows.h`: the
card's or the move's id says which, in `BlowKinds.cpp`, as a Pick Swing
swings and a Bite bites, and `BlowShapes.cpp` draws each kind with the
canvas's lines, and the mark it leaves for `IMPACT` once it lands. Blows are
drawn over the words and the hand, so the card played at an enemy, which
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
in `screen/Buttons.h`, lit while the pointer is on one. From the look
survey's Job 6, a run has no Undo, where every play stands, as the owner
decided, so a press where it would be lands on the table, as drawn; in
practice and the dev screen's fights it stays, its reason in the middle of
`UNDO_REASON`, under the bar, on a plate, from the look survey's seams in
the screen's middle, under the lamp, where the help lines are centred too,
so they line up. Each card's name banner is in its
kind's leather, oxblood for an attack, slate blue for a skill and olive for
Gear, as the first build's were, by `cardBanner()` in `Cards.h`, which
from the look survey's seams the reward's and the trader's cards are drawn
with too, and the draw pile and the discard pile are stacks of card backs,
up to three, or an empty slot, with the book's large count on a plate over
the top one, and from the look survey's seams each back's diamond under
the row its pile's name is in, so "Draw" never crosses it. The health bars are red, as the first
build's are, a deep red the words read on, and the damage to come a darker
red still, and a risen card's `LIFT` keeps it under every health bar on the
floor. On a fight's first turn, while no card is picked up, two help lines
under the bar, in `TableHelp.cpp`, say how to play a card and what's over
each enemy, each on a plate, under Undo's reason, and each only where it
covers no enemy's next move or name; while a card picked up is aimed, a
line over the lit target's next move says what it will do to whom, in the
card's own words. A lost fight dims the table as its FightLost beat comes,
and shows a framed "You lost", with the button that leaves the fight in
`END_BUTTON`, where a press finds it, and End Turn's place no longer does.
From the owner's eleventh playtest, a won fight ends the same way, as its
FightWon beat comes, in the same frame and place, with "You won" for its
heading, where a banner across the creatures said "You've won!" before.
From his twelfth, the box's middle is the screen's, over the cave, where
it was low in the middle, over the hand: it looks tidy there, and the
final hand stays in sight below it.
Each box is as big as its heading and button need, by `endBox()` in
`TableLayout.cpp`, `END_MARGIN` from the heading's letters and the button
all round and between them, so "You lost" has a wider box than "You won",
whose button is wider than its words; a press in it finds only its button,
where `drawEnd()`, in `TableHelp.cpp`, last drew it.
The lamp's note as the Light changes slides out from the lamp along the
bar, rather than rising past the screen's top edge, and an enemy's numbers
start over its figure, from the look survey's Job 2 at the top of what's
painted of it, under its name and its next move's plate, and sink as they
fade, so they never cover its name, as rising from its health bar did, nor
its next move.

From the look survey's Job 2, the scene keeps its room, as the first
build's did: the caver has no panel, and the enemies none. Up to five
enemies, and more, stand in one row on the floor, each in a place of its
own from `enemyBoxes()`, `ENEMY_WIDTH` wide at the most, in the middle of
the region, and each at its own size, as `CreatureSizes.cpp` has it: a Drip
Bat small, the Swarm Mother larger than the caver, and The Unlit the
largest. The Drip Bat and the Wick Moth fly, `FLIGHT` above the floor.
When two side by side would come nearer than `FIGURE_GAP`, the row is
crowded, and every second one, from the second, stands further back,
`BACK_RISE` higher and `BACK_SCALE` as big, and is drawn first, so none
hides another; if even then two would, all are drawn smaller alike, by
`stances()`. Over each creature is its name, the names of a row level over
its tallest creature, with room under them for an "Arrived" tab, and over
its name, its next move, on a plate the bubble is drawn in, its tail down
toward the name. Under its feet is what's true of it now, as the caver's
is: its health as a bar, "X / Y health", and under that, its Guard, "Guard
0" dimmed when it has none, and the chips of its statuses that fit in that
row, each a swatch in its color and its name and points, as in "Bleed 3",
the rest stood for by one chip saying how many, as in "+2", whose tip
explains each of them. So the Guard it will gain, over its head, is never
taken for the Guard it has, under its feet, as `docs/DECISIONS.md` says.
The caver's Stamina, finds and Gear in play are in a slim block at the top
left, `HERO_AREA`, with no more behind them than they need, and under its
feet are its health, Guard and statuses, as an enemy's are; on its health
bar, from the first build, the health the enemies' attacks shown would take
as its turn ends is marked in damage's color, past its Guard, with its
Bleed, by `damageShown()` in `TableHero.cpp`, and none where no attack's
number shows, with a pale line where it would end; and from the owner's
eleventh playtest, wherever that line comes within a unit of the bar's
words, they're edged all round in a dark, a unit out, over it, so each
letter stands apart from it and they read whole. End Turn and Undo are in the corner right of the hand, over
the discard pile, clear of the enemies' feet and of the fan, at rest or
risen; the reason Undo can't be used is across the middle under the bar,
and the cards used up are under the draw pile. Only the living have
places on the table, and a dead one only while it falls, as `onTable()`
in `Shown.h` says, so once its fall is done the rest share the row again,
even while later beats are still to come. From Part 5's review, every
enemy is drawn, aimed at and pointed at where one layout puts it at that
time, `enemyPartsNow()`: a click, a drop and the enemy lit as a card is
aimed land on the enemy whose place, as drawn, holds the point, its column
and its figure's square, by `enemyAt()`, the one drawn last where two do,
as the table was when it last took the fight in. From the look survey's
Job 3, its next move is in a bubble, as the first build's was: rounded,
from playtest 7 edged in chalk dashes, with a tail down toward the
creature's name, and captioned "Next move"; while the enemy makes the
move, from its beat until another enemy's or the caver's turn, it's
captioned "Now" instead, and edged whole in its kind's color; and once
the enemy has moved, it says "Done", with no bubble. The intention says
its kind in words, as "Attack 6", in its kind's color, with an icon beside
the words, never in place of them, each filled, never in lines: a blade,
a star for a Trick, and for a Guard move a shield with a plus on it, never
the shield of lines of the Guard it has now; in the Dark, "Hidden", with a
ring and a question mark beside it; and for an enemy that won't act,
"Won't act", beside a pause, whatever the Light. In a row of five, where
nine characters of words leave no room beside them, the icon goes beside
the caption. Where the lamp shows a move in full, its intention names it,
and under the number come the move's name, from the catalog, in its kind's
color, and the number's parts, in Tiny text, as a line of spans, as in
"Swoop 3 + Might 2", each part after the first in its status's color or
brass, every line in the bubble's middle. The bubble's box, its tail too,
is sized by `layOutPlate()` in `TableLayout.cpp`, and nothing it draws
leaves it. A
Trick, which has no number, shows only its name. An attack whose hit lands
more than once says so under them, as in "hits twice". From Part 5's
review, `enemyParts()` lays out the plate and what's under the feet
together, without a canvas, as the chips are, each Tiny character
`CHIP_CHARACTER` wide, so the plate's tip covers the plate just as it's
drawn: each part stays whole on a line where it fits, and one too long for
a line wraps at its spaces; the plate is as wide as the widest of what it
says, but no wider than its place, and holds the lines of the parts there's
room for under the bar, each part whole or not at all, since the
intention's tip says the rest. With a card that
needs a target picked up, each enemy it can be played at is edged in
brass, and from playtest 7, the one it's aimed at, where the pointer is or
the card is dragged, which it would hit, is lit all round in the lamp's
color, and washed with it, over the creature as it's drawn. Pointing at
anything, or a long press on it, shows its tip, since a finger can't hover.
From Chapter 23, the long press is the contract's,
`Pointed::LONG_PRESS_TIME`, as `LONG_PRESS` in `Timings.h` says, and the
game calls the table's `leave()` when the pointer goes, which puts away
any tip, a long press's among them, until the pointer moves or presses
again, and ends no press.

From the look survey's seams, the pieces the look's later jobs change are
in files of their own, so no two of those jobs touch one file. An enemy's
next move is drawn by `drawNextMove()`, in `TableBubble.cpp`, in the box
the layout puts it in, a `BubbleBox`: its plate, and where its caption, its
words and the lines of its parts go inside it, which `TableEnemies.cpp`
fills from the enemy's parts, as `enemyParts()` laid them out; what it says
is `nextMoveOf()`, which the layout makes room for. The lamp is drawn by
`drawLamp()`, in `TableLamp.cpp`, in the box the bar gives it,
`LIGHT_AREA`. The piles and the buttons are in `TablePiles.cpp`, the log's
button too, with `drawTableButton()`, which the bar calls. And the cave's
life, `Ambience` in `TableAmbience.h`, moves on each time the table takes
the fight in, in `update()`, and is drawn over the figures, under the
lamplight.

From the look survey's Job 5, the cave moves, as the first build's did:
dust drifts in the lamplight, about three specks for each point of Light,
so none in the Dark; a drop falls from the roof every 0.9 to 2.2 seconds
and splashes on the floor; grit trickles down from the roof every 2.5 to 6
seconds, a pebble with some of it; and embers rise from the caver's cap
lamp, 0.7 a second for each point of Light, none once the caver has fallen.
As a blow lands, grit is thrown off the side it strikes, back toward
whoever struck it, out from under the card played at an enemy, and falls to
the floor, with a puff of dust, kicked up at the caver's feet too when the
blow is at the caver; a creature that dies crumbles into crumbs over its
shape, with grit at its feet; and a blow of the caver's steel, a pick's,
a hammer's or a blade's, or a charge, strikes sparks, which `drawSparks()`
draws with its mark in `BlowShapes.cpp`, over everything, so the card
played at an enemy never hides them. From the look survey's seams, as in
the first build, only the caver's tools strike sparks, as the blow's path
says, so an enemy's blow throws grit and dust but none; and the embers and
the sparks' glows add their light, through the canvas's `addGlow()`, so
they glow against the lit wall by the lamp, while the rest of the cave's
life blends, as every color does. The first build's three dark scratches at every blow, a
mark nothing explained, are left out. Each speck is one call, a glow, a
square or a streak, and there are never more than `MOST_SPECKS`, 150, at
once: the busiest frame its tests found, the Bright at 10 and a Blasting
Charge felling four Drip Bats beside the Swarm Mother, drew 71, and a
blow's sparks take two calls each, 20 for a Blasting Charge's ten. Its time
is the scene's, so the same time again changes nothing, a jump makes
nothing that would already be over, and going back starts it again from
then. Each speck's numbers come from dice of its own, keyed by the seed,
what made it and when, never the rules', so nothing in a fight or a run
changes, it lives the same however often it's moved on, and a test can fix
its seed. `TableAmbience.cpp` says what comes and when, and where each
speck is at a time; `TableAmbienceDraw.cpp`, its dice, what a blow throws
and a death crumbles into, and how each speck is drawn.

From the look survey's Job 4, the lamp is one plate, as the first build's
is: a lamp whose flame brightens with the Light, from ash at 0 to a bright
gold at 10, as `flameColor()` says, and glows more; its Light in words;
and ten pips, grouped where the Bright begins, the Dim's lit in a darker
gold. Its flame and pips flicker as the Light changes, with the
lamplight, as `lightAt()` says, while its words say the Light shown. The
Dim and the Dark read at a glance, as the first build's do. The lamplight,
in `screen/draw/Lamplight.cpp`, lights the Bright as it always has, but
darkens the whole screen a step where the Dim begins, and again where the
Dark does, near the first build's; and the caver and every creature
darken with the Light, through the canvas's tinted picture, in
`figureTint()`'s gray: gently in the Bright, a step darker where the Dim
begins, and nearly black, a silhouette, in the Dark, flickering as the
lamplight does. The cave is darkened by the lamplight alone. And as the
first build's is, the scene's top and bottom are shaded, the same at every
Light: see-through black under the bar, fading to nothing above the
creatures, and from the floor to the screen's edge, deepening toward it, in
bands, which `drawShade()`, in `TableLamp.h`, draws, from the look survey's
seams called by the table's `draw()` right after the lamplight and before
the bar, so it's over the figures and under every word, and what's written
there reads over the brightest cave.

From Chapter 28, it tells a player what `docs/WORDS.md` says, in the words
part's, `src/words`: every tip is its words, an intention's said with the
Field Journal the game hands the table with `keepJournal()`, so a move the
journal has seen says what it does. The lamp says its Light alone, as in
"Light 6", with the three bands' labels under it and its pips, the Dark's
under the words and the others each under its own pips, the one the Light
is in lit; and
once a LightChanged's beat comes, what changed the Light, and why, shows
below the lamp, as a tip does, until the next one's beat comes or the
playing out ends, as the owner decided, so there's time to read it.

From Chapter 30, as `docs/SHIP.md` says, the first turn's help lines and
the aim line are the words part's, `words::playHelp()`,
`words::nextMoveHelp()` and `words::aimWords()`, which `TableHelp.cpp`
draws, saying nothing of its own. The table plays at the pace the settings
keep, as `CardTable::setPace()` is told: each choice's events are played
out at `pacePercent()` of the times in `Timings.h`, by `atPace()` and
`timingOf()` with a percentage, so at the fast pace every beat's gap and
animation, a hit's shake, the lamp's flicker, a blow's crossing and its
mark, and a creature's fall each take half the time, beat for beat, with
the same cues in the same order. A `Beat` carries the pace it's played
at, and `Shown` the pace its dead fall at, so a choice already playing
out keeps its beats; `LONG_PRESS` and `LATE_CUE` aren't paced, nor is the
cave's life. The frame a fight's end is in is `drawFrame()`, in `Cards.h`,
which the title, the settings and the expedition log frame what they hold
with too, and from Part 6's look check, its fill can be see-through, as
the title's is, so its painting shows through.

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
with the creatures' sizes, `CreatureSizes.h`,
and how it's drawn, `TableDraw.h`, with `TableHero.cpp`,
`TableEnemies.cpp`, `TableFigures.cpp`, `TableEffects.cpp` and
`TableBlows.cpp` behind it, and from the look survey's seams,
`TableLamp.h`, `TableBubble.h`, `TablePiles.cpp` and `TableAmbience.h`,
and `Cards.h`, `Icons.h` and `Tips.h`.

## Its Files

- `BlowKinds.cpp`: which kind of blow each card and move strikes.
- `BlowShapes.cpp`: how each kind of blow is drawn, and its mark.
- `Blows.h`: the kinds of blow.
- `CMakeLists.txt`: the card table's files, in the screen part's library.
- `CardTable.cpp`: following the fight, and playing out its events.
- `CardTable.h`: the card table.
- `CardTableInput.cpp`: the mouse, a finger and Ctrl+Z.
- `Cards.cpp`: drawing a card, and the frame a fight's end is in.
- `Cards.h`: how the table draws a card, and a pile looked through,
  and from Chapter 30 the frame a fight's end is in.
- `CreatureSizes.cpp`: how big each creature is drawn, and how it stands
  in the row.
- `CreatureSizes.h`: how big each creature is drawn, and which ones fly.
- `Icons.cpp`: drawing the icons.
- `Icons.h`: the table's icons, the next move's among them.
- `PileView.cpp`: from playtest 12, drawing a pile looked through.
- `Playback.cpp`: playing out a choice's events, beat by beat.
- `Playback.h`: the playing out of what a choice did.
- `Shown.cpp`: the fight as shown, event by event.
- `Shown.h`: the fight as the table shows it.
- `TableAmbience.cpp`: the cave's life as time passes: what comes, and
  when, and where each speck is.
- `TableAmbience.h`: the cave's life, which moves while nothing else does.
- `TableAmbienceDraw.cpp`: the cave's life's specks: their dice, what blows
  and deaths throw, how each is drawn, and a blow's sparks.
- `TableBlows.cpp`: the caver, and the blows that cross the table.
- `TableBubble.cpp`: drawing an enemy's next move, in its bubble.
- `TableBubble.h`: an enemy's next move, in the box it goes in.
- `TableDraw.h`: how the table draws each of its pieces.
- `TableEffects.cpp`: the numbers that float up, and a turn's banner.
- `TableEnemies.cpp`: drawing what's written of the enemies, over their
  heads and under their feet, and where their next moves go.
- `TableFan.cpp`: where each card of the fanned hand rests, and how it's
  turned.
- `TableFigures.cpp`: the enemies' figures, and how they move.
- `TableHelp.cpp`: the first turn's help lines, the line beside the target
  a card is aimed at, and the box at a fight's end, won or lost.
- `TableHero.cpp`: drawing the caver's side: the bar, but for its lamp,
  the caver's block of words, and what's under its feet.
- `TableLamp.cpp`: drawing the lamp, in the box the bar gives it, how
  its Light darkens the scene, and the shade at its top and bottom.
- `TableLamp.h`: the lamp in the bar, its flame, pips and bands, and how its
  Light darkens the figures and shades the scene.
- `TableLayout.cpp`: where the enemies and statuses go, what's under each
  figure's feet, and the box at a fight's end.
- `TableLayout.h`: where everything on the table goes.
- `TablePiles.cpp`: drawing the piles, as stacks of card backs, and the
  buttons.
- `Timings.h`: every timing of the table, and from Chapter 30 at a
  pace.
- `Tips.cpp`: what each tip says, and how it's drawn.
- `Tips.h`: what pointing at something explains.
