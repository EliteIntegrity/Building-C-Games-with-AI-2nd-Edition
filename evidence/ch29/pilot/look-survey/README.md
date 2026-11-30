# The Look Survey: the First Build Beside the Book's Game

Wickdown's two builds, screen by screen, as a player sees them, with what each does better, how each of the first build's strengths would come across into the book's game, a plan for the builders, and the places in the book that describe the first build's look. Nothing was changed in either repository. The pictures were made on 29 November 2026 from scratch clones in the system's temporary folder:

- **The first build:** `C:\LCPPBBG\WITH AI\game`, `main`, f47f387.
- **The book's game:** `C:\LCPPBBG\WITH AI\pilot`, `pilot`, c694a9f.

Each picture is the game's own frame at 2560 by 1440, read before it was shown. In each pair, the first build is on the left and the book's game is on the right. The web pair is two phone-sized pages, each 2532 by 1170.

## The Pictures

Both builds play the same encounters, but their rules and data differ, so one seed gives two different runs. The fights were matched instead: the bot's runs in each build were scanned for the same enemies at the same Light, at the start of a turn, and each was cut there and carried on from the title. Where no run gave the same enemies in both, the nearest pair was taken. The table says which.

| Pair | What it shows | First build | Book's game |
|---|---|---|---|
| `01_title.png` | The title, with a run saved, 11 seconds after the start | Seed 22 after 27 choices, as in Chapter 1 | Seed 2 after 22: the first fight won and its card taken |
| `02_map.png` | The map early in a run, from Carry On | The same cut | The same cut |
| `03_table_one_enemy.png` | One enemy: the Pale Crawler, turn 1, Light 6 | Seed 102 after 1 | Seed 5 after 1 |
| `04_table_three_bright.png` | Three in the Bright: the Swarm Mother and the two Drip Bats she called, turn 4 | Seed 194 after 119, Light 6, as in Figure 1.1 | Seed 21 after 83, Light 7 |
| `05_table_five.png` | Five, the most a fight has: the Swarm Mother and four Drip Bats, turn 7, Light 9 | Seed 109 after 74 | Seed 45 after 68 |
| `06_table_dim.png` | The Dim, Light 2 | Seed 166 after 68: a Wick Moth and a Drip Bat, turn 2 | Seed 2 after 11: two Wick Moths, turn 3 |
| `07_table_dark.png` | The Dark, Light 0, turn 3 | Seed 42 after 191: The Unlit and a Wick Moth | Seed 39 after 54: two Wick Moths |
| `08_table_aimed.png` | A card picked up and aimed: `03`'s fight, Pick Swing clicked, the pointer over the Crawler | As `03` | As `03` |
| `09_table_hand_of_nine.png` | A hand of nine: `03`'s fight, with four cards given from the dev screen | Ambush, Ambush+, Barbed Hook and Barbed Hook+ | Barbed Hook, Barbed Hook+, Aimed Blow and Aimed Blow+ |
| `10_practice_turn1.png` | A practice fight against the Swarm Mother alone, turn 1, the starting deck | Try a Fight | Practice Fights |
| `11_practice_turn4.png` | The same fight after three End Turns: she has called her two bats, and it's the Dim | The same | The same |
| `12_reward.png` | The reward after the first fight | Seed 22 after 26 | Seed 2 after 21 |
| `13_camp.png` | A camp | Seed 22 after 189, level 12 | Seed 2 after 26, level 3 |
| `14_mend.png` | The camp's Mend a Card | The same | The same |
| `15_trader.png` | A trader | Seed 22 after 107, level 7 | Seed 2 after 23, level 2 |
| `16_discovery.png` | A discovery. No two runs met the same one | Seed 22 after 43: The Sump | Seed 2 after 55: A Journal Page |
| `17_journal.png` | The Field Journal from the title, taught only by `10` and `11`'s practice fight | Open on the Drip Bat | Open on the Swarm Mother |
| `18_settings.png` | The settings | The Settings screen | None yet. The book's game keeps its two volumes on the title, as here |
| `19a_fight_lost.png` | The run's last fight, lost | Seed 16 after 132, the bot's choices 133 to 145 clicked on the table, as Chapter 1's plan 07 did | Seed 2 after 132, End Turn clicked, at the boss |
| `19_run_end.png` | The run's end, after Continue | The same | The same |
| `20_web_phone.png` | The web build in Edge, headless and muted, as a phone held sideways, 844 by 390 at three times the pixels: a practice fight against two Drip Bats, turn 1 | Its release's web folder | Its web preset's page |

