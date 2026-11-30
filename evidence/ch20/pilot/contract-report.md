# The Contract Writer's Report, Chapter 20

26 November 2026. A fresh contract writer, from `contract-brief.md`, on `pilot`. The harness's counters: 84 tool uses, about 24 minutes and 303,677 tokens. What it said, word for word:

---

The Chapter 20 contract is written, and the repository is in the state the standing orders set for a contract job. All three presets build, and all 8 checks pass in each, with the two test programs left out. `book_tests.exe` passes, with only its 4 known expected failures. `tests.exe` fails 15 test cases out of 587, and all 15 are Chapter 20's new tests waiting for their code. Nothing is staged or committed, and the game's repository is unchanged.

## What I wrote

- **Copied in unchanged:** the 57 sounds to `assets/sounds`, the 20 music files to `assets/music`, and SDL3_mixer 3.2.4's source with its license to `third_party/SDL3_mixer`.
- **`src/sound`, the new part.** Its four headers hold nothing from SDL, are listed as shared headers and are held to their hashes:
  - `Cues.h`: every cue, named as its file is (`Cue::UiClick` is "ui.click", `sounds/ui/click_01.wav`). A table, `CUES`, gives each cue's name, file and whether it loops, and a comment beside each cue says which event or screen action plays it.
  - `Sound.h`: what the screens tell to play. It has `play(Cue)` and `setMood(Mood)`, answers nothing, and keeps a missing file silent.
  - `Mood.h`: the five places and four layers, `musicFile()`, and `moodAt(place, light)`. The melody joins at 7.
  - `MixerSound.h`: the real sound. I added it because the brief asks for a test that a missing file stays silent, and that needs the real player. With `Output::Memory` it opens no audio device, `mix()` reads back what it played, and `missing()` lists the files it couldn't load.
  - The stand-ins `Mood.cpp` and `MixerSound.cpp`, which do nothing the headers say, and the part's `CMakeLists.txt`.
- **`tests/contracts`:**
  - `RecordingSound.h`/`.cpp`, the recording sound, fully written, as the recording canvas was.
  - `SoundFiles.h`/`.cpp`, which read the WAV and Ogg headers.
  - Four test files: `Chapter20CueTests.cpp`, `Chapter20MoodTests.cpp`, `Chapter20SoundTests.cpp` and `Chapter20MixerTests.cpp`.
- **Checks and build files:**
  - The include check: the tests may include the sound part's headers, and the sound part may use SDL3_mixer.
  - The contract check and its list in `tests/contracts.sha256`, rewritten with the new files.
  - `SharedHeaders.cmake`, the top `CMakeLists.txt` and the tests' `CMakeLists.txt`.
- **Docs:** short additions to `AGENTS.md` and `docs/ARCHITECTURE.md`, and three new entries in `docs/DECISIONS.md`. I didn't touch "Who Owns What".

## The 15 tests that fail, and why

- **8 mood tests:** they wait for `moodAt()`, whose stand-in returns an empty mood.
- **7 real-sound tests:** they wait for `MixerSound`, whose stand-in opens nothing and mixes nothing.
- **Already passing:** the 8 cue and file tests, the 6 recording-sound tests, and one mood test of `playsLayer()`, which is written in the header itself. The file tests confirm every file's format and every loop's length in frames, matching the delivery notes' figures.

## What I chose that the brief didn't say

- **Music isn't cues.** It's named per place and layer in `Mood.h`.
- **Who plays what:** the screens play each event's cue as the event's beat starts. The sound part can't see the rules' events.
- **Heavy hits:** a hit on an enemy whose parts add up to 10 or more plays `combat.hit_heavy`.
- **A hit that costs no health** plays `combat.hit_blocked` on an enemy and `combat.blocked` on the hero.
- **An enemy's move** plays the cue for its kind of move, and the Guard it gives plays nothing more.
- **Silent events:** Gear's Played, DrawPileRefilled and a falling status play nothing. Discovered and StaminaChanged play nothing either.
- **The lamp out:** `lamp.out` plays instead of `lamp.down` when the Light falls to 0.
- **A Bleed's damage** plays `status.bleed_tick`.
- **The run's cues** go by which way silver, health and the lamp change.
- **Ambience:** each zone's plays at every Light, the boss's fight uses the deep's, and the title has none.
- **The hiss follows the Light:** 100% from 7, 71% at 4 to 6, 50% at 2 and 3, 32% at 1, and off at 0. That follows the Sound Engineer's 3, 6 and 10 dB steps. It changes at once, covered by the lamp's own cue.
- **The flicker** plays in the Dim, every 2.5 to 6 seconds, from the sound's own random numbers.
- **Layers** play on or off at the Composer's own levels, fading over a second.
- **The title** plays at full Light until Chapter 21, with no hiss.
- **Starting volumes** are 80 for effects and 60 for music, as a constant.
- **`play()` ignores a loop's cue.** Setting the mood the sound already has changes nothing.

## What I left for the builder

- The SDL3_mixer CMake build (WAV and stb_vorbis only), and copying its DLL next to the programs.
- `MixerSound` and `moodAt()` behind the headers.
- The game making the real sound and handing it to the screens.
- The screens playing cues as `Cues.h` says, and setting the mood from the shown Light.
- The screens' own tests with `RecordingSound`.

## What the contract should settle but couldn't

- **The event-to-cue mapping is only comments.** A testable screen function, such as a `cueFor(event, catalog)`, would hold it to the rules.
- **The real-sound tests haven't met real code.** Their timings (200 ms to be heard, a one-second fade) are reasonable but unproven.
- **The speakers output can't be tested** without speakers.
- **Out of scope:** how screens receive their Sound, the volume settings (Chapter 29), and the title's own lamp (Chapter 21).
- **`.gitattributes`:** git's `text=auto` detects the WAV and Ogg files as binary now. Marking `*.wav` and `*.ogg` as binary explicitly would be safer.
- **The chapter numbers disagree.** `docs/DESIGN.md` and `docs/ARCHITECTURE.md` still put the sound in Chapter 19 and the art in Chapter 20. I left them as they are.
