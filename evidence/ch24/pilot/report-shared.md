# The Shared Builder's Report, Chapter 24

27 November 2026. A fresh builder, from `brief-shared.md`, on `pilot`, while the web builder worked in `pilot-web`. The harness's counters: 117 tool uses, about 38 minutes and 328,848 tokens. What it said, word for word:

---

`.\check.ps1` failed, as expected at this stage: "check.ps1 FAILED: the windows-debug preset failed, as shown above, and nothing after it was run." The only failure in it is `tests`, with 659 of 668 cases passing. The 9 that fail are all the web builder's: the 2 cases of the pictures' copies and the 7 of the download check. Every other check in that preset passed.

Because `check.ps1` stops at that first failure, I also ran the release and AddressSanitizer presets the way `AGENTS.md` says for a contract job, leaving out only those 9 cases. Both built without warnings and passed everything: all 12 checks, `tests` 659 of 659 and `book_tests` 193 of 193. The AddressSanitizer build reported no memory errors.

## What I changed (nothing staged)

- **The assets on Windows:** the new `src/platform/Assets.cpp` replaces the stand-ins. Every asset is ready, `wantAsset()` does nothing, and `loadPicture()` reads the PNG with `SDL_LoadPNG()`. I deleted `src/platform/Chapter24StandIns.cpp`, as the brief and the file's own comment say. It's still in git if you want it back.
- **The drawing layer** (`SdlPictures.cpp`, `SdlCanvas.h`, `SdlCanvas.cpp`):
  - Every picture is read through `loadPicture()`.
  - A picture it couldn't load is tried again the next frame it's drawn in, at most once a frame.
  - Each frame, `startFrame()` lets go of any picture not drawn in the 600 frames before (`PICTURE_FRAMES`), with its halvings.
- **The sound:** the new `src/sound/MixerFiles.cpp` holds the file handling, which kept `MixerParts.cpp` under 500 lines.
  - Every cue and the title's music are asked for as the sound is made.
  - `setMood()` asks for the named place's music and the next place's.
  - Each file is opened once it's ready, and a place's four layers only once all four are.
  - `setMood()` and `play()` both open whatever has become ready. Music that arrives late starts fading in, and so does an ambience; the hiss and the flicker also start if the mood wants them.
  - `missing()` keeps its old order. The sound now links `platform`.
- **Documents:**
  - `docs/WEB-CHANGES.md` has a "What it became" under each of entries 1 to 3.
  - Updated: the platform, drawing and sound READMEs, `ARCHITECTURE.md`, `DECISIONS.md` (one corrected line and a new entry), `HANDOFF.md` (99 lines) and `AGENTS.md`'s line for the views check (199 lines).
  - The map is written again.

## Tests written before the changes

- The contract's asset cases in `tests` and all 3 in `canvas_tests` failed first and now pass.
- **Views check:** `tests/CheckViews.cmake` now fails on SDL's picture-reading functions anywhere outside the platform, including the drawing layer. It failed on `SdlPictures.cpp` before the change. It isn't a contract file, but it is a standing-order check, so you may want to look at it.
- **Canvas:** the new `tests/canvas/CanvasKeptTests.cpp` checks that a missing picture is tried once a frame, which failed first, and that a picture drawn every frame is never let go.
- **Sound:** no test can reach the asking and waiting on Windows. The tests may only include `MixerSound.h` and `Assets.h`, and on Windows every file is ready and asking does nothing. So I added one guard test to `MixerSoundTests.cpp`: the boss's music plays at once even when no place before it was named. I also built a throwaway harness, `out/ch24/sound_try`, which runs the real sound against fake assets that become ready only when it says. All 21 of its checks pass, including the title's music staying silent with 3 of 4 layers ready, then fading in, and a flicker that arrives late.

## Windows plays as before

- No record or hash file changed, and the runner check replays every golden record to its hash.
- I mixed a fixed sequence of cues and moods into memory before and after the change, and the samples' hash was identical. The sound opens every file as it's made, in the same order as before.
- Six pictures drawn at four sizes gave the same pixels before and after. I sampled every fifth pixel across and down.

## Two choices beyond the brief's words (both in `DECISIONS.md`)

- **Once a frame:** a missing picture is tried at most once a frame, so on Windows a missing file isn't opened again every time it's drawn in a frame.
- **The named place's own music:** `setMood()` also asks for the named place's own music. Without that, a run carried on in the deep would never ask for the deep's music.

## What the web build must do to use it

- **Its own side of the assets:** give the browser's side of `assetReady()`, `wantAsset()` and `loadPicture()` in place of `src/platform/Assets.cpp`. Either wrap that file in `#ifndef __EMSCRIPTEN__`, or list its own file instead in the web's branch of `src/platform/CMakeLists.txt`.
- **The sounds and music:** the paths asked for are `<ASSETS_DIR>/<cue file>` and `<ASSETS_DIR>/music/<place>/<layer>.ogg`.
  - A file must be in the page's file system at that path before `assetReady()` says yes, because SDL3_mixer opens it by path.
  - `wantAsset()` must start the fetch once.
  - Nothing else is needed for the sound.
- **The pictures:** the canvas calls `loadPicture("<PICTURES_DIR>/<name>")` once a frame for each missing picture that's drawn, so that call must be cheap while the picture isn't ready.
  - While it isn't ready, it should ask for it and return nullptr.
  - Once it has arrived, it should return the copy from `assets/web/pictures` that the browser decoded, as an `SDL_Surface` in any format.
- **What's left to pass:** the copies and the real measuring script, which will turn the 9 failing cases green.
