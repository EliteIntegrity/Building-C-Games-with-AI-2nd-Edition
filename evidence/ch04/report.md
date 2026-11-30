# The Instance's Replies, Chapter 4

A fresh Claude instance (Claude Opus 5.5, as a Claude Code subagent), on 10 November 2026. It was given only the game's folder on `main` (with `docs/DESIGN.md`), the standing orders, read access to the `prototype` branch through git, and the brief. It was told this was a conversation, with no code. Each reply is word for word.

## Reply 1: The Proposal

It took 16 minutes, 31 tool uses and about 246,000 tokens.

---

I've read AGENTS.md, DESIGN.md and the prototype (6,750 lines of source on the `prototype` branch). Here's what I'd build. I haven't changed any files.

### The idea

The rules are a library of plain C++ that knows nothing about SDL, the screen, files or the clock. Everything else uses it: the screens, the bot, the tests and the balance runs. They all talk to it the same way. They send it a **Choice** (play this card at that enemy, take this passage, rest). They get back **Events**, which say what happened in order, and a **View**, which is what the caver can see now. A run is its seed plus its Choices, so a save, a replay and a bug report are the same small text file, as the design asks.

### What the prototype taught

The prototype got the main thing right: `battle.*` holds the rules, with no drawing in it. The new design fixes the places where it strained:

| In the prototype | In the real game |
|---|---|
| The screen worked out what had happened by comparing before and after (`sightBefore` and `angryBefore` in `Game::playCard`). | The rules report events. |
| The screen ran the enemies' turn one enemy at a time through `enemyMove()`, so the rules waited on the animation. | A Choice is resolved completely in one call. The screen plays the events back at its own pace. |
| The screen had to remember to hide what the lamp hides. The screenshot script's player read intentions in the Dark (`incoming()` in `shots.cpp`). | The View is the only way a screen or the bot sees a fight. |
| One random generator served both the fights and the card offers, so adding a reward card would change the shuffles in every later fight. Also, `std::shuffle` deals differently in Visual C++ and in the browser. | We write our own generator, with the design's five streams. |
| Adding a card meant editing `battle.h`, `battle.cpp`, `run.cpp` and `art.cpp`. In `art.cpp` the colors are listed in the enum's order. | A card is one entry in a table. Its text is made from its effects, and its picture is found by its name. |
| `Battle::play` lets the Light go past 10, and nothing caught it. | Contracts (tests that pin the rules). |
| `game.cpp` grew to 2,400 lines. | A screen for each place, and small files. |

### The parts

| Part | What it does | May use | Lines |
|---|---|---|---|
| `rules` | A fight and a whole run: piles, Stamina, the lamp, statuses, damage, effects and moments, enemy patterns, the map, places, silver and rewards. It also makes the View, the record, card text from effects, the expedition log's text and our random numbers. Whole numbers only; no clock and no files. | The C++ standard library | 3,000 |
| `content` | Every card, enemy, find and discovery, and the numbers to tune, as C++ tables in the rules' vocabulary. No logic. | The rules' vocabulary | 1,500 |
| `bot` | Picks one of the legal Choices, given the View. | The rules' View and Choice | 400 |
| `platform` | SDL's main callbacks, which run unchanged in the browser. The window, letterboxed at 1280 by 720. Mouse and touch as one pointer in game units. Files for saves, settings and logs. It's the only part that changes for the browser. | SDL | 400 |
| `draw` | Pictures from PNG files, text, smooth shapes, and the lamplight that dims and closes in. The prototype's canvas knows nothing about the game and is worth bringing over. This part knows nothing about cards. | `platform` | 1,000 |
| `sound` | Sound effects, each zone's ambience, and the music layers that fall away with the Light. It knows nothing about cards. | `platform` | 500 |
| `screens` | Title, map, card table, reward, camp, trader, cache, discovery, the run's end, settings and the dev screen. Each one draws from the View, plays events back as animation, and turns clicks and taps into Choices. Nothing depends on hovering, because a phone can't hover; a long press shows what hovering would. | The rules' front, View, Choice, Event and text; `draw`; `sound`; `platform` | 3,300 |
| Programs | `game` (with `--replay` and `--shots`), `tests`, and `balance`, which plays thousands of runs with the bot. | `game` may use everything; `tests` and `balance` use only `rules`, `content` and `bot` | 400 |