`tools` holds what made them: each build's scratch picture program, the plans, and the scripts. That's `tools\run.py`, `tools\seq.sh` and `tools\pair.py` for the plans and pairs, `tools\pscan.py` for scanning the book's game's runs, and `tools\web` for the phone pages. "How They Were Made" says more.

## What Matters Most

The card table is where the two builds part most, and three of the first build's strengths matter more than the rest:

1. **The scene keeps its room.** The first build has no side panel and no stacked plates. The caver stands free at the left, and every enemy, up to five, stands in one row on the cave floor at its own size, with a small bubble above it. In the book's game, a solid panel takes the left fifth, and the enemies' panels and plates take the top half. With four or five enemies, the creatures shrink to about 85 units and float at a box's corner. In `05`, the Swarm Mother is drawn smaller than the caver, and which picture belongs to which panel is a guess. This is the owner's "more zoomed out, and more readable" with several rows of enemies.
2. **The Dark looks dark.** In the first build, the caver and every creature darken with the Light, as well as the scene, so the Dim and the Dark read at a glance (`06`, `07`, `11`). In the book's game, only a mild lamplight closes in at the edges. Its creatures stay fully lit at Light 0, so the Dark looks much like the Bright.
3. **The cave moves.** In the first build, dust drifts in the lamplight (the specks in `03`, `04` and `08`), water drips from the roof and splashes, grit trickles down, embers rise from the cap lamp, and blows and deaths throw sparks, grit and crumbs. The book's game is still between blows.

The book's game does better in places the first build is weakest: text large enough to read, above all on a phone (`20`); words where the first build has bare marks; a hand whose cards can be read at rest; and the mend. The plan below brings the first build's scene, bubble, lamp, darkness and life across, and keeps the book's words and sizes.

## The Differences, Screen by Screen

Each difference says which build does it better, from a player's side. "First" is the first build, and "book's" is the book's game.

### The Card Table

**The layout.** First, by a long way.
- **First build:** the enemies share 856 units, from x 400 to 1256, in one row on the floor. Each is drawn at its own size from a table of creatures: a Drip Bat is small, the Swarm Mother large and The Unlit largest. The bats and the Wick Moth fly above the floor. When they're crowded, every second one steps back and shrinks. The caver has no panel.
- **Book's game:** up to three enemies get tall boxes in one row, each with a panel and a next-move plate above its figure. That reads well (`04`, `10`, `11`), though the panels and plates cover the top half of the cave. Four or five get two rows of short boxes, and each figure shrinks to at most 96 units at its box's left (`05`). The caver's panel is a solid block, 248 wide, that's mostly empty (`03`).

**The next move.** First for how it's shown. The book's for what it says.
- **First build:** a small speech bubble above each creature's name, edged in chalk dashes, with a tail and a NEXT MOVE caption. It holds an icon, the move in words ("Attack 9") and its parts ("Rake 9"), in the move's colour (`04`). Each sits right over its creature, so five read as five (`05`). In the Dark, the bubble holds a "?" in a ring (`07`). It says NOW while the enemy makes the move.
- **First build's flaw:** its caption and parts are tiny, 12 and 15 units, which on a phone are unreadable (`20`).
- **Book's game:** a large plate under the enemy's panel, with "Next move", "Attack 8" and "Sting 8" in words only, readable at any size. In the Dark it says "Hidden", which is clearer than "?".
- **Keep from the book's game:** what's true now kept apart from what comes next, with "Guard 0" always shown, after the owner twice misread one for the other. The first build keeps them apart too, with the bubble above and the health under the feet, which `docs/DECISIONS.md` (28 November) says read more plainly.

**Health, Guard and statuses.** Mixed.
- **First build:** a red bar under each figure's feet, "43 / 50". On the caver's bar, a pale stretch marks what the attacks shown would take (`04`). Guard is a shield on the bar's end, shown only above 0 (`19a`). Statuses are chips under the bar, with "+1 more" when crowded (`04`).
- **Book's game:** "43 / 50 health" in a tan bar in the panel, "Guard 0" on a row of its own, and each status as a swatch and its name and points.
- **Best of both:** the book's words, in a red bar under each figure, with the first build's mark of the damage to come.

**The lamp's indicator.** First, with the book's band words kept.
- **First build:** one framed plate at the top. It holds a lamp icon whose flame brightens with the Light, then ten pips, grouped 3 and 7 with a gap where the Bright begins and the Dim's pips a darker gold, then "Light 6 (Bright)". It reads as a lamp at a glance, and it flickers as the Light changes.
- **Book's game:** "Light 6", then ten square pips across the bar, then "Dark 0", "Dim 1-3" and "Bright 4-10", with the band the Light is in lit. That says what the Light means, which the first build leaves to the help lines, but it's spread across the bar and isn't a lamp.

