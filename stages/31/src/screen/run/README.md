# src/screen/run

## What It Does

The run's screens, from Chapter 16, in the namespace `screen::run`: the
title, the map, the cards offered after a fight, the camp, the trader, a
cache, the discoveries, a fight's end and the run's end, with its
expedition log. Each is made of buttons, as `ButtonScreen.h` says, and a
click on one asks the game for a choice, or to go somewhere. A run's fights
are shown on the card table, through the fight screen in `screen/debug`.
From Chapter 22's review, the deck picker and the trader's wares show a
page at a time when there are more than fit, and `drawProblem()` and the
title say when the last save failed. From Part 5's review, what the title
makes of the run's save as the game starts, a run to carry on or a note
saying why there's none, is `savedRun()`'s, in `SavedRun.cpp`, which the
game asks, handing it the save's text, the run for a seed and a way to set
a save aside, and our tests ask the same way, in a folder of their own.
From Part 6's review, it keeps a finished run apart, and
`withFinishedRun()` adds its expedition to the expedition log if the log
lacks it; and `LastSave.h` is what the game does with the run's last save
as it closes as the player asked, on Windows: `settleLastSave()` waits for
it, and while it has failed, says so in SDL's log and asks, with the box's
words, `lastSaveWords()`, which name no folder, Try Again or Leave.

From Chapter 23, the title shows what its `TitleInfo`'s device allows, in
`TitleScreen.cpp`: on a device whose sound waits, it opens in the Dark, with
only its name and `LIGHT_THE_LAMP`, until the first click, a press and its
release, or the first key but Escape asks `LightLamp`; Escape asks `Quit`
where the game can quit, and from Chapter 25 lights nothing, in the Dark or
not; and on a device with no key for full screen, it has a Full
Screen button, which asks `FullScreen`, and from Part 6's look check is in
the title's frame with the rest, over the Expedition Log, the frame grown
up round it, the other six where they are on Windows. From Chapter 28, on
every device, its `words::FIELD_JOURNAL` button asks `Journal`, and the
game shows `JournalScreen`, the Field Journal, one enemy met a page, as
`docs/JOURNAL.md` says, whose Back, and Escape, go back to the title. From
the look survey, a list of the enemies met runs down its left, in the
journal's order, marking the page shown, and a click on a name opens its
page; with more met than it holds, it shows a part at a time, the part
with the page shown, so Previous and Next turn it as they turn the page,
and its foot says where the rest are. Every
screen here takes the pointer's moves with `point()`, lighting the button
it's on, as `moveOf()` reads them, and puts the light out at `leave()`,
which the game calls when the pointer goes.

The run's own events play through `screen::run::RunCues`, in `RunSound.h`,
which passes over a fight's, from its start to its end, as `inFight()`
tells them, so a find that wakes as the hero arrives at a place plays as
the run's own: the game has it hear the run as each choice is
made on the run's screens, and as each of them is drawn, so what a fight's
end brought plays as the screen that shows it does. `placeOf()` says whose
music plays where the hero is. The title changed the two volumes, in steps
of 10, as `Volumes.h` says, until Chapter 30's settings screen took them,
and the game keeps them in the saves folder, as `settings.txt`, from
Chapter 28 with the Field Journal after them, as `settingsText()` writes
them.

From Chapter 28 the screens say what a player is told through the words
part, `src/words`, as `docs/WORDS.md` says: the map's labels, the cards'
and finds' names, and at the camp, each card that can be mended drawn as
what it becomes, its mended form's name and text, by the face the camp
hands the deck picker, a `CardFace`, which the picker draws each card on
its page with. From playtest 7, that face is `mendFace()`, in
`PlaceScreens.h`, and a discovery's option that mends the card it's taken
with hands the picker the same, so its mend shows the mended card's text in
full, as the camp's does. From playtest 8, that face shows both cards:
each card as the hand draws it, with its painting, cost, name and text, by
the card table's `drawCard()`, and what it becomes beside it the same way,
with an arrow between, every line inside its card, and a card that can't
be mended alone, with "Can't be mended" beside it. The picker is opened
with `PickerPage::Pairs`, which lays its page out in places wide enough for
the two, 12 a page, `DeckPicker::PAIRS_A_PAGE`, rather than its 28 small
cards.

From Chapter 30, as `docs/SHIP.md` says, the title opens the settings
screen, `SettingsScreen.h`, which takes the volumes from it and adds the
card table's pace and full screen, kept as `Settings.h` writes them, and the
expedition log, `ExpeditionsScreen.h`, the newest 50 finished expeditions,
as `Expeditions.h` keeps them, and shows the version. The settings
screen shows the settings the game keeps, `SettingsInfo`, with what went
wrong with keeping them, under its buttons, the pace chosen lit, as
`ButtonState::Chosen` draws a button in `screen/Buttons.h`, and the
expedition log's screen the log the game reads and saves, as
`src/game/README.md` says. The title says where the last crash's log is,
`TitleInfo::crash`, first of its notes under its frame. From Part 6's look
check, the title's frame is filled at about half the darkness of a fight's
end's, so its painting shows through, and its story stands where the
restored look had it, from 240 units down.

