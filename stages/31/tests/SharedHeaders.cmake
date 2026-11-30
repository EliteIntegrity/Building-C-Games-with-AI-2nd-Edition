# The shared headers: the headers in src/rules that docs/ARCHITECTURE.md
# lists under "Where the Parts Meet", by kind, which change only with the
# owner's OK. The include check reads these lists to see which parts may
# include each one, and the contract check reads them to hold each one to
# its hash in tests/contracts.sha256. When one is added, list it here too.
# Any other header in src/rules is the rules' own, which only the rules and
# the programs may include.
# From Chapter 16, the map, the outcomes and the run's numbers are in the
# vocabulary, and the run is a front, as the fight is. From Chapter 26, the
# run's View is in RunView.h, beside the fight's, so the bot may read it.
# From Chapter 31, why a take-back is refused is in TakeBack.h, a front's
# too, which Fight.h includes, so Fight.h keeps to 500 lines
set(SHARED_KINDS vocabulary fronts Choice Event View Hash)
set(SHARED_vocabulary Card.h Catalog.h Effect.h Enemy.h Find.h Map.h
    Outcome.h Part.h Perk.h Status.h Trigger.h Tuning.h)
set(SHARED_fronts Fight.h Record.h Run.h TakeBack.h)
set(SHARED_Choice Choice.h)
set(SHARED_Event Event.h)
set(SHARED_View View.h RunView.h)
set(SHARED_Hash Hash.h)

# From Chapter 15, the drawing layer's shared header, in src/screen/draw:
# the canvas that every screen draws through, which docs/ARCHITECTURE.md
# lists with the others. The tests may include it too, as screen/draw:Canvas,
# so a test can hand a screen the recording canvas, and the contract check
# holds it to its hash with the rest. Any other header in src/screen/draw is
# the drawing layer's own
set(SHARED_DRAW Canvas.h)

# From Chapter 21, the screen part's shared header, in src/screen: every
# picture the game draws, named as its file is, with its size and whether
# it has a background, which docs/ARCHITECTURE.md lists with the others. It
# holds nothing from SDL, and names the rules' catalog and zones without
# including them, so the tests may include it, as every screen's header,
# and so may the real canvas's harness, as screen:Pictures. The contract
# check holds it to its hash with the rest. Any other header in src/screen
# is the screens' own. From Chapter 23, the device, Device.h, is shared too:
# what the screens learn of the device the game runs on, the pointer's
# leaving, which every screen shares, and the note to turn a phone on its
# side, as docs/PLATFORM.md says. The tests may include it, as screen:Device.
# From Chapter 30, the card table's pace, Pace.h, is shared too, which the
# settings keep, as docs/DESIGN.md says
set(SHARED_SCREEN Pictures.h Device.h Pace.h)

# From Chapter 23, the platform's shared header, in src/platform:
# platform::inBrowser(), the only place in the game that knows it runs in a
# browser, which only the platform and the game may include, as
# platform:Browser, so no screen and no sound asks which computer it's on.
# The contract check holds it to its hash with the rest. From Chapter 24,
# the assets, Assets.h, are shared too: the one way the drawing layer and
# the sound reach the pictures, sounds and music, as docs/WEB.md says, which
# the tests may include, as platform:Assets, and the screens may not. From
# Chapter 30, the saves, Saves.h, which save off the game's thread, and the
# crash log, Crash.h, are shared too, as docs/SHIP.md says: the tests may
# include them, as platform:Saves and platform:Crash. Any other header in
# src/platform is the platform's own
set(SHARED_PLATFORM Browser.h Assets.h Saves.h Crash.h)

# From Chapter 20, the sound part's shared headers, in src/sound: the Sound
# that every screen plays through, the cues, each named as its file is, the
# mood that follows the Light, and the real sound, which the tests play
# into memory. docs/ARCHITECTURE.md lists them with the others. The tests
# may include them, as sound:Sound, sound:Cues, sound:Mood and
# sound:MixerSound, since none holds anything from SDL, and the contract
# check holds them to their hashes with the rest. Any other header in
# src/sound is the sound part's own
set(SHARED_SOUND Cues.h Mood.h Sound.h MixerSound.h)

# From Chapter 26, the bot's shared header, in src/bot: the bot, its two
# functions and its Leanings, which the runner and the tests call, as
# docs/BOT.md says. The contract check holds it to its hash with the rest.
# Any other file in src/bot is the bot's own
set(SHARED_BOT Bot.h)

# From Chapter 28, the words part's shared headers, in src/words: the words
# a player is told that the screens and the runner's show both say, and the
# Field Journal, as docs/WORDS.md and docs/JOURNAL.md say. The contract
# check holds them to their hashes with the rest. Any other file in
# src/words is the words part's own
set(SHARED_WORDS Words.h Journal.h)

# From Chapter 30, the game's shared header, in src/game: its version, which
# the title shows, every log and save that names one writes, and the
# release folders' names carry, as docs/SHIP.md says. The screens, the
# runner and the tests may include it, as game:Version, and nothing else of
# the game. The contract check holds it to its hash with the rest. Any other
# file in src/game is the game's own
set(SHARED_GAME Version.h)
