# Wickstand: The Design

Wickstand is a survivors-like for one player. A lone caver holds out for ten minutes in a dark cave chamber, while the creatures that live there close in. You only steer: the pick swings by itself at whatever comes near. The creatures leave sparks when they die, and the sparks buy upgrades, chosen from three at each new level. At the heart of it is the lamp. Its light is all you can see by, and the creatures hate it. It shrinks as the oil runs low, so the dark closes in as the minutes pass. Wickstand shares a cave with Wickdown, our deckbuilder, so it shares Wickdown's time too: about a century ago, when cavers went down with rope, brass and a lamp that burned oil. It also shares two of Wickdown's creatures, the Pale Crawler and the Drip Bat. A run lasts ten minutes. The game is for Windows and the browser, and it's small enough for one person and a few AI instances to finish and ship.

This is the design that every part of the game is built from. It keeps what the prototype on the `prototype` branch proved, and it changes what didn't work. Every number here is a starting point, and the balance runs will tune it. Distances are in pixels of the view, which is 640 by 360 pixels. Speeds are in pixels a second, and times are in seconds, except for times in the run, which are written like 2:30.

## The Premise

The Pale Crawlers and Drip Bats nest in a great round chamber of the cave, and they swarm any light that comes into their dark. You're a caver who has come down into it with a lamp and a pick. In the end the creatures tire: hold out for ten minutes, and they draw back. Others came this way before you, and stayed. Two cavers of the lost expedition, whose chalk marks Wickdown follows, lie somewhere on the chamber floor beside their cold lamps.

The tone is eerie, not gory, as it is in Wickdown.

## A Run

- **The title.** The chamber, with the lamp turned low and a few Pale Crawlers circling at the edge of its light. Any key lights the lamp.
- **Lighting the lamp.** The flame flares up over 1.1 seconds, overshooting a little before it settles, and the clock starts. You can walk while it flares.
- **The ten minutes.** Crawlers come out of the dark from the start, more of them each minute. The first pair of Drip Bats comes at 0:45, and the first Elder Crawlers at 3:30. At 2:30, 5:00, 7:30 and 9:00, crawlers ring you from every side at once. The last ring begins the last minute, when the crawlers come faster still.
- **The end.** At 10:00 the dark draws back, and the run is won. If your health reaches 0 first, the caver falls and the lamp goes out.
- **The results.** Enter goes straight back in, to a new chamber, and Esc quits, where the game can.

The chamber is laid out afresh for each run, from the run's seed. It's a round cave about 2,100 pixels across, a little over three screens wide, and its wall wanders in and out. It holds 48 stalagmites, from 7 to 28 pixels in radius, which block the way and throw shadows. None stands within 120 pixels of the middle, where you start. The floor is scattered with pebbles, cracks, rubble, puddles, glowing fungus and bones, and fallen rock lies heaped at the foot of the wall. The two lost cavers lie between 260 and 760 pixels from the middle.

## The Caver

- **Health:** 50, the same as Wickdown's caver.
- **Walking:** 68 pixels a second, in any direction. The caver picks up speed and slows down quickly, but not at once, and faces the way it's walking.
- **Size:** 6 pixels from the middle to the edge.
- **Being hurt:** a creature that touches you takes its damage off your health and knocks you back. For 0.8 seconds after that, nothing else can hurt you, and the caver blinks white.
- **Healing:** where a creature dies, a glowcap mushroom sometimes grows: 1.5% of the time when you're at full health, rising to 5.5% as your health runs out. Walking over one heals 12. It glows teal, and it withers after 50 seconds. Some upgrades heal too.

**The pick** swings by itself. When it's ready and a creature is within reach, it swings at the nearest one. When nothing is within reach, it waits, ready. It starts like this:

| Swings every | Reach | Arc | Damage |
|---|---|---|---|
| 1.05 seconds | 32 pixels | 120 degrees | 12 |

A swing hits every creature within reach whose body is inside the arc, and anything within 3 pixels of touching the caver, whichever way it is. Each hit knocks the creature back. A swing takes 0.16 seconds to sweep through, with a bright trail behind it, and each one sweeps the other way from the last.

A faint arc around the caver shows where the next swing will go: an edge at the pick's reach, as wide as its arc, aimed at the nearest creature within reach, as the pick aims, or the way the caver faces when none is, and turning quickly, never jumping. It reaches farther with Long Haft and widens with Wide Swing, to a full circle, and Backswing adds its twin behind, where that next swing's Backswing will follow: two thirds of a circle at first, and round with a level of Wide Swing. It doesn't show a Backswing already waiting from the last swing, which goes behind where that swing went, even if the creature it swung at has moved since. It's faint enough never to hide what's beneath it.

