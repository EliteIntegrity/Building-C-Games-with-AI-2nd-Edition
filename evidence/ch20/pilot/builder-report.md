# The Builder's Report, Chapter 20

26 November 2026. A fresh builder, from `brief.md`, on `pilot`. Its follow-up is in `builder-report-followup.md`. What it said, word for word:

---

I built Chapter 20's sound, and at the end `.\check.ps1` said:

```
check.ps1 passed: every preset built, and every check passed in each: windows-debug, windows-release, windows-asan.
```

Nothing is staged or committed. No contract file changed: not `tests/contracts`, the four shared sound headers, `docs/DATA.md`, `src/rules`, `third_party` or `assets`. Nothing in the rules knows about sound. I checked the game only by starting it hidden and silent; it ran for 6 seconds without trouble. Nobody has heard it yet, so it needs a listen.

## What I built

- **SDL3_mixer, built with the game.** `src/sound/CMakeLists.txt` builds it from `third_party` as a static library with only its WAV and Ogg Vorbis decoders (Ogg through stb_vorbis); configuring prints `enabled: vorbis_stb wave`. It keeps its own warning level (`/W2`), so `/W4 /WX` stays on our code only.
  - The top `CMakeLists.txt` now builds C as well as C++, and the AddressSanitizer build leaves `/RTC1` out of the C code too.
  - `tests.exe` now needs `SDL3.dll`, so it depends on `runtime_dlls`.
- **`moodAt()`** in `Mood.cpp`, and **the real sound** behind `MixerSound.h`, in `MixerSound.cpp` and the new `MixerParts.h/.cpp`:
  - Each one-shot gets its own track, so the same cue can play over itself.
  - A place's four music layers start and loop together and never stop while that place plays; a layer joining or leaving only fades, so they stay in step.
  - Each ambience has its own track, so one fades out as the next fades in.
  - The hiss changes at once and stops at 0.
  - The flicker waits 2.5 to 6 seconds before each one, the first included.
- **One shared cue function**, `screen::eventCue()` in `src/screen/EventCue.h`. `tests/screen/EventCueTests.cpp` holds it to the comments in `Cues.h`. One test checks that every cue except the screens' own, the flicker and the loops comes from some event, and that no event plays those.
- **Cues at their moments:**
  - On the card table, each event's cue plays as its beat comes.
  - On the run's screens, the run's own events play as each choice is made, through `screen::run::RunCues`.
  - Buttons everywhere play `UiClick`. A card picked up or put back plays `UiPickUp` or `UiPutBack`. The fight log, dev screen and expedition log play `UiPage` as they open or turn a page.
  - Screens get the sound through a small base class, `screen::Audible`; a screen that hasn't been handed one plays silence.
- **Moods every frame:** the title's at full Light; in a run, the place where the hero is, at the Light the table shows in a fight and at the lamp's level elsewhere.
- **Volumes:** the title has − and + buttons for effects and music, in steps of 10, and the game keeps them between runs in `saves/settings.txt`.
- **Tests:** new ones in `tests/screen` (EventCue, ScreenSound, `run/RunSound`, `table/TableSound`) and `tests/sound/MixerSoundTests.cpp`.
- **Other files:** `RunGame.cpp` was at 498 lines, so its save code moved unchanged into `RunGameSaves.cpp`, and the sound wiring is in `RunGameSound.cpp`. `AGENTS.md` now says how SDL3_mixer is built, how the screens play, and where the volumes are kept.

## What I chose
- **Skipped cues:** events the table finishes at once (when the player presses during a playback), or whose beats come more than 250 ms late (for example while the log is open over the table), play no cue. This stops bursts of sound.
- **The run's own events after a fight** (such as the silver won) play when the fight's end screen shows, not while the table is still playing out the last blow.
- **Practice fights** play the upper caves' music at the table's Light; their fight-choice screen plays the title's.
- **Level 0** (above the cave) counts as the upper caves. The run's end screen keeps the place's mood.
- **Table clicks:** the Fight Log button plays only the log's `UiPage`, not a click as well. Opening a pile clicks, and so does Ctrl+Z, as Undo does.

## Decisions for you
1. **`MixerSound.h` has no way to change the volumes**, but the brief asks the title to change them. I didn't touch the shared header. Instead, the sound part's own `src/sound/Volume.h` offers `setVolumes(MixerSound&, effects, music)`, which only the game uses. It reaches the sound's private parts through a list of live sounds kept in `MixerSound.cpp`, which is a workaround. My recommendation: add a `setVolumes(int effects, int music)` member to `MixerSound.h`, and I'll delete `Volume.h` and that list. Yes or no?
2. **The AddressSanitizer tests are slow:** `tests.exe` took 489 s there (91 s in Debug, 5 s in Release). The sound tests account for only about 7 s of that; the slow ones are older data-loading tests. `AGENTS.md` still says the whole check takes about 40 seconds.
3. **`docs/ARCHITECTURE.md` gives the sound part 500 lines;** it's now about 1,400, and the contract's `Cues.h` and `Mood.h` are about 410 of those.
4. **I left "Who Owns What, in Part 3"** in `AGENTS.md` as it was, as you asked, and made no `docs/DECISIONS.md` entries; the choices above are in this report instead.