That's about 10,500 lines, plus about 2,000 lines of tests.

- **No loops.** Each part uses only parts above it in the table.
- **No SDL in the core.** Nothing in `rules`, `content` or `bot` can see SDL. So the tests and balance runs are console programs that finish in seconds, and the same code builds for the browser untouched.
- **The rules don't include the content.** They're handed the tables when a run starts, so engine tests can hand them made-up cards instead.
- **Missing files don't stop anything.** A missing picture draws a labeled box and a missing sound stays silent, so content can arrive before the art does.

The "May use" column is enforced, not just hoped for:
- Each part is its own CMake library.
- `rules` isn't linked to SDL, so an SDL include there won't compile.
- One test reads every `#include` and fails on a forbidden one, such as the bot reaching into a fight. It's a CMake script, so it needs nothing else installed.

When nothing stops a shortcut, it gets taken. The prototype's script shows that.

### Where the parts meet

These are the only things two parts share, so they change only with your OK:

- **Vocabulary:** the design's fixed lists of effects, conditions and moments, and the shape of a card, enemy, find and discovery. Content is written in it, and the rules carry it out. If a card needs a new kind of effect, that's a change here, not a clever table entry.
- **The front of a fight and of a run:** it lists the legal Choices, applies one and returns its Events, and gives the View and the record. The screens, the dev screen and the tests all go through it.
- **Choice:** everything a player can do. Each one is a short line of text, such as `play 3 0`, `end`, `path 1` or `camp rest`. Dev-screen commands are Choices too, so a bug found there comes with its replay.
- **Event:** a card drawn, a hit and how much of it Guard took, the Light changing, an enemy dying, a find waking. Each event comes with the View just after it, so a screen never has to work out an in-between state for itself. The bot and the balance runs skip those copies.
- **View:**
  - The caver: health, Guard, statuses, Stamina, Light and the hand.
  - What's in each pile, but never the draw order.
  - The enemies, with their intentions as the lamp allows: kind and number, kind only, or nothing.
  - The map, as far as the lamplight reaches.

  What the lamp hides is left out of the View, not marked as hidden, so no screen can show it by mistake.
- **Record:** the rules version, the seed, how the run began (a normal start or a dev-screen setup), and the Choices. The version has two parts: a number we bump when the engine changes, and a fingerprint of the content tables. So a retuned card can't be forgotten.

Here's one click, from start to finish:
1. The card table turns "Pick Swing, then the Pale Crawler" into `play 3 0`.
2. The run checks that it's legal and resolves all of it: the hit, Guard, any deaths and finds, perhaps the end of the fight. It adds the Choice to the record and returns the events.
3. The screen plays the events back: the card flies, the Crawler flinches, the number floats up and the pick sound plays. Then it waits for the next click.

The bot does the first two steps and skips the playback. The game saves after every Choice, and loading replays the record without animation in a moment.

The rules know where you are: in a fight, choosing a card, at a camp. The screens only show it. In the prototype, `Stage` mixed the run's flow with animation timing.

**Keeping replays exact:**
- Only whole numbers in the rules.
- Our own small generator and shuffle, about 40 lines. The standard library's shuffle and number distributions give different results in Visual C++ and in the browser.
- One stream for each of the design's five. Each is made from the run's seed and the place it's used, so nothing done in one place changes the dice anywhere else.
- No unordered containers or unstable sorts in the rules, because their order also differs between compilers.

### How we'll test it

