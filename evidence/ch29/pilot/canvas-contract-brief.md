Read `AGENTS.md` first, as always, and then `docs/HANDOFF.md`. Write the contract for the canvas's new abilities, which the card table's restored look needs. Write the contract only, with no real code behind it.

The book's game's card table has drifted plainer than the first build's, and a look survey planned bringing the first build's look across: `C:\LCPPBBG\WITH AI\evidence\ch29\pilot\look-survey\README.md`, with its pictures beside it. Read it, above all "How Each Would Come Across" and "Job 1, a contract". The owner said yes to changing `Canvas.h` for it. The table needs three things the canvas can't do yet:

- **A picture drawn darker,** toward black by an amount, so the caver and every creature darken as the Light falls, to a silhouette at Light 0, as the first build's do (`06_table_dim.png` and `07_table_dark.png`).
- **Soft round shapes:** a dot or glow whose edge fades to nothing, for dust in the lamplight, embers from the cap lamp and sparks at blows.
- **A rounded box,** filled and outlined, for the bubble that holds an enemy's next move.

The first build did these in its own way: read `C:\LCPPBBG\WITH AI\game\src\screen\draw\Canvas.h` and `C:\LCPPBBG\WITH AI\game\src\screen\art\Pen.h` and `Pen.cpp`, and compare them with the book's game's `Canvas.h`, which may already have some of what's needed. Choose the fewest and plainest additions that do all three, and say why, such as a tint on `drawPicture()`, or triangles with a color at each corner and a blend.

The contract is:

- the additions to `src/screen/draw/Canvas.h`, each with a comment that says exactly what it draws, in game units, with whole numbers or the canvas's own types, as the header's other calls are;
- `tests/contracts/RecordingCanvas.h` and `.cpp` recording each one, so a screen's tests can see a darkened picture, a soft shape and a rounded box;
- contract cases for them, in a new `tests/contracts` file, and cases of the real canvas's pixels in `tests/canvas`, as that harness tests every call: a tint of 0 draws the picture as it was, a full tint draws it black where it isn't clear, a soft shape is brightest at its middle and gone at its edge, a rounded box leaves its corners clear;
- the hash list rewritten, as `tests/CheckContracts.cmake` says.

Prove the tests: write throwaway code in the real canvas that passes them all, on Windows and in the web build, then plant a mistake for each test, check that it fails, and take the throwaway code out, leaving stand-ins that build and draw nothing, for the builder to replace. Nothing on screen may change, since no screen calls the new abilities yet, and nothing in a run.

You work in `C:\LCPPBBG\WITH AI\pilot-canvas`, a worktree on the branch `canvas`, from `c694a9f`. Another builder is moving the card table's files in `C:\LCPPBBG\WITH AI\pilot` meanwhile: don't touch that folder, and change nothing in `src/screen/table`. Use no more than 8 processors, play no sound and show no window (SDL_AUDIO_DRIVER=dummy, SDL_VIDEO_DRIVER=offscreen). Download nothing, write nothing to the Desktop, and change nothing in `C:\_tools`. Run `.\check.ps1` at the end, with your throwaway code taken out, so the new tests fail where nothing yet passes them: say which. Don't commit. Report what you added and why, how each test was proved, and anything you'd like decided.
