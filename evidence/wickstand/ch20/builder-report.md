# The Builder's Report, Wickstand's Chapter 20

26 November 2026. A fresh builder, from `brief.md`, in `wickstand-sound` on the branch `sound`, one of three builders working at once from Chapter 15. The harness's counters: 92 tool uses, about 29 minutes and 298,617 tokens. What it said, word for word:

---

I've built the sound: every sound the frozen front names, the cave's echo, a mixer that never clips and a sounds tool. At the end, `.\check.cmd` said **"check: all 3 presets built, and every check passed with each"** and exited with 0. No golden run's fingerprint changed, and nothing is staged or committed.

**What I built** (all new files except `src/sound/sound.cpp`, which now just hands work on):
- **The voices and echo** (`src/sound/synth.h/.cpp`): the prototype's code, computing the same thing sample for sample. Each voice now has its own noise; with the prototype's shared noise, the output changed with how the frames were split.
- **The whoosh** is still exactly the prototype's. I built the prototype's own code (branch `prototype`, d49a7af) in a scratch program and took three fingerprints of it, one per pitch; Release and Debug gave the same ones. A test pins them.
- **The recipes** (`src/sound/recipes.h/.cpp`): the prototype's, plus four new ones: the mate's longer shriek, the whoomp, the higher resume blip and the lamp's sputters. Elders' squelches are deeper and longer, and an elder's big spark adds a low note to the chime.
- **The drone and lamp hiss** (`src/sound/bed.h/.cpp`): the prototype's drone, now swelling differently in each ear. Its old clock froze after about 8.5 minutes, so it now runs off the sample count. The hiss flickers more as the oil runs low.
- **The mixer** (`src/sound/desk.h/.cpp`): voices stay in the order they started, and the turn-off fade ends exactly at silence. Instead of the prototype's peak rounding, a limiter turns the whole mix down for a moment, so nothing goes over 0.89.
- **The soundscape** (`src/sound/scape.h/.cpp`): turns each frame's events into sounds, panned by place, up to three of one sound per frame, each extra one softer and 7 to 20 ms later. It also runs the chime's 13-step scale and the heartbeat timing.
- **My tests** (`tests/sound_recipe_tests.cpp`, 6 cases): whoosh fingerprints; every sound plays, isn't silent, stays under the limiter and dies away; the sizzle is thinned; the three-together and 48-sound limits; heartbeat timing; and a busy stretch never clips.
- **The sounds tool** (`tools/sounds.cpp`): I added its target to `CMakeLists.txt` with your OK and changed nothing else there. New test files need no change, since the test list picks them up by folder.

**What I chose:**
- **Hot Wick's sizzle** starts at most every 0.28 to 0.42 s while anything burns, louder the more creatures burn, and placed where they are.
- **Chord, rumble, strike, fall, win, tick, notes and both blips** start at most once per frame, since a second copy is only louder.
- **"48 sounds"** means 48 started sounds, with a cap of 64 voices for speed; the prototype had 48 voices in all.
- **The heartbeat** stops while the run is held. **The hiss** is low on the title and dies over 2.6 s after a fall; the drone softens on a win.
- **The levels:** in a deliberately overloaded 5 s test, the mix peaked at 0.98 and the limiter turned it down by 9% at most. In the real busy minute the loudest sample is 0.51, so the limiter never acts there.
- **Speed:** the sound's tests take about 1.0 s in Debug and 2.3 s under AddressSanitizer. The whole test program went from 2.9 to 3.8 s in Debug and from 6.5 to 8.6 s under AddressSanitizer. In the first check everything ran 3 to 10 times slower, my changes or not, because the other builders were compiling at the same time.

**Where the WAV files are:** `C:\LCPPBBG\WITH AI\wickstand-sound\out\build\windows-release\sounds`, with a Debug copy under `windows-debug\sounds`.
- `01_whoosh.wav` to `24_lamp_hiss.wav` are each sound alone.
- `ambience.wav` is a minute of drone and hiss with the oil running out. The tool mixes in drips every 1 to 4 s, though the game doesn't play drips yet.
- `busy_minute.wav` is seed 7 lit, then skipped to 2:15 with two levels of Hot Wick, so it includes the first ring. Run it again with `sounds.exe [folder]`.

**For you to decide:**
1. **Drips and the glowcap heal make no sound in play yet,** because the rules don't report either. The recipes are ready, and each needs one line in the soundscape once the rules report them. I recommend waiting rather than making drips up in the sound. Yes or no?
2. **The bat's swoop has no sound,** since the design's table gives it none. I recommend leaving it that way, since the squeak already warns. Yes or no?
3. **The whole mix is about as quiet as the prototype's,** around -28 dBFS (RMS) in busy play. Whether it sounds right needs ears, so please listen.

**For `AGENTS.md` and `docs/`, once merged:**
- **Tools:** `sounds.exe` is built in Debug and Release but not in `windows-asan`, whose preset builds only `tests` and `replay`.
- **The sound's folder** holds `synth` (voices and echo), `recipes`, `bed`, `desk` and `scape`.
- **Speed:** the sound's sample loops run on local copies of their state, because Debug and AddressSanitizer builds are slow at reading fields.
