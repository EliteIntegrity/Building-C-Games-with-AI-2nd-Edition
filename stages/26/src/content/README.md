# src/content

## What It Does

The content part, in the namespace `content`, loads the data files in
`data/` into the catalog and the tuning, checks every entry against every
rule in `docs/DATA.md`, and hands over either the catalog or a list of
clear problems, each in the words `docs/DATA.md` gives. It has no game
logic. It also takes the data's fingerprint, the rules version's second
part, so a save made before a card was retuned says so.

The game, the runner and the tests all load the data from `data/`, whose
path CMake builds into them as `DATA_DIR`, so a change to a data file shows
the next time any of them starts, with no build. If the data files have
problems, the game lists them all in place of a fight, and the runner
prints them and stops.

## What It May Use

The vocabulary and the hash in `rules`, and nlohmann/json, as the include
check allows. Nothing else of the rules, and no SDL.

## Where to Start Reading

Start with `Load.h`, the part's front, and then `Load.cpp`, which reads the
six files and hands each to its reader. The readers are declared in
`Read.h`, one file of code for each data file, with `Effects.cpp`,
`Triggers.cpp` and `Outcomes.cpp` for the pieces they share. `Fields.h` and
`Words.h` hold what every reader uses, and `Text.cpp` checks a card's text
against its effects. `Fingerprint.h` is the data's fingerprint.

## Its Files

- `CMakeLists.txt`: the content part's library.
- `Cards.cpp`: the reader of cards.json.
- `Discoveries.cpp`: the reader of discoveries.json.
- `Effects.cpp`: the readers of effects.
- `Encounters.cpp`: the reader of encounters.json.
- `Enemies.cpp`: the reader of enemies.json.
- `Fields.cpp`: the helpers every reader shares.
- `Fields.h`: the helpers every reader shares, and ObjectReader.
- `Finds.cpp`: the reader of finds.json.
- `Fingerprint.cpp`: the data's fingerprint, worked out.
- `Fingerprint.h`: the data's fingerprint.
- `Json.cpp`: reading a data file's JSON.
- `Json.h`: a data file's JSON, with every field named twice.
- `Load.cpp`: loading the six files.
- `Load.h`: the part's front: the catalog and tuning, or the problems.
- `Outcomes.cpp`: the reader of a discovery's options and outcomes.
- `ProblemText.cpp`: a problem as a line of text.
- `ProblemText.h`: a problem as a line of text.
- `Read.h`: the readers of the data files.
- `Text.cpp`: checking a card's or a find's text against its numbers.
- `Triggers.cpp`: the readers of triggers and perks.
- `TuningFile.cpp`: the reader of tuning.json.
- `Words.h`: the fixed words the fields may take.