## The Lamp and Its Light

The lamp is on the front of the caver's helmet, and its light is a circle around the caver.

- **It shrinks** as the oil runs low. Its reach starts at 150 pixels and falls steadily to 48 at 10:00. The flame flickers a little at first, and more as the oil runs low.
- **You see only what it lights.** Beyond it, the dark is nearly black, and creatures show only as their eyes, out to 1.7 times the light's reach plus 36 pixels. What lies in a stalagmite's shadow is in the dark too.
- **The creatures hate it.** Crawlers hurry through the dark at 1.35 times their speed, and creep at 0.8 times it in the light. Drip Bats keep just outside the light until they swoop.
- **New creatures come from just beyond its edge,** so a bigger light holds them farther off.
- **It changes as you play.** It flares 40 pixels wider when you go up a level, fading over about a second. It dips by up to 6% when you're hit. The Bright Lamp upgrade makes it reach 20 pixels farther for each level.
- **The lost cavers' lamps** still hold a little oil. Walk up to one of the lost cavers, and you take it: your light reaches 20 pixels farther for the rest of the run, and a banner says "Someone else's lamp. You take its oil." Their brass lamps glint in the dark, as eyes do, so you can find them.
- **The heart of the light** is its inner half. The Hot Wick upgrade burns creatures there.
- **At the edges of a run:** on the title, the lamp is turned down to 46 pixels. When the caver falls, the lamp rolls away and goes out over 2.6 seconds. When the run is won, the light swells 90 pixels wider over 2 seconds.

## The Creatures

Each creature's numbers are set when it comes out of the dark, from the minutes played so far. "+2 a minute" means 2 more for each minute of the run, so at 1:30 it's 3 more. Every creature comes out of the dark just beyond the edge of the light: a crawler 14 to 70 pixels past it, and a bat 40 to 120. Half the time, a caver on the move meets them coming the other way, so running off into the dark is no escape. A creature left more than 240 pixels beyond the light's edge comes back out of the dark near you, a few at a time. No more than 300 creatures are out at once.

| | Pale Crawler | Elder Crawler | Drip Bat |
|---|---|---|---|
| First comes | 0:00 | 3:30 | 0:45, in pairs |
| Size, from the middle to the edge | 5 | 8.5 | 4 |
| Health | 9, +2 a minute | 4.5 times a crawler's | 6, +1 a minute |
| Speed | 30, +1.4 a minute | 0.7 times a crawler's | 60, +2 a minute; swoops at 180, +5 a minute |
| Damage | 4, +0.3 a minute | 1.3 times a crawler's | 5, +0.3 a minute, only when it swoops |
| Knocked back by a hit | 120 | 45 | 160 |
| Sparks | 1 | 5 | 1 |

"Knocked back" is the speed of the shove a hit gives, which dies away in a fraction of a second.

### The Pale Crawler

The Pale Crawler is the swarm. It comes straight for you, turning aside around stalagmites, hurrying through the dark and creeping once it's in your light. Each one is a little faster or slower than the next, from 0.9 to 1.12 times its speed. Crawlers crowd around you instead of climbing over each other, so a crowd becomes a wall to keep out of. A crawler that touches you bites. The answer to crawlers is to keep moving, and to draw them into your swing a few at a time.

They come out at 0.8 + 0.34m + 0.022m² a second, where m is the minutes played. That's 0.8 a second at the start, 3 at 5:00 and 6.4 by 10:00.

**The rings.** At 2:30, 5:00, 7:30 and 9:00, crawlers come out all around you at once, just beyond the light: 10 of them, then 16, 22 and 28. They wait for 1.6 to 2 seconds, a ring of eyes in the dark, and then rush in together. The ground rumbles, the view shakes and a banner says "They come from every side", or "The last minute" for the last ring. From 9:00, crawlers come out a quarter faster.

### The Elder Crawler

The Elder Crawler is an old Pale Crawler, grown huge and mottled with age. It's slow, tough and hits harder. It barely flinches when it's hit, and it shoulders smaller crawlers aside. When it dies, it drops a big spark worth 5. Elders appear from 3:30. Their share of the crawlers rises evenly to 8%, about 1 in 12, by 7:30.

### The Drip Bat

The Drip Bat is the one to watch. It doesn't come straight at you. It circles at the edge of your light, and it swoops in when its turn comes. The swoop is the only way it can hurt you.

