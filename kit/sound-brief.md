# Sound From What the Player Sees

For a game's sound: a contract whose names are the files' own, a builder
who plays each sound at its moment, and an order for whoever makes the
files. Made from the briefs and orders in Chapter 20 of *Building C++
Games with AI*, with their game details turned into blanks.

---

For the contract brief:

> Write the contract for the sound part, which plays [the game]'s sounds
> and music from what happens in it. [The files are in [where] / are
> still being made, so a missing file stays silent.] Sound never changes
> a game, so nothing in [the rules] may know it exists.
> - [Cues.h]: every cue, named as its file is, with what plays it.
> - [Sound.h]: what the screens tell to play, as they tell [a canvas]
>   what to draw, so a test can hand a screen a sound that keeps what
>   it's asked, and check it with no speakers.
> - [Mood.h]: how the music follows [the number the player sees].
>
> Then write the tests: every cue has its file and every file is a
> cue's, a missing file stays silent, the mood follows [the number] at
> each level, and the recording sound keeps each request in order.

For the builder's brief:

> Play each cue at its moment: [as a screen shows its event, as each
> choice is made, and for the buttons], through one function the screens
> share, with tests. Its random numbers are its own. Add no sound files
> of your own.

For the order, in the form its maker takes work:

> [The game, in a paragraph, and what matters most.] Make [a few] first,
> as a test, and the rest once I've listened. [When each plays, with the
> real timings.] [The formats, and each file's name, from the code's
> list.] Say what you chose, what you couldn't check and where everything
> came from, so I own the work outright.

---

- One list of names, in the code, the order and the files, held
  together by a test. A name that matches nothing is silence.
- A test can say a sound played at its moment, never that it sounds
  right. Have each sound written alone to a file, and listen.
- Delivery is not acceptance. Write what you hear in a listener's words,
  such as "too quiet" or "these two sound the same".