**The Dim and the Dark.** First. The first build tints each creature and the caver toward black as the Light falls, to a quarter at 0. It shades the top and bottom of the scene and closes the corners in, so at Light 0 the caver is a silhouette (`07`). The book's game lays a lamplight over the scene that darkens the edges, but its creatures and caver stay lit, and the Dim (`06`) and the Dark (`07`) look much like the Bright.

**Life in the cave.** First. The first build keeps lists of moving specks and floor marks, updated each frame:
- dust in the lamplight, about three specks for each point of Light;
- a drip every 0.9 to 2.2 seconds, with a splash;
- grit trickling down every 2.5 to 6 seconds;
- embers from the cap lamp;
- at blows, sparks and grit; at a death, crumbs;
- marks left on the floor.

The book's game draws trails, rays and rings while a blow crosses the table, and nothing at rest. One part of the first build's effects shouldn't come over: three dark scratches it leaves at every blow, an unexplained mark of the kind the owner had taken out.

**The hand.** The book's game at rest, the first when aiming.
- **First build:** smaller cards, mostly below the screen's edge, whose words can't be read at rest. A picked-up card rises and grows to full size with its words (`08`). Each card's name banner is coloured by its kind, red for an attack and blue for a skill, which tells them apart at a glance.
- **Book's game:** larger cards whose words read at rest, fanned. A picked-up card rises a little but doesn't grow. All its banners are the same dark colour.
- **With nine** (`09`): both overlap and cut names off, and the book's game is a little easier to read.

**Aiming.** Both. The first build frames the target in gold and changes its help line to "Now click above your hand to play Pick Swing at Pale Crawler". The book's game lights the target's whole column in the lamp's colour (`08`), which should stay. The first build's line would add to it.

**Teaching on the first turn.** First. On a fight's first turn, the first build says "Click a card to pick it up, or drag it to play it" and "Over each enemy is its next move, which it makes when you end your turn" (`03`). The book's game teaches through tips on pointing or a long press only.

**Undo in a run.** First. The first build shows no Undo in a run. The book's game shows a greyed Undo beside End Turn on every turn of a run, with "Every play in a run stands." beside it (`04`, `05`), from Chapter 19's choice. That's clutter where nothing can be undone.

**The turn, the log and the piles.**
- **The turn and the log:** the book's game. It says "Turn 4" and "Fight Log". The first build has a bare "4" in a box and a notebook icon.
- **The piles:** the first build looks better, with the book's game easier to read. The first build draws the piles as stacks of card backs with a small count plate. The book's game draws large brown boxes with large counts and "Used up 0".

**Arrivals.** Even. The first build writes "Just arrived" under the name and outlines the column in green. The book's game puts an "Arrived" tab on the panel.

**A lost fight.** First (`19a`). The first build dims the table and shows a framed "You lost" with Continue. The book's game lays a "You've lost." banner across the creatures, with Continue in End Turn's place and the greyed Undo still there.

**Text sizes.** The book's game. The first build's table uses 12, 15 and 18 units, and the book's game 15, 20 and 25. On a phone, the first build's captions, parts and card words can't be read (`20`), and the book's can. Whatever comes across must keep the book's sizes. That's why the plan below zooms the scene out, not the text.

### The Title (`01`)

The first build has more atmosphere:
- a serif title, IM Fell English, with a glow and an ornamental rule;
- the lamp lit in four steps as it opens;
- a column of brass buttons, with Try a Fight, the Expedition Log, Settings and Quit;
- the version in the corner.

The book's game has a paragraph of the story and larger text, which reads better, and its two volumes on the title. It has no settings screen, expedition log or version yet, which are Chapter 29's work in its plan.

### The Map (`02`)

- **The book's game is better for:** the zones' names and the level numbers down the left, and "the bottom of the cave".
- **The first build is better for:** its framed page, its "The Way Down" heading with what the last place gave, and its Your Deck and Settings buttons. The book's game has no view of the deck from the map.

Both light the places the lamplight reaches.

### The Reward (`12`) and the Trader (`15`)

The book's game is easier to read. Its offered cards are larger, and say their kind and cost in words and their rarity. The first build draws each offered card exactly as the hand does. That's consistent, but small, and it frames the trader's finds as brass plates. Both dim what the caver can't afford.

### The Camp (`13`) and the Mend (`14`)