- **Circling:** a bat stays 10 to 40 pixels beyond the light's edge, but never more than 160 from you, so it's always on the screen. It weaves in and out, and it flies over the stalagmites. Drops of water fall from it every 1.5 to 4 seconds and ripple where they land.
- **The tell:** when a bat's turn comes, it stops in the air for 0.6 seconds, beating its wings hard. Its eyes flare red, a wide white ring closes in on it from 48 pixels across to 12, blinking on four times, and it squeaks every time.
- **The swoop:** then it swoops in a straight line, through the spot where you stood as it began, and on for 20 pixels past it. If it touches you on the way, it hits you. A swoop that reaches the chamber wall ends there.
- **Spent:** after a swoop, whether it hit or missed, the bat flutters low and slow, at 15 pixels a second, for 1 second. Step in, and your pick can take it. Then it climbs back to the edge of the light.
- **Only the swoop hurts.** A bat that brushes you at any other time does no harm.
- **Bats take turns.** Only one bat is in its tell or its swoop at a time. Each one circles for 2 to 4 seconds between its own swoops.
- **Pairs:** Drip Bats come in pairs, as they do in Wickdown. When one dies, the other shrieks and takes the next turn, without waiting.
- **How many:** no more than 2 are out at once at first, then 4 from 3:00, 6 from 6:00 and 8 from 8:00. A new pair comes whenever there's room for one, but never sooner than 15 seconds after the last pair.
- **The first pair** of each run comes with a banner: "Drip Bats. Step aside when one hangs still."

So the answer to a bat is to step aside as it swoops, and then step in. Several upgrades help, each in its own way. A quicker pick catches more bats while they're spent. A brighter lamp keeps them farther off, so each swoop takes longer to arrive. Lighter boots get you clear sooner.

## Sparks and Upgrades

### Sparks

- **Every kill drops a spark** where the creature fell, flung a little way. A crawler or a bat drops 1 spark, and an elder drops a big one worth 5. Sparks glow amber on the floor.
- **Gathering:** a spark within 30 pixels of you flies to you, faster and faster, and it's gathered when it reaches you. The Lodestone upgrade draws sparks from farther away.
- **Going out:** a spark that isn't gathered sputters for 6 seconds and goes out, 45 seconds after it fell. When the run is won, every spark that's left flies to you.
- **The chime:** each spark rings a small bell. Sparks gathered within 0.9 seconds of each other climb a scale, up to 13 steps.
- **Levels:** gathered sparks fill the spark bar, and a full bar is a new level. Going from level L to the next takes 5 + 3(L − 1) + (L − 1)²/4 sparks, rounded down. That's 5, 8, 12, 16, 21, 26, 32 and so on. In the prototype, a bot that fought sensibly reached about level 13. So a run takes only about a quarter of the 42 upgrade levels there are, and each choice matters.

### Upgrades

Each new level holds the run still and offers three upgrade cards. You take one.

- **The offer:** three different upgrades, drawn at random, never one already at its most levels. An upgrade with a higher "How often" number in the table below comes up more: one marked 3 comes up three times as often as one marked 1. If fewer than three upgrades are left, Field Dressing fills the gap. While your health is below 35%, the third card is always Field Dressing.
- **Choosing:** for 0.4 seconds after the cards appear, they ignore presses, so a key still held from the run can't choose one by mistake. If you went up more than one level at once, a new offer follows each choice. When the run goes on, nothing can hurt you for 0.5 seconds.
- **Upgrades last for the run.** Every run starts with none.

| Upgrade | Each level | Most levels | How often |
|---|---|---|---|
| Quick Hands | The time between swings is multiplied by 0.85 | 5 | 3 |
| Heavy Pick | Swings deal 3.6 more damage, 30% of the starting 12 | 5 | 3 |
| Bright Lamp | The light reaches 20 pixels farther | 5 | 3 |
| Wide Swing | The arc is 120 degrees wider, making a full circle at level 2 | 2 | 2 |
| Long Haft | The pick reaches 4.8 pixels farther, 15% of the starting 32 | 4 | 2 |
| Light Boots | You walk 6.8 pixels a second faster, 10% of the starting 68 | 4 | 2 |
| Stout Heart | Your health can go 10 higher, and you heal 10 now | 5 | 2 |
| Lodestone | Sparks fly to you from 15 pixels farther, half the starting 30 | 4 | 2 |
| Hot Wick | Creatures in the heart of the light lose 5 health a second | 4 | 2 |
| Backswing | Each swing is followed, 0.16 seconds later, by one behind you | 1 | 1 |
| Second Wind | You heal 1 health every 4 seconds | 3 | 2 |
| Field Dressing | You heal 20 now | Any number | Only as a stand-in |