| Test | What it checks | When |
|---|---|---|
| Compiler and layering | `/W4` with no warnings, plus the include check | Every build |
| Contracts | The design's rules written as tests before the code, in Chapters 6, 7 and 11. They cover the starting deck, the damage sum, Guard's timing, the lamp's burn and what it shows, the statuses, and the order in which effects and moments resolve. They're yours: an AI never edits one to make it pass. | Every build |
| Engine tests | Each piece of the rules, using made-up cards, so Chapter 27's tuning can't break them | Every build |
| Content checks | Every card's text can be made, and the starting deck's matches the design word for word. Every enemy's pattern is valid, every number is in range, and the map rules hold on 1,000 seeds. | Every build |
| Golden replays | A few recorded runs must end exactly as before. When one changes on purpose, we bump the version and record it again. | Every build |
| Soak | Hundreds of seeded runs of random legal Choices, later the bot's. After each Choice it checks that the Light stays 0 to 10, no card is lost or copied, a Dark View holds no intentions, every run ends, and saving then loading gives the same state. | Every build; 10,000 runs with a flag |
| Pictures | `game --replay <record> --shots <folder>` plays a record in a hidden window with a fixed frame time. It saves a PNG after each Choice, the same pictures every time, plus `timing.txt`. These are an AI's eyes, and a quick review for you. | After changes to screens, drawing or sound |
| Balance | `balance --runs 10000` reports the win rate, where runs end, turns per fight, and how many normal fights end in the Bright. | Chapters 26 and 27 |
| Playing | You, with the dev screen to set up any fight quickly | Always |

The tests are one console program under CTest, and it finishes in a few seconds. So every AI instance can run it before it calls a job done.

### How it arrives, and who works where

It follows the design's order:
- Chapters 6 to 11: the rules, the shared headers, the first content and the tests.
- Chapter 14: `platform`, `draw` and the dev screen.
- Chapter 16: the run and saving.
- Chapter 17: the card table and the lamplight.
- Chapter 18: the full content.
- Chapters 19 and 20: sound, then pictures.
- Chapters 26 and 27: the bot and the balance runs.
- Chapter 29: settings, the expedition log and shipping.

Until Chapter 14, the window stays the dark window it is now.