- **The camp:** even. The first build puts each choice's effect beside it, with its numbers in colour. The book's game uses three large plates with a line under each.
- **The mend:** the book's game, clearly. It shows every card in the deck beside its mended form, as two cards, on one page. The first build shows real card faces too, seven to a page, but says what each becomes only in words under them. Something to correct in the record: the first build does show the cards, though not their mended forms.

### The Discovery (`16`)

No two runs met the same discovery, so only the frame can be compared. The first build puts each option's cost beside it, in colour, as "Lose 8 health" in red, inside its framed page. The book's game puts the option's words on a wide button. The first build's way shows the cost at a glance.

### The Field Journal (`17`)

- **The book's game:** the painting is far larger, and the moves seen are in colour, so the page is the better page.
- **The first build:** it lists every creature down the left, met or "Not yet met". Its page says where the creature lives, its health, how often it's been beaten, and its habits once it's been beaten three times.

The book's contract, `docs/JOURNAL.md`, keeps creatures not yet met off the page, so the first build's list can't come over as it is.

### The Settings (`18`)

The first build has a settings screen, from the title and the map, with the volumes, full screen and the card table's pace. The book's game has its two volumes on the title. A settings screen is Chapter 29's work in the book's plan, not a matter of look.

### The Run's End (`19`)

Even. The first build's "The Expedition Is Over" has the expedition log on the same page. The book's game's "The Fight Is Lost" has "The end" and "The lamp goes out for good", and a button to the log.

### All the Run Screens

The first build draws each run screen on a framed page, with brass corners and serif headings, against the book's game's flat dark ground with monospaced headings and leather buttons. The first build's look more of a piece with the paintings. Its frames are drawn with its Pen, which needs a Canvas call the book's game lacks, though a plainer frame needs none.

### The Web Build (`20`)

Both fit the game's 1280 by 720 into the phone with bars. The book's game reads better there because its text is larger. The first build's bubble and card words are too small to read on a phone.

## What the Book's Game Does Better, to Keep

The owner named these, and the pictures bear each one out:
- what's true of an enemy now kept apart from its next move;
- the real cards, and their mended forms, at a mend;
- "X / Y health";
- words in place of marks;
- the target lit when aiming;
- the fanned hand;
- the "+N" chip in a crowded fight. The first build has one too, under its health bars.

The survey found these besides:
- "Turn 4" and "Fight Log" in words;
- "Hidden" in the Dark;
- the Light's band words beside the pips;
- the table's larger text, which matters most on a phone;
- a hand that can be read at rest;
- the zones and level numbers on the map;
- the offered cards' words and rarity;
- the journal's large paintings;
- the story on the title.

## How Each Would Come Across

The first build's look rests on its drawing layer's `triangles()`, with a colour at each corner and an additive blend, and on a tint for pictures. Its Pen draws the bubbles, glows, round specks, rounded plates and card frames with them. The book's `Canvas.h` has neither. It has boxes, lines, text, pictures fitted to their shape, turning and `lightScreen()`. So most of the look can come across with no change to a shared header, but three parts need the owner's OK to one:

- the figures darkening with the Light, reddening when hit and fading as they fall;
- glows and light that adds;
- rounded bubbles and plates.

Any change to `Canvas.h` also changes the recording canvas, `tests/contracts/RecordingCanvas.h` and `.cpp`, adds contract cases and a pixel test in `tests/canvas`, and updates `tests/contracts.sha256`.

Nothing below changes a run. Each is drawing alone, and the effects must use dice of their own, never the rules' random numbers.

**1. The zoomed-out layout.**
- **First build:** `src/screen/table/Layout.h` and `Layout.cpp`: the creatures' sizes, lines 31 to 54, `enemyColumns()`, 172 to 248, and `flies()`, 272 to 275. Then `Figures.cpp`, and `Hero.cpp` 106 to 178.
- **Book's game to change:** `src/screen/table/TableLayout.h` and `TableLayout.cpp`: `enemyBoxes()` from 226, `enemyParts()` and `figureBox()` from 336. Then the panels in `TableEnemies.cpp` from `drawEnemyPanels()` at 319, `drawHero()` in `TableHero.cpp`, and the figures in `TableFigures.cpp`.
- **Shared header:** none.
- **Tests to change:** in `tests/screen/table`, `CardTableTests.cpp` (61 to 123), `EnemyPanelTests.cpp` (212 to 256 and 368 to 470) and `TablePictureTests.cpp` (102 to 158, which wants every figure square on the floor, so fliers break it). Also `tests/screen/FightScreenTests.cpp`.
- **Contract:** `tests/contracts/Chapter23Tests.cpp`, 306 to 334, taps the middle of an enemy's next move to target it. The bubble must stay inside the enemy's place.
- **Also:** the nine creatures only the book's game has need sizes: cave_shade, dust_beetle, last_lamplighter, moth_queen, pale_leech, pale_listener, pale_twin, silt_crab and stone_eater.
- **Size:** about 700 to 900 lines with the tests.