Each card says what its upgrade does in one short sentence, such as "Your pick swings 15% more often." Beneath that, it names the number the upgrade changes and shows what it is now and what it will be if you take the card, worked out from the levels you already have, such as "Damage a swing" and "12 > 15.6" on the first Heavy Pick.

## Winning and Losing

- **Losing:** when your health reaches 0, the caver falls. The helmet rolls a step away, and its lamp gutters out over 2.6 seconds. In the dark, the crawlers close in and wait, and the bats circle overhead. The results begin "The dark takes you."
- **Winning:** at 10:00, a banner says "The dark draws back." The light swells, and every creature flees into the dark and is gone. The sparks left on the floor fly to you. The results begin "Your wick still burns."
- **The results** come 3.4 seconds after a fall, or 4.5 seconds after a win, though a press after the first second skips ahead. Under the heading comes how long you lasted, such as "You lasted 4:07.", or "You held the dark back for ten minutes." Then comes the tally: the Pale Crawlers, Elder Crawlers and Drip Bats you felled, the sparks you gathered and the level you reached. Elders show only once one has fallen. Last come your best time, or "A new best!", how many runs you've won and the upgrades you took, with their levels, as beneath the cards. As the results come, the view drifts up, so that the caver lies below every line of them: after a fall, ringed by eyes in the dark, and after a win, in its swollen light, as the prototype had it.
- **Kept between sessions:** your best time, how many runs you've won and whether the sound is off. Nothing else carries over from one run to the next.

## The Screen

**The view** is 640 by 360 pixels of pixel art. It's scaled up to fill as much of the window as it can, in whole steps where it can, such as twice the size in a 1280 by 720 window. Black bars at the edges keep its shape. The window can be resized to any size, or fill the screen, and the view fits it again as its size changes. In a window smaller than 640 by 360, it shrinks to fit. Every picture is drawn by code as the game starts, so there are no image files. The font is a pixel font of capitals, 7 pixels tall, with a dark edge so that it reads over anything.

**The light makes the look.** The dark is nearly black, with a cold tint. The lamplight is warm and fades softly at its edge, and stalagmites throw shadows away from it. Eyes shine at the edge of the light, red for crawlers and amber for bats. They blink now and then, each creature in its own time. Things that glow show up in the dark by themselves: the flame, sparks, glowcaps, the fungus, embers from Hot Wick and the bright sweep of the pick. Dust hangs in the lamplight. Footprints, stains and the ripples of drips fade on the floor.

**Who's who.** The caver is seen from above. It wears a red suit, a pack and a brass helmet with the lamp at the front. Between swings, the pick rests over its shoulder. Pale Crawlers are pale and segmented, with six legs that scuttle in turn and two red eyes, and each is a little lighter or darker, warmer or cooler than the next, so that the swarm reads as many creatures, not one mass. Elders are bigger, grayer and mottled. Drip Bats are dark, and they fly above their own shadows on beating wings.

**While you play,** the top of the view shows:

- At the left, your health, with a heart, a red bar and a count such as "30/50". Health you've just lost trails pale behind the bar for a moment.
- Below that, the sparks toward the next level, with a spark, a gold bar and the level, such as "LV 3".
- In the middle, the time played, at twice the size. It turns gold in the last minute, and a thin line beneath it fills over the ten minutes.
- At the right, a skull and the number of creatures felled.

Banners across the middle of the view mark the run's moments. Short notes at the foot answer keys, such as "Sound off". The edges of the view flush red when you're hit, and pulse red while your health is below 30%. The view shakes a little with each hit of the pick, and more when you're hurt, at each ring and when you fall.

**The title** shows the dark chamber and its circling crawlers. Over them come the name, "Ten minutes in the dark", your best time and how many runs you've won, and "Press any key to light your lamp", with three short lines on how to play.

**The cards.** The run dims, with "Level up" and "Choose one" above, and the three cards rise into place one after another. Each card shows its key (1, 2 or 3), the upgrade's icon, its name and what it does, and the number it changes, now and once taken, such as a swing's damage going "12 > 15.6". It also shows a pip for each level, gold for the levels taken and flashing for the next one, and "New" if you haven't taken it yet. The card you're on lifts a little and is edged in gold. Beneath the cards come the upgrades you've taken so far, with their levels, as on the pause screen, and a line beneath them says how to choose.

**The pause screen** says how to go on, start again or quit, and shows the upgrades you've taken so far, with their levels.

## The Sound

Every sound is made by code from waves and noise, so there are no sound files. Everything echoes, as it would in a cave, some sounds more than others: a drip rings on, while the pick's whoosh only just echoes. Each sound comes from the left or the right, depending on where it happens, and it's fully on one side when it's 260 pixels away. No more than three of one sound start together, and no more than 48 sounds play at once. The prototype's recipes, in `src/audio.cpp` on the `prototype` branch, are the ones to start from. The pick's whoosh should stay exactly as it is there.