## What It May Use

What every screen may, as the screen part's README says: the rules'
shared headers, from Chapter 28 `words`, `screen/draw`, `sound`,
`platform` and SDL, but never SDL's drawing. From playtest 8, a mend's
face draws its cards with the card table's `drawCard()`, in
`screen/table/Cards.h`, so they look as the hand's do. From the look
survey's seams, the reward's and the trader's cards, drawn by `drawCard()`
in `RunDraw.h`, have their names on banners in their kind's leather, by
the card table's `cardBanner()`, edged in brass along the top, as the
hand's are, so an attack, a skill and Gear are told apart at a glance.
From the owner's twelfth playtest, on the reward's and the trader's
screens every card's painting is one size, as wide as the card, and its
name, on the painting's foot, in one place, whatever its words: the two
screens' cards' sizes are in `PlaceScreens.h`, `OFFER_WIDTH` by
`OFFER_HEIGHT` and `WARE_WIDTH` by `WARE_HEIGHT`, each with the most lines
a card's words take there, `OFFER_WORD_LINES` and `WARE_WORD_LINES`, which
`drawCard()` leaves room for under every card's painting, so the wordiest
card's words fit, Tiny, as they were. The trader's cards are tall enough
for that, and its finds, `FIND_WIDTH` by `FIND_HEIGHT`, drawn by
`drawFind()`, hold their words, in a row under them, above its buttons.
`tests/screen/run/PaintingSizeTests.cpp` checks every card and every find;
a mend's pair's cards are as they were, as the card table's README says.
From Chapter 31, the reward's cards are 16 units shorter, for the Pack
buttons and the pack's frame under them, so their paintings, still one
size, are a little narrower than the card.

## Where to Start Reading

`ButtonScreen.h`, what every one of these screens is made of, and
`RunDraw.h`, what they draw with. Then `EndScreens.h`, the title and the
screens around the places, with the title's code in `TitleScreen.cpp`,
`MapScreen.h`, and `PlaceScreens.h`, the places' screens, and from
Chapter 28 `JournalScreen.h`, the Field Journal's. `RunSound.h` and
`Volumes.h` are what they play.

## Its Files

- `ButtonScreen.cpp`: a screen of buttons, and the deck picker.
- `ButtonScreen.h`: what the run's screens share.
- `CMakeLists.txt`: the run's screens' files, in the screen part's library.
- `EndScreens.cpp`: a cache, a fight's end and the run's end.
- `EndScreens.h`: the screens around the places.
- `Expeditions.cpp`: from Chapter 30, the expedition log, made, kept and
  written.
- `Expeditions.h`: from Chapter 30, the expedition log. Part of the
  contract.
- `ExpeditionsScreen.cpp`: from Chapter 30, the expedition log's screen,
  drawn and clicked.
- `ExpeditionsScreen.h`: from Chapter 30, the expedition log's screen.
- `JournalScreen.cpp`: the Field Journal, drawn and clicked, from Chapter 28,
  with its list of the enemies met.
- `JournalScreen.h`: the Field Journal's screen, from Chapter 28.
- `LastSave.cpp`: from Part 6's review, the run's last save settled as
  the game closes, carried out.
- `LastSave.h`: from Part 6's review, the run's last save as the game
  closes.
- `MapScreen.cpp`: the map, drawn and clicked.
- `MapScreen.h`: the map.
- `PlaceScreens.h`: the places' screens.
- `RewardCamp.cpp`: the cards offered, and the camp.
- `RunDraw.cpp`: the bar, buttons, cards and an outcome's lines.
- `RunDraw.h`: the drawing the run's screens share.
- `RunSound.cpp`: the hero's place's music, and the run's cues.
- `RunSound.h`: what the run's screens play.
- `SavedRun.cpp`: what the title makes of the run's save, carried out.
- `SavedRun.h`: from Part 5's review, what the title makes of the run's
  save.
- `Settings.cpp`: from Chapter 30, the settings written and read.
- `Settings.h`: from Chapter 30, the settings. Part of the contract.
- `SettingsScreen.cpp`: from Chapter 30, the settings screen, drawn and
  clicked.
- `SettingsScreen.h`: from Chapter 30, the settings screen.
- `TitleScreen.cpp`: the title, on the device it's told of.
- `TraderDiscovery.cpp`: the trader, and the discoveries.
- `Volumes.cpp`: the volumes, changed, written and read.
- `Volumes.h`: the two volumes.