**2. The bubble with an icon.**
- **First build:** `src/screen/table/Bubble.cpp`, `drawIntention()` in `Enemies.cpp` at 164, and the icons in `Icons.cpp`, 89 to 148.
- **Book's game to change:** `drawNextPlate()` and `drawIntention()` in `TableEnemies.cpp`, 173 to 278, and `Icons.cpp`.
- **Shared header:** none for a square bubble with icons drawn in lines. `Canvas.h` for a rounded one.
- **Tests to change:** `EnemyPanelTests.cpp` 167 to 189 fails any mark drawn beside the move, and 212 to 256 holds the order of the panel's parts.
- **Decision:** icons go against the decision of 28 November in `docs/DECISIONS.md`, "with no icon". The owner's note now asks for them, beside the words, not in place of them.
- **Contract:** the taps and the long press on the next move, as in item 1.
- **Size:** about 250 to 400 lines.

**3. The lamp's indicator.**
- **First build:** `drawTopBar()` in `src/screen/table/Lamp.cpp` at 88, and the lamp icon in `Icons.cpp`, 258 to 276.
- **Book's game to change:** `drawBar()` and `drawBands()` in `TableHero.cpp`, and the pips in `Icons.cpp`.
- **Shared header:** none.
- **Contract:** `tests/contracts/Chapter28TellTests.cpp`, 187 to 226, needs a text starting "Light 6" with each band's words near it.
- **Test:** `FightScreenTests.cpp` wants "Light 0" exactly once. So the meter keeps the band words, rather than "Light 6 (Bright)".
- **Size:** about 100 to 150 lines.

**4. The Dark.**
- **Stronger lamplight:** a stronger fall of `darkness()`, toward the middle too, in the drawing layer's `Lamplight.cpp`. That needs no shared header, and is about 40 lines and the lamplight's own tests.
- **Darkened figures:** the creatures and caver darkened by the Light, reddened when hit and faded as they fall. The first build does this in `tintFor()` and `fadedFor()` in `src/screen/art/PaintedArt.cpp`. It needs a picture tint in `Canvas.h`. That's about 100 lines and the contract's change.

**5. The cave's life.**
- **First build:** `src/screen/table/Effects.h`, `Effects.cpp`, `EffectsBursts.cpp`, `EffectsDraw.cpp` and `EffectsLook.h`, hooked in through `MotionMarks.cpp`, and drawn with the Pen, `src/screen/art/Pen.h`, `Pen.cpp` and `PenLines.cpp`.
- **Book's game to change:** new files in `src/screen/table`, called from `CardTable::update()`, `draw()` and the beats' cues in `CardTable.cpp`.
- **Drawing order:** specks drawn before `lightScreen()` keep `FightScreenTests.cpp`'s order check passing. That check wants the cave's fill first, one lamplight, and the text after it.
- **Tests:** the effects need tests of their own that hold up when a test's clock jumps or goes back.
- **Size:** about 700 to 900 lines with square specks and no change to `Canvas.h`. With `triangles()` and an additive blend, the first build's effects and Pen could be ported nearly as they are, about 2,000 lines.

**6. The health bar under the feet, and the damage to come.**
- **First build:** `src/screen/table/Badges.cpp`, 164 to 213, and `damageShown()` in `Hero.cpp` at 178.
- **Book's game to change:** `drawHealth()` in `TableEnemies.cpp` at 108, and `TableHero.cpp`.
- **Test:** `EnemyPanelTests.cpp` 191 to 210 wants "/ 24 health", which stays.
- **Size:** about 100 lines.

**7. Shading the top and bottom of the scene.**
- **First build:** `drawShade()` in `src/screen/table/FightScreen.cpp` at 87.
- **Book's game:** the top bar in `TableHero.cpp`, about 25 lines.

**8. The first turn's help, and the aiming line.**
- **First build:** `src/screen/table/FightLines.cpp`.
- **Book's game:** a new screen file, with the lines in the screens' own words, since the runner's show never says them, so the words part doesn't change.
- **Size:** about 80 lines.

**9. The lost fight's dialog.**
- **First build:** `FightScreen.cpp` at 279.
- **Book's game:** the end banner in `CardTable.cpp`, about 60 lines.