| Moment | Sound |
|---|---|
| The pick swings | A whoosh: noise swept down from 2,600 to 600 Hz in 0.17 seconds, a little higher or lower each time |
| A swing hits | A low thud and a crack, louder when it hits more |
| A crawler dies | A wet squelch, deeper for an elder |
| A bat hangs still | A high squeak |
| A bat dies | A shriek, and a longer one from its mate |
| A spark is gathered | A small bell, climbing a scale as sparks come quickly |
| A new level | A rising chord with a shimmer |
| Moving between cards, and taking one | A soft tick, and three bright notes |
| You're hurt | A heavy thump |
| A glowcap heals you | A rising tone |
| Hot Wick scorches | A sizzle |
| A ring of crawlers | A rumble in the earth |
| The lamp is lit | A strike and a soft whoomp |
| You take a lost caver's oil | The soft whoomp |
| Your health is below 30% | A heartbeat, faster as your health drops |
| The fall | A sinking tone, and the flame guttering out |
| The win | A warm, slow chord |
| Pausing, and going on | A falling blip, and a higher one |

Under it all, water drips somewhere in the dark every 1 to 4 seconds. The cave's air moves in a low drone that swells and fades, a little different in each ear. The lamp hisses quietly, and it sputters more as the oil runs low. There's no music.

## Controls

| | Keyboard and mouse | Gamepad |
|---|---|---|
| Walk | WASD or the arrow keys | The left stick or the D-pad |
| Choose an upgrade | 1, 2 or 3; or Left and Right, then Enter or Space; or click a card | D-pad left and right, then A |
| Pause | Esc or P | Start |
| On the pause screen | Enter or P goes on, R starts again and Esc quits | A or Start goes on, Y starts again and Back quits |
| Turn the sound off or on | M | |
| Fill the screen | F11 or Alt+Enter | |

The pick needs no key. The run pauses itself when the window loses focus or goes out of sight, as a browser's page does when its tab is hidden, or when the gamepad is unplugged. In the browser, nothing quits, since closing the tab does that, so the screens leave out their quit lines. Filling the screen there uses the browser's full screen, and the view fills the page. The browser lets the sound start only after the first key or button is pressed, so there the title says "Press any key to hear the cave" until one is, and that first press starts the sound and does nothing more. Then the title says "Press any key to light your lamp", as it does on Windows. Wickstand is played with a keyboard or a gamepad, and a mouse for the cards. Touch is out of scope.

## What the Balance Runs Aim For

The balance runs play the game with a bot and tune the numbers above until these hold:

- A bot that walks sensibly, fights and takes upgrades at random wins about half its runs, 4 to 6 in 10. In the prototype, a bot like this won about half.
- A bot that stands still falls within 3 minutes: within 3 minutes on average, and at least 9 runs in 10 by then. In the prototype, it fell after about 2.5. Over seeds 1 to 500, with the lamp ending at 48, it fell at 1:56 on average, and 463 runs of 500, 92.6%, by three minutes, so the aim is met (decision 33).
- Drip Bats deal a quarter to a third of the damage a person takes, measured from the records of John's own runs. No bot can measure it: one that reacts in time steps out of nearly every swoop, and one that stands still is hit by most, so a bot's share says only how well it dodges. In the prototype, they dealt more than half of it.
- No upgrade is a trap or a must. A bot that takes one upgrade whenever it's offered wins at least 3 runs in 10, and no more than 8.
- Every swoop can be dodged. A caver who is walking across a swoop's path when it begins is always clear of it.

## Left Out on Purpose

- **One chamber,** laid out afresh for each run, and no other places, maps or stages.
- **Two creatures:** the Pale Crawler (with its elders) and the Drip Bat. There are no others from Wickdown's cave, and there's no boss.
- **One weapon,** the pick, and nothing else to carry or find apart from the lost cavers' oil.
- **One caver,** with no others to choose from.
- **No unlocks or progress between runs:** every run starts the same.
- **No endless mode:** a run ends at ten minutes.
- **No music.**
- **No phones or touch:** the browser version is for computers, played with a keyboard or a gamepad, since a phone would show the 7-pixel text too small to read. Nothing is designed for touch.
- **No settings screen:** beyond M for the sound and F11 for the full screen, there are no settings for volume, keys or difficulty.
- **No saving a run part-way, no online scores and no multiplayer.**

Each one would make the game bigger than it needs to be, and each could come after it ships.
