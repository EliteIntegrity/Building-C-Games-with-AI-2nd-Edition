# The Fronts Writer's Report, Wickstand's Chapter 15

26 November 2026. A fresh contract writer, from `fronts-brief.md`, on `main`. The harness's counters: 116 tool uses, about 20 minutes and 292,441 tokens. What it said, word for word:

---

I've written both fronts and their tests, wired the sound and the art into the game, and added both fronts to the contract. The game looks and sounds as before, and no golden fingerprint changed. Nothing is staged or committed.

`.\check.cmd` ended: **"check: all 3 presets built, and every check passed with each"**, exit code 0. I also ran the game for four seconds with the dummy sound and offscreen video drivers, and it started its speakers without complaint.

**What I wrote**
- **The sound's front, `src/sound/sound.h`.** Each sound has a name, with a comment saying what starts it:
  - one name for each row of the design's table, and two for a row with two sounds (a bat's shriek and its mate's; the tick and the three notes; the two blips);
  - the drip, the drone and the lamp's hiss, 24 names in all.

  Each frame the sound hears a `Hearing`, which `hearingOf(flow)` copies out of the flow. `setOn` turns it off and on, `render` fills a buffer as before, and `soundAlone` makes one sound by itself, for the sounds tool. Behind it, today's sound is still silent.
- **The art's front, `src/art/art.h`.** It names 26 pictures: the shapes (disc, ring, two glows, the vignette), the floor and rock tiles, the remains, two bones and the glowcap, the heart, spark and skull, and an icon for each upgrade. `drawPicture` draws any of them at the size the look asks for. `drawLetter` draws each letter of the font with its edge, `hasLetter` says which characters have one, and `textWidth` measures a line. For now every picture is a plain white box.
- **The program.** The app opens the speakers in new files, `src/app/speakers.h` and `.cpp`, and feeds them the sound's samples from SDL's thread. Each frame it hands the sound what happened, under the speakers' lock. If no speakers open, the game plays on in silence. The look turns every picture into a texture as it starts but draws none of them.
- **The flow's moments.** To hear the menus, the sound needs the flow's moments, and they didn't exist. So `flow.h` now has a `Moment` list and `moments()`, and the flow notes a card moved and a card taken.
- **Tests.**
  - `tests/sound_front_tests.cpp`: every sound in the design has a name, each plays by itself, the same hearings make the same samples to the bit, a sound turned off goes silent and starts nothing it hears, and the hearing matches the flow.
  - `tests/art_front_tests.cpp`: every picture has a name and an icon for each upgrade, each picture comes out at the size asked for, and the font's letters, edges and widths are right.
  - `tests/flow_card_tests.cpp`: one new test of the moments.
- **Documents.** I updated `AGENTS.md` and `docs/ARCHITECTURE.md`, and added decision 20 to `docs/DECISIONS.md`.

**What I chose that the brief didn't say**
- **The tests are in the contract too.** The brief named only the two fronts. As with the rules, I added the two files of tests so a builder can't weaken them. The check now treats any file ending `_front_tests.cpp` as a contract file. To undo this, drop two lines from `tests/contract.txt` and that pattern from `tests/contract.cmake`.
- **The same samples however they're split.** The sound's output must not depend on how SDL splits its requests, since that varies between machines. Every sample stays between -1 and 1.
- **Turning the sound off.** It fades to exact silence within a tenth of a second. Anything that happens while it's off is ignored, so turning it back on doesn't bring a burst of old sounds. Only `setOn` turns it off and on; the sound-off and sound-on moments are for the look's note.
- **What the sound hears.** Besides the events and moments: the run's stage, whether it's held, where the caver is (for left and right), its health and most health, and the oil left, falling evenly over the ten minutes.
- **Which pictures get names.** I followed the architecture's list for the art, plus the shapes. The caver, creatures, stalagmites and the floor's pebbles and cracks are drawn by the look from those shapes, as the prototype did. A picture of its own for any of them would mean changing the frozen front.
- **Picture sizes and the font.** Any size from 1 to 1,024 pixels a side, and at 8 or more a side a picture must show something. The font has exactly the prototype's characters; small letters draw as capitals and missing ones as a question mark.

**What the two builders should know**
- **The M key does nothing yet, and there's no save.** The flow ignores M, nothing ever turns the sound off, and the pause screen doesn't exist, so the pause, resume and sound on/off moments are never noted. Making M work and writing the save that remembers it is a flow job that hasn't been briefed. Until then the sound builder can try muting only through `setOn` in a test.
- **The heal and the drip have nothing to start them.** The rules have no glowcaps and report no drips. The recipes can be written now, but they won't play until a rules brief adds those events to the contract.
- **Hot Wick reports every step.** A creature hurt by Hot Wick produces an event every step, so the sizzle needs thinning out.
- **For the sound builder:**
  - The front hides everything inside one private struct, so recipes and voices can be added without touching the header.
  - Events heard while the sound is off must leave no trace at all, including the chime's climb up the scale.
  - One test renders a sample at a time over two busy seconds, so keep the mixing quick in the Debug and AddressSanitizer builds.
- **For the look builder:**
  - The picture sizes are the look's own, in a table in `src/look/look.cpp`, set to the prototype's for now.
  - Textures are made in the byte order `art.h` sets out, in `textureOf`, so the art and the look agree on colors.
  - The look still uses SDL's small font. `hasLetter` and `textWidth` are there for the planned test that every word fits its place in the real font.
  - Your own test files need names that don't end in `_front_tests.cpp`, or the contract check will claim them.

To check: run `.\check.cmd`, or the new tests alone with `out\build\windows-debug\tests.exe --test-case="*picture*,*letter*,*text*,*sound*,*hearing*,*moment*"` (the dummy sound and offscreen video drivers are set inside the tests).