**10. Kind-coloured card banners.**
- **First build:** `src/screen/table/CardFrame.cpp`.
- **Book's game:** `Cards.cpp`, about 40 lines.
- **Tests:** the mend's tests draw the same cards, so check `MendFaceTests`.

**11. The title's lamp lit in steps.**
- **First build:** `TitleScreen.cpp`, 123 to 138.
- **Book's game:** `src/screen/run/TitleScreen.cpp`, about 50 lines.
- **Contract:** `Chapter23Tests.cpp`, 75 to 126, wants the title lit above 0 on Windows from its first frame, so the steps start at 1.
- **The serif title face:** a font in `third_party`, a new size in `Canvas.h` and `docs/SAME.md`'s text, all the owner's. That's best left.

**12. Framed run screens.**
- **First build:** `src/screen/Plates.cpp`, 117 to 170, with the Pen.
- **Book's game:** `src/screen/run/RunDraw.cpp`, with boxes and lines, about 150 lines.

**13. No Undo in a run.**
- **Book's game:** `drawButtons()` in `TableHero.cpp`, a few lines.
- **Tests:** `CardTableTests.cpp` from 247, and what Chapter 19 decided, so it's the owner's call.

## The Plan

### What's Worth Bringing Over

**Worth it, in this order:**
1. the zoomed-out layout;
2. the darker Dim and Dark;
3. the bubble with icons beside the words;
4. the lamp's indicator;
5. the cave's life;
6. the health bar under the feet with the damage to come;
7. the first turn's help and the aiming line;
8. the lost fight's dialog;
9. kind-coloured card banners;
10. shading the scene's top and bottom.

The first three are the owner's own complaints, and the next two are what gives the cave life.