The parts let a few instances work at once without touching the same files: one on the rules, one on content (Chapter 18's instance), one on the screens, and one on the bot and balance runs. Each part's tests check its own work, and the shared headers are where you keep control. I'd also keep files under about 500 lines, so an instance can read a whole file before it changes it.

**Left out on purpose:** an entity-component system, a scripting language, an event bus, plugins, threads of our own, a data-file parser and a layout engine. At 10,000 lines with one fixed layout, each would cost more than it saves.

### Decisions for you

1. **Content as C++ tables, not data files.** The compiler checks every entry, there's no parser to write, and there's nothing to load in the browser. Tuning costs a rebuild of a few seconds. Yes?
2. **A home-made test harness** of about 50 lines (`TEST`, `CHECK`, `CHECK_EQ`), rather than a test library. Nothing is downloaded, and the printed contracts read plainly. If you'd rather use a library, I'd pick doctest. Yes?
3. **SDL_ttf for text, when the card table arrives in Chapter 17.** The prototype's line font has capitals only, and card text and discoveries need a real font. SDL_ttf is SDL's companion font library and comes as a Visual C++ package like the SDL3 one. Nothing else needs a library yet:
   - This SDL (3.4.4) already loads PNG files.
   - The dev screen can use SDL's built-in debug text.
   - Sound can wait for Chapter 19, when we'll see whether WAV files are small enough for the browser.

   May I add SDL_ttf then?
4. **Gaps in the design's fixed lists,** to close before the Chapter 11 contracts:
   - The effects can't heal, which the Water Flask needs, or call enemies, which the Swarm Mother needs.
   - One Gear card (Night Eyes) and three finds (Canary Cage, Brass Compass, Lucky Carabiner) change a rule rather than act at a moment. They need a short fixed list of their own.
   - Places need a list of outcomes: heal, lose health, silver, a find, a card added, left behind or mended, and the lamp trimmed.

   Shall I draft the wording for DESIGN.md?
5. **Numbers the design doesn't give:** the caver's health (the prototype used 50), silver per fight, prices and rarity odds. The card table's layout also needs a hand limit and a limit on enemies in one fight. I'd put them all in one tuning table, with placeholders until Chapter 27. Yes?
6. **Writing it down.** Once you're happy with this, I'd put it in `docs/ARCHITECTURE.md`. In AGENTS.md I'd add the dependency rules, the test command, and two rules: the shared headers change only with your OK, and no one edits a contract to make it pass. Yes?

## Reply 2: After the Owner's Answers (Follow-Up 1)

It took 12 minutes, 10 tool uses and about 72,000 more tokens (318,000 in the session so far). It wrote `docs/ARCHITECTURE.md` (150 lines) and `docs/DECISIONS.md` (93 lines, 15 decisions), and changed `AGENTS.md` and `docs/DESIGN.md`.

---

I've written the four files you asked for. I haven't changed any code or committed anything.

**What changed**

- `C:\LCPPBBG\WITH AI\game\docs\ARCHITECTURE.md` (new): the map, with your answers applied. It covers:
  - the parts and programs: what each does, what each may use, and a rough size
  - where the parts meet
  - one Choice, from click to screen
  - keeping replays exact
  - the data files
  - the tests
  - the folders
  - which chapter brings each part
- `C:\LCPPBBG\WITH AI\game\docs\DECISIONS.md` (new): 15 decisions, each dated 2026-11-10 and each with its reason. Where you changed my proposal, the entry says what it replaced. Where you gave a reason, I used yours. You didn't give one for card text, the names, the code style, where the tuning table lives, or the shared-header rule, so for those I wrote the reason I'd give. Please check them.
- `C:\LCPPBBG\WITH AI\game\AGENTS.md`:
  - two new rules: shared headers change only with your OK, and no one edits a contract to make it pass
  - a "Code Style" section
  - a "How the Code Is Laid Out" section, which points to the three docs and lists the dependency rules
  - the test command, under "Building and Running"
- `C:\LCPPBBG\WITH AI\game\docs\DESIGN.md`: the additions below, all in "Rules for the Rules".

**Exactly what I added to DESIGN.md**

In the effects bullet, "and add a card to your hand or discard pile." became:

> add a card to your hand or discard pile; heal, up to full health; and call enemies into the fight, who join at the right-hand end, up to the most a fight can hold, and don't act in the turn they arrive.

I added two new bullets after the moments:

> - **A fixed list of perks,** for finds and Gear that change a rule for as long as you have them, instead of acting at a moment: the Dark's extra damage doesn't hit you; your hits deal a set amount more in the Dark; intentions show in full in the Dim; the map shows a set number of levels further ahead; and you survive one killing blow with 1 health, after which the find breaks. Night Eyes has the first two, Canary Cage the third, Brass Compass the fourth and Lucky Carabiner the fifth.
> - **A fixed list of outcomes for places:** heal, up to full health; lose health; gain silver; pay silver, if you have enough; gain a find; add a card to your deck (a given one, your pick of a few, or none); leave a card of your choice behind; mend a card of your choice; and trim the lamp. The rewards after a fight, and every camp, trader, cache and discovery, are made from these.

**Choices I made while writing, for you to overrule**

- **Called enemies:** the design doesn't say where they stand or when they first act, and the contracts will need it. I chose the right-hand end, with no action in the turn they arrive.
- **Tuning table:** it's `data/tuning.json`, beside the other data files, so the balance runs can change it without a rebuild.
- **Drawing namespace:** the drawing layer's namespace is `screen::draw`.
- **Folders:** the game program and the runner each get a folder, `src/game/` and `src/runner/`. Today's `src/main.cpp` moves to `src/game/` when that work starts. The contracts go in `tests/contracts/`.
- **Playback check:** in Debug builds, the screen checks its numbers against the View after each playback. A difference means an Event is missing.
- **AGENTS.md wording:** I added "If a contract looks wrong, stop and tell me." I also said to run the tests before saying a job is done.

**Two questions**

1. The moments list still says it's "for finds and Gear to hook into", but the Drip Bats and the Glowworm Swarm hook into moments too. I'd change it to "finds, Gear and enemies". Yes?
2. The caver's starting health of 50 is in DECISIONS.md and ARCHITECTURE.md, but not in DESIGN.md. I'd add it to "A Run". Yes?

One thing to know: today's `src/main.cpp` puts the braces for `if` and `while` on the same line, so it doesn't follow the new style yet. The first job that touches it can fix that.

**How to check:** `git status` shows `AGENTS.md` and `docs/DESIGN.md` as changed and the two new docs as untracked. `git diff --word-diff docs/DESIGN.md` shows exactly what I added. All four files are plain ASCII with LF line endings, and no line in AGENTS.md is over 80 characters.

## Reply 3: After the Corrections (Follow-Up 2)

It took 4 minutes, 21 tool uses and about 35,000 more tokens (353,000 in the whole session, 32 minutes in all).

---

All five corrections and both yeses are in, in the same four files. I haven't changed any code or committed anything.

**`C:\LCPPBBG\WITH AI\game\docs\DESIGN.md`**
- The moments list now says "for finds, Gear and enemies to hook into".
- In "A Run", the health bullet now reads: "**Health carries over** between fights. The caver starts with 50 health. The run ends at 0 health, ..."

**`C:\LCPPBBG\WITH AI\game\docs\ARCHITECTURE.md`**
1. **The catalog:**
   - "What the Table Means" now says the screen and the bot may read the catalog, since what's printed on a card is no secret. What's off limits is the fight beyond its View.
   - The View carries ids. Names, costs and texts come from the catalog.
   - The "May use" entries for the bot and the screen now include the catalog.
   - The vocabulary now covers the catalog's shape, and `content` loads the data files into it.
2. **"How It Arrives":**
   - It now says every chapter has something to play, and starts with Chapter 5: the skeleton. That brings the `game` program, `platform` with the callbacks and the window, and `tests` with the chapter's contract.
   - Chapter 14 is now the screen part, starting with `screen/draw` and the dev screen.
   - The dark-window line is gone. The section now ends: "Until the screen part arrives in Chapter 14, the game program shows each fight in SDL's own debug text." The `game` row says the same.
3. **Contracts:** the test table now says Chapters 5, 6, 7 and 11.
4. **Name:** the `game` row calls the program `Wickdown.exe`.

**`C:\LCPPBBG\WITH AI\game\AGENTS.md`**
- `bot` and `screen` may now use the catalog. A new paragraph after the list says what the catalog is, that both may read it, and that the fight beyond its View is off limits. The old "never reads the content tables" line is gone.
- The tests now arrive in Chapter 5.

**`C:\LCPPBBG\WITH AI\game\docs\DECISIONS.md`**
- There's a new entry after "The View": "The screen and the bot may read the catalog", with your reason. That makes 16 decisions.

**Left alone, in case you want them to match**
- AGENTS.md's build section still names `CaveDeckbuilder.exe`. That stays right until Chapter 5 renames the program.
- DESIGN.md still says the Rules for the Rules become the contracts in Chapters 6, 7 and 11. Its chapter table also has no row for Chapter 5.

**One thing for Chapter 26:** enemy patterns are in the catalog too. A bot that reads them and keeps count can work out a move the Dark hides, much as a player with a good memory can. That's fair, but it could make the Dark look easier in the balance runs than it is for people.

**How to check:** `git diff` shows every change to AGENTS.md and DESIGN.md, and the two new docs are still untracked. All four files are plain ASCII with LF line endings, and no line in AGENTS.md is over 80 characters.
