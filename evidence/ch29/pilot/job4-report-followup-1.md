# Job 4's Builder's Follow-up, Chapter 29

29 November 2026. The same builder, sent back to make the Dim and the Dark darker, near the first build's. The lead looked at the new pictures and committed the job on its branch. The harness's counters for the follow-up: 21 tool uses and about 31 minutes; its token count, 430,016, is the whole session's. What it said, word for word:

---

The Dim and the Dark are now near the first build's darkness, and the Bright is unchanged, pixel for pixel. `.\check.ps1` passed on all four presets (windows-debug, windows-release, windows-asan and web) and the browser check in Edge, in 24 minutes at 4 processors. Nothing is committed.

## What changed

- **The Dim and Dark rows of `LIT`** (`src/screen/draw/Lamplight.cpp`), as the light left in the middle of the screen:

  | Light | Before this change | Now |
  |---|---|---|
  | 3 | 60% | 48% |
  | 2 | 55% | 40% |
  | 1 | 50% | 34% |
  | 0 | 45% | 28% |

  - The dark at the edges still closes in as the Light falls; the corners are about 3% at Light 0.
  - The Bright's rows are as they were.
- **The lamplight tests** (`tests/canvas/CanvasDrawTests.cpp`):
  - The new case now expects 35 to 45% in the middle at Light 2, and 25 to 30% at Light 0, with the Dark darker than Light 1.
  - The older case's floor for the Dark's middle drops from 40% to 20%.
  - Run against the previous rows, the updated case failed as it should (Light 2 gave 55%, Light 0 gave 45%); it passes on the new ones.
- **Documents:** the new figures went into the 29 November entry in `docs/DECISIONS.md`, with the reason for the change, and into both READMEs. No first comment changed, so the map stays as it was.

## What the pictures show

- **The Bright is unchanged:** all seven Bright table pictures match my first round exactly, and the ten run-screen pictures (title, map, camp and the rest) match the pre-Job 4 build.
- **Only three pictures differ from my first round:** the Dim, the Dark and the practice fight at turn 4.
- **Silhouettes:** at Light 0 the caver and the moths are clearly black shapes against a dim cave.
- **The Dim:** at Light 2 the moths are dimmed rather than black. They are a little faint against the darker cave but still read. If you want them plainer, `DIM_TINT` in `TableLamp.cpp` can go up.
- **Words, bubbles and health bars** read as before, since they're drawn over the lamplight.
- **Beside the first build,** the Dim and the Dark now look about as dark as its pictures.

The shade and the stale comments in other jobs' files are left as you asked.

Files are in `%TEMP%\wickdown-job4`:
- `pairs` – before beside after, with `_small` copies, `compare.txt`, and `13_lamp_plates.png` comparing the lamp plates
- `pairs-first` – the first build beside after
- `pairs-1` and `pairs-first-1` – my first round, kept for comparison