**Worth it if time allows:** framed run screens, the title's lamp lit in steps, no Undo in a run (the owner's call), and a list of the creatures met in the journal (the owner's call, since `docs/JOURNAL.md` decides what the journal shows).

**Not worth bringing over:**
- the first build's small text, since the book's sizes are what make it readable on a phone;
- the bare turn number and the notebook icon, since words read better;
- "?" in place of "Hidden", though an icon beside the word would do;
- the scratches at every blow, an unexplained mark;
- its mend screen and its reward and trader cards, which the book's game does better;
- the serif font, which costs a library, a shared header and the text rules for a heading.

### The Jobs

Builders work at once, each in a copy of its own, owning only the files named. One short job goes first, so that no two later jobs touch one file. Each job also makes `docs/MAP.md` again in its own copy, and a merge makes it again rather than merging it.

**Job 0, the seams.** One builder, no change to how anything looks. It moves code so the later jobs have files of their own:
- the lamp's part of the top bar out of `TableHero.cpp`, into `TableLamp.cpp` and `TableLamp.h`;
- the next move out of `TableEnemies.cpp`, into `TableBubble.cpp` and `TableBubble.h`, called with the box it goes in;
- the piles and buttons out of `TableHero.cpp`, into `TablePiles.cpp`;
- an empty `TableAmbience.cpp` and `TableAmbience.h`, already called from `CardTable.cpp`'s update and draw, at the place they'll draw;
- the next move's tests out of `EnemyPanelTests.cpp`, into `NextMoveTests.cpp`;
- the files' first comments, `src/screen/table/README.md` and the map.

Every test still passes unchanged. About 300 lines moved.

**Job 1, a contract** (only with the owner's OK). The owner's contract writer adds a picture tint and soft shapes to the canvas: either `triangles()` with a colour at each corner and a blend, or a tinted `drawPicture()` and a soft dot. That means `src/screen/draw/Canvas.h`, `SdlCanvas`, `tests/contracts/RecordingCanvas.h` and `.cpp`, new contract cases, a pixel test in `tests/canvas`, and `tests/contracts.sha256`. Jobs 3 and 5 can start without it and use it once it merges.

**Then, at once:**

| Job | Owns | What it does |
|---|---|---|
| 2. The layout | `TableLayout.h`, `TableLayout.cpp`, `TableFigures.cpp`, `TableHero.cpp`, `TableEnemies.cpp`, a new `CreatureSizes.h` and `.cpp`; tests `CardTableTests.cpp`, `EnemyPanelTests.cpp`, `TablePictureTests.cpp`, `FightScreenTests.cpp` | One row of up to five on the floor, each creature at its own size, fliers off the floor, every second one back when crowded. The caver's panel becomes a slim block of words, or chips over the head, with health under the feet and the damage to come. The enemies' health, Guard and statuses go under their feet. Hands `TableBubble` the box over each creature. Keeps the book's text sizes |
| 3. The bubble | `TableBubble.h`, `TableBubble.cpp`, `Icons.h`, `Icons.cpp`; test `NextMoveTests.cpp` | The bubble, with a caption, an icon beside the words, the parts, a tail, and "Now" while the move is made. The icons are an attack, a guard, a trick, the Dark's "Hidden" and won't-act. Square, or rounded once Job 1 merges |
| 4. The lamp and the Dark | `TableLamp.h`, `TableLamp.cpp`, `src/screen/draw/Lamplight.cpp`, `TableEffects.cpp`; the lamplight's tests | The lamp plate with its icon, grouped pips and the band words, the flicker, a stronger Dim and Dark, and the scene's top and bottom shaded. Once Job 1 merges, the figures darkened by the Light, through a function `TableFigures.cpp` calls, a one-line change after Job 2 |
| 5. The cave's life | `TableAmbience.h`, `TableAmbience.cpp`, new `TableAmbienceDraw.cpp`, `BlowShapes.cpp`; a new `AmbienceTests.cpp` | Dust, drips, grit, embers, sparks and crumbs, with dice of their own. Square specks, or glows once Job 1 merges |
| 6. The rest of the table | `TablePiles.cpp`, `Cards.cpp`, `CardTable.cpp`'s end banner, a new `TableHelp.cpp`; tests `PlaybackTests.cpp` and the pile tests | Kind-coloured banners, piles as card backs with the book's large counts, the first turn's help and the aiming line, and the lost fight's dialog |
| 7. The run screens (if wanted) | `src/screen/run/RunDraw.cpp`, `TitleScreen.cpp`; `tests/screen/run` | Framed pages, and the title's lamp in steps |

**Order of the merges:** Job 0 first. Then Job 1 if the owner agrees. Then Job 2, since every other job's pictures should be judged on the new layout, then Jobs 3, 4, 5, 6 and 7 in any order, since none shares a file. Each runs `.\check.ps1` before it's merged, and its own pictures with this survey's plans. Last, a fresh reader looks at all the pairs again, made by `tools`. The look survey's plans will play the same situations, since the rules and data don't change.

**Size:** about 2,500 to 3,500 lines across the jobs, with tests, or about 4,000 with Job 1 and the first build's Pen ported for the glows.

## The Book's Own Words

These describe the first build's look where the book's game now differs. A reader of all 28 chapters listed every passage on how a screen looks. Line numbers are as at 12:30 on 29 November. Another session was editing the chapters that morning, so the quoted words find them if the lines move.

**Chapter 1**
- **Line 28, Figure 1.1 (`fight_bright.png`):** the first build's table, with bubbles above the enemies, "Just arrived" under the bats, dust in the lamplight, its lamp plate and its layout.
- **Line 31:** "Your caver is on the left and the enemies on the right, each with a sign above it showing its next move." The book's game shows the next move on a plate under each enemy's panel. In a crowded fight it's beside the creature, not above it.
- **Line 37, Figure 1.2 (`fight_dark.png`):** the first build's Dark: each next move a "?", the scene closed in and the creatures darkened. The book's game says "Hidden" and keeps its creatures lit.
- **Line 48, Figure 1.3 (`map.png`):** the first build's framed map.
- **Line 59, Figure 1.4 (`camp.png`):** the first build's camp.
- **Line 66:** "The next image shows it with eleven creatures met, open at the Drip Bat's page." The picture at line 68, Figure 1.5 (`journal.png`), has the first build's list of all 20 creatures, which the book's game doesn't have.
- **Line 71:** "It also keeps a log of your past expeditions, has a settings screen..." The book's game has neither screen yet, until Chapter 29.
- **Line 73, Figure 1.6 (`web_phone.png`):** the first build in a phone, with its help lines and Undo.
- **Line 62:** "The finished game has 72 cards... 20 enemies, met in 22 different fights... and 25 finds." This is not a matter of look, but the book's game has 73 cards, 24 enemies and 26 encounters.

**Chapter 11**
- **Line 30:** "When a bat's frenzy gives it Might, does the number over its head change?"
- **Line 930:** "So the number over an enemy's head and the hit it makes can't be worked out two ways."

**Chapter 14, line 602:** "...so the 5 over the frenzied bat and the 5 it then hits for come from the same lines." In the book's game at that point, the number was in the enemy's box.

**Chapter 21:** lines 149 and 187 ("the caver stands 160 tall, a creature's square is 104 to 200 across, and a card's picture is 144 wide by 108 high"), 215 ("a card's picture is only 144 wide"), and 270 ("216 by 162, the game's size on a 1920 by 1080 screen"). These are the first build's sizes, quoted in the art orders as they were sent. The book's game draws a card's picture 140 by 105, and creatures up to 196. Right as quotes of what was sent, but worth a word if Part 6 changes the sizes.

**Chapter 3, lines 96 to 110, 146 and 326:** the prototype's next move above the head, its icons and its drips. These are right for the prototype, and they are where the first build's look began.

These describe the book's game as it was at an earlier stage, not the first build, so they're right as history. Check that they read as "then":
- Chapter 17, lines 53 and 104 (intention icons), and 422 and 448 (`next_plate.png` and `blows.png`, with `///` beside the move);
- Chapter 12, line 516 (narrower boxes);
- Chapter 21, line 923 ("lean toward the caver");
- Chapter 27, lines 491 and 501 (the `///` mark);
- Chapter 28, line 642 ("Light 6, Bright").

If the plan above goes ahead, Chapter 28's account of the current table changes too. That's lines 764 to 812 on the panel, the bubble under it, "Guard 0" and the creatures' sizes, and line 630 on the Light's bar.

## Decisions for the Owner

1. **A change to `Canvas.h` (Job 1):** a picture tint and soft shapes, or `triangles()` with a blend. My recommendation is yes. Without it, the figures can't darken with the Light, and the glows and rounded bubbles can't come over.
2. **Icons beside the next move's words:** this reverses the "no icon" of 28 November. My recommendation is yes, beside the words, never in place of them.
3. **Undo in a run:** hide it, as the first build does, or keep Chapter 19's greyed Undo with its reason. My recommendation is to hide it.
4. **The journal's list of creatures met, at the side:** this is a change to what `docs/JOURNAL.md` decides. My recommendation is yes, met creatures only.
5. **Whether the run screens get the framed look (Job 7) now, or after the card table.** My recommendation is after.

## How They Were Made

- **The clones:** both repositories were cloned into the temporary folder and built there, each with its `windows-release` preset in Visual Studio's x64 developer shell, at six jobs each, so no more than 12 processors were used.
- **The first build's pictures:** Chapter 1's picture program, `_revision tools\chapters\ch01\shots\program`, copied into the scratch folder. It's the game's own `main.cpp`, wrapped in a player that follows a plan, saves cuts through the game's `RunSaves` and clicks the game's own screens. Its one change here is that its `key` step can press F1 for the dev screen.
- **The book's game's pictures:** a program of the same kind for the book's game, `tools\pilot_program`. It's the game's own `main.cpp` and `src/game` files, wrapped the same way. A cut of the book's game is the first lines of a runner's record, written as `saves\run.txt`, the record's own text, as `RunGame` saves it after every choice. The title replayed each one before Carry On would carry it on.
- **Unseen and silent:** everything ran with `SDL_VIDEO_DRIVER=offscreen` and `SDL_AUDIO_DRIVER=dummy`.
- **The bot's runs:** each build's runner played them, 300 from seed 1 in the first build, whose records are Chapter 1's, and 60 from seed 1 in the book's game. `tools\pscan.py` read each of the book's game's cuts with `runner show`. The first build's were read with Chapter 1's `shotscan`.
- **The web pages:** the first build's came from its own `MakeRelease.ps1`, and the book's game's from its `web` preset. Each had its own copy of Emscripten's cache in its clone, so nothing was written in `C:\_tools`. Each page was served by Python on 127.0.0.1 and shown by Chapter 1's `web_shot.mjs` in Edge, headless and muted. The first build's page had both volumes at 0 in its local storage, as Chapter 1's did. The book's game's had nothing put there.
- **Nothing written outside the scratch folder:** nothing was downloaded, and nothing was written to the Desktop or in `C:\_tools`. Nothing was changed in either repository.

### Worth Knowing

- **The software renderer:** the offscreen driver draws with SDL's software renderer, so fine detail in turned and scaled pictures may differ a little from the game on a screen. Both builds were drawn the same way.
- **Stills:** the pictures can't show motion. The drips, grit and embers are in the first build's code as described, and only the dust shows in the stills.
- **Paired fights:** the Dim and Dark fights are the nearest the bot's runs gave in each build, not the same enemies. A Swarm Mother fight in the Dim, in both builds, is in `11`.
- **The journal:** in `17`, the journal was taught only by the practice fight in `10` and `11`, so it holds two creatures in each build.
- **The first look at `04`:** one cut of the book's game, seed 16 after 60, looked right in `runner show` but had the Swarm Mother dead. The show lists the dead as "dead", which the first scan missed. The pair uses seed 21 after 83, where all three are alive.
