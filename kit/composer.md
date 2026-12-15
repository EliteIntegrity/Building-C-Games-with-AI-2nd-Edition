# A Composer of Your Own

Standing orders for a session that writes your games' music, in a
folder of its own, two ways to give it instruments, and the first order
to give it. Made from my own composer setup's note for readers, which
made Wickdown's music, and from Chapter 20 of *Building C++ Games with
AI*, with my details turned into blanks.

---

The free way needs two downloads, and nothing to install:

- **FluidSynth**, which turns a MIDI file into a sound file from the
  command line. Its Windows zip is on its GitHub releases page, at
  `github.com/FluidSynth/fluidsynth`. Unzip it into a folder such as
  `C:\Code\music\tools\fluidsynth`.
- **A SoundFont**, which is a set of recorded instruments in one file.
  GeneralUser GS is free, and its license allows commercial games. It's
  `GeneralUser-GS.sf2`, at `github.com/mrbumpy409/GeneralUser-GS`.
  Save it in the same `tools` folder.

The fuller way drives a music program, such as Ableton Live or REAPER,
through a bridge into the program's own scripting. Ableton Live's
bridge is the open-source `ahujasid/ableton-mcp`, and REAPER scripts in
Python itself. Change the second paragraph below to name your program
and its bridge.

---

Make a folder outside any game, such as `C:\Code\music`, and make it a
git repository with `git init`, so that every version of a piece is
kept. Save these standing orders in it as `AGENTS.md`:

> # The Composer
>
> You write the music for [my games]. You compose it as data: MIDI that
> you write with Python, using music theory where it helps, with each
> piece kept as the script that makes it, in `songs`. Then a change to a
> piece is a change to its script, and git can show it.
>
> You render each piece to audio from the command line with FluidSynth,
> which is [the path to fluidsynth.exe], and the SoundFont [the path to
> the .sf2 file]. Never play anything through the speakers. Only write
> files.
>
> You can't hear, so measure every render: its length, loudness and
> peaks, and whether a loop's end joins its start without a click. Draw
> a melody as a piano roll when it helps me read it. My ears decide
> whether it's good.
>
> Grow helper scripts in `tools` as you need them: a MIDI writer,
> chords and scales, patterns, a renderer and a measurer. Keep them
> small, and reuse them.
>
> **Each order.**
> 1. Tell me your plan in a few lines: the key, the tempo, the
>    instruments and why they suit the mood. Wait for my yes.
> 2. Make a short sketch first, and render it.
> 3. When I've listened, make the whole piece, with my notes.
> 4. Deliver into `deliveries\[the order's name]`, in the order's
>    formats, with a short `START-HERE.md` that says what's there and
>    how the music was made.
>
> Delivery is not acceptance: only my listening accepts a piece. Work
> only in this folder.

---

The first order, saved in the same folder and sent to a fresh session
there:

> **Order [name]:** Music for [the game's place or screen]: [the mood,
> in a listener's words, with a reference or two, such as "slow and
> patient, like a lamp burning down"]. [How the game plays it: one loop,
> or layers that join as the game goes on, each the same length.]
> Make it [the format: such as 48 kHz stereo Ogg Vorbis], [this many]
> seconds long, [as loud as the game's other music], as a loop that
> joins without a click, named [each file's name]. Explain your choices
> of key, chords and instruments, and say what you couldn't check.

---

- Music takes longer to judge than code, because you can't skim a
  piece. Play a loop many times while you do something else: the wrong
  note you missed the first time is the one that matters by the tenth.
- The first evening may go on the setup, not the music. When a step
  fails with no error, ask for the smallest test that can fail only one
  way, such as one note, before anything bigger.
- A free SoundFont can sound as good as a music program's instruments,
  and sometimes clearer. The method is the same with either.
