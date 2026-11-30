# src/words

## What It Does

The words part, from Chapter 28: the words a player is told that the
screens and the runner's show both say, written once, in the namespace
`words`, and the Field Journal, `words::Journal`, which is what those words
know of the enemies the caver has met and seen. Until Chapter 28 the show
copied the screens' words; now both use these, as `docs/WORDS.md` says, and
the Field Journal's rules are in `docs/JOURNAL.md`. Its two headers are
shared headers, so they change only with the owner's OK.

The words the screens and the show say alike are in `Words.cpp`, which
the screens' tips and the show both call, so neither has its own copy, and
the words Chapter 28 adds, the bands, what changed the Light and what a mend
makes, are in `Told.cpp`, with, from Part 5's review, why taking no card
can be the better choice, `skipWords()`, which the reward's screen and the
show had a copy each of before. Both name what a View's ids and an event's by and
id name through `Naming.h`, the part's own, which nothing outside it
includes, and which names a status for `Moves.cpp` too. The Field Journal,
what `noteFight()` meets and sees and the journal as the settings' save
holds it, is in `Journal.cpp`, and what a move does, `moveWords()`, which
the journal's screen and a seen move's tip both say, in `Moves.cpp`.

The screens say these words, the card table's tips, the enemies' names, the
map's labels, the bands beside the Light, what changed it and a camp's
mends among them, and so does the runner's show, which copies none of
them; the game keeps the journal, notes each choice in it, and hands the
card tables it.

## What It May Use

The rules' Views, `rules/View.h` and `rules/RunView.h`, `rules/Choice.h`,
`rules/Event.h` and the vocabulary, the catalog among it, as the include
check allows: no front, so its words never tell what a View doesn't show,
and no content, SDL, screen or file. The screens, the runner, the game and
the tests may use it.

## Where to Start Reading

`Words.h`, with `docs/WORDS.md`, then `Journal.h`, with `docs/JOURNAL.md`,
then `Words.cpp`, `Told.cpp`, `Naming.h`, `Moves.cpp` and `Journal.cpp`.

From Chapter 30, the card table's first-turn help and aim line are the
words part's too, `playHelp()`, `nextMoveHelp()` and `aimWords()`, in
`Help.cpp`, which the card table draws, saying nothing of its own, as
`docs/WORDS.md` says.

## Its Files

- `CMakeLists.txt`: the words part's library.
- `Help.cpp`: from Chapter 30, the card table's help lines and aim line.
- `Journal.cpp`: the Field Journal, carried out.
- `Journal.h`: the Field Journal. A shared header.
- `Moves.cpp`: what a move does, in words.
- `Naming.cpp`: the part's own names, carried out.
- `Naming.h`: the names of a move, of what an event's id names and of a
  status, and a sentence's capital, which `Words.cpp`, `Told.cpp` and
  `Moves.cpp` share.
- `Supplies.cpp`: from Chapter 31, what the pack holds, what packing does
  and a card packed.
- `Told.cpp`: where the lamp's bands begin, what changed the Light, what
  a mend makes of a card, and why taking no card can be the better choice.
- `Words.cpp`: the words the screens and the show both say, carried out.
- `Words.h`: the words a player is told. A shared header.
