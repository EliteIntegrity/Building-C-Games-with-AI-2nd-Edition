# Part 4 review

Reviewed `git diff 2b156ff 0cb8477`, covering the device and browser
preparation (`89a3bd9`), the web build and page (`caa39dc`), and the
cross-build checks and downloads (`0cb8477`). All line references are
at `0cb8477`.

**One must fix, seven should fix, and three could fix.** The highest
priority is preventing an older browser tab from overwriting progress
saved by another tab.

## Coverage and verification

- **Read in full:** the app callbacks, device selection, save and download
  code, storage codec and bridge, and HTML shell. I also read the flow's
  input, hold and timing paths, the changed look code, all three build
  files, the replay tool, and the same-run, map and fast-math checks and
  fixtures. I read the new storage and flow-device tests and the relevant
  app test cases through their assertions.
- **Skimmed or spot-checked:** the unchanged rules and base algorithms
  beyond their numeric types, sorting, fingerprinting and replay paths,
  and the unchanged rendering, art and sound internals. I read the
  standing orders, handoff, design, architecture and part READMEs, using
  the map for orientation. I read decisions 26–28 in full and checked
  earlier decisions where the browser work relied on them.
- From a clean tracked tree at `0cb8477`, `.\check.cmd` ended with
  “all 4 presets built, and every check passed with each”. CTest passed
  25/25 checks on each Windows preset and 30/30 on web, including both
  live same-run comparisons. The doctest program passed 341 cases on
  Windows and 338 in Node, with the expected three skips in Node. I ran
  read-only command-line probes and inspected the generated web assets
  and installed SDL/Emscripten sources. I did not run a fresh session in
  a browser, so the browser cases below are code traces and reproduction
  recipes.

## 1. Bugs

### 1.1 An older tab can erase progress saved by another tab — must fix

**Where.** `src/app/storage.cpp:199–217,224–229`,
`src/app/files.cpp:194–198,259–280`, and
`src/app/main.cpp:119–125,185–187`.

Each tab loads the shared item when it starts, then keeps its own
in-memory folder and save. Later, even pressing M writes that tab's
entire snapshot over the current item. Open two copies on the same
origin, set a new best in one, and then toggle sound in the other. A
reload now sees the second tab's old best. Wins and files set aside by a
newer build can be lost the same way, including when a development tab
stays open across a deployment.

**Fix.** Give the browser save a single writer per origin or serialize
read/merge/write across tabs. If merging, apply the changes made in this
tab to the latest save, with the higher best, newly earned wins and an
explicit change to sound. Preserve archives and stop on an item this
version cannot read. Test a stale tab's M press after another tab saves
progress, and an old tab's write after the other tab sets a save aside.

### 1.2 A malformed stored pack can be accepted and replaced — should fix

**Where.** `src/app/storage.cpp:34–42,161–194,206–217`.

The bridge returns a NUL-terminated string. A valid pack followed by
`\u0000` and junk is passed to `unpackFolder` as only the valid prefix.
The parser also accepts repeated names, and the second entry silently
writes over the first. Both paths can put the game into a writable
session after reading data the writer could never produce. A later
change then replaces the stored original, contrary to the preservation
rule in decision 26.

**Fix.** Validate the entire value across the JS boundary, either by
passing its byte length or by rejecting embedded NUL before conversion.
Reject duplicate decoded names before making any file. Test both cases
with an otherwise valid save and verify the stored item survives a
subsequent attempt to save.

### 1.3 Resuming before the first visible frame can advance the run early — should fix

**Where.** `src/app/main.cpp:219–225,235–249,263–279` and
`src/flow/flow.cpp:150–155,241–269`.

SDL 3.4.2 drains queued window and key events before it calls Iterate.
If the first batch after a hidden interval contains Hidden, Shown and
the player's P or Enter, the run is paused and resumed before any call
to `advance`. Iterate still measures from the last frame before the
tab was hidden. The now-unpaused flow can spend 30 steps of that stale
interval with the current steering. The cap limits the jump to a
quarter second. It can still move the caver or let a creature hit on
the very first frame back.

**Fix.** Discard pre-resume elapsed time even when the hold began and
ended in one event batch. Test Hidden, Shown and Resume before one long
advance. The current flow test drains a held frame before resuming
(`tests/flow_device_tests.cpp:134–146`). The app test also has a
blind spot on Node: its subsequent Escape returns
`SDL_APP_CONTINUE` whether Hidden paused the run or Escape just did
(`tests/app_tests.cpp:91–92,314–331`). Assert on the paused state or
step count there.

### 1.4 The title treats a key event as permission to play sound — should fix

**Where.** `src/app/main.cpp:227–249,255`,
`src/flow/flow.cpp:60–81`, and `src/look/screens.cpp:169–172`.

The title stops asking for a press as soon as the flow receives any
non-modifier key, including Escape. Escape does not grant browser user
activation. Moreover, SDL delivers ordinary key and mouse events to the
app from its frame callback, after the DOM handler. The game starts the
audio backend from that queued event and treats the attempt as success.
The title can tell the player to go ahead while the Web Audio context
is suspended. The lamp strike can then be silent or play later. The
handoff already flags Escape as untried, and the dummy-audio test only
asserts that SDL initialized its audio subsystem
(`tests/app_tests.cpp:398–409`).

**Fix.** Let a qualifying browser gesture unlock audio inside its
trusted DOM handler and tell the app whether the context is ready.
Keep the title prompt accurate on a non-activating press and allow a
further gesture if a context stays suspended. Test Escape first, then
a normal key or left click, checking the actual audio context and lamp
state. Keep the saved-muted path able to start play immediately.

### 1.5 The page can hide a failed startup or load forever — should fix

**Where.** `src/app/page.html:49–55,65–85`,
`src/app/main.cpp:168–173,190–203`, and `CMakeLists.txt:222–235`.

The emitted loader is `<script async src=index.js>`. A failed request
there raises a resource error, which the page's
`unhandledrejection` listener does not catch. The loading message
stays up. A normal `SDL_APP_FAILURE` from initialization has a
different failure mode. SDL returns 1 from main, but the generated
game runtime has `noExitRuntime=true` and calls `onExit` only when
it can exit the runtime. `postRun` still hides the note. There is then
no render loop and the page can go blank.

**Fix.** Handle failure of the generated script element and have the
app signal successful initialization or its failure to the shell.
Hide the loading note only after that success signal. Test a missing
`index.js` and a deliberately failed renderer initialization in a
browser. Keep the actual error in the message.

### 1.6 Incremental builds miss changes to the embedded test records — should fix

**Where.** `CMakeLists.txt:222–235`.

The Ninja rule archives `tests/records` into the Node test executable,
but it does not depend on the individual record and fingerprint files.
I checked the generated rule for `tests.js`: the directory occurs
only in the link flags. Changing just a record or its fingerprint can
therefore run the web doctests against old data. The separate replay
and same-run checks read the files from disk and can pass while those
doctests continue exercising the previous fixtures.

**Fix.** Add the embedded inputs as link dependencies and make additions
and removals trigger regeneration. Verify that changing only a golden
fixture causes the test executable to relink. Also declare the
generated Wasm and loader sidecars as build outputs so a missing
sidecar causes a rebuild. Ninja currently tracks the page's
`index.html` as the game link output, without its `index.js` and
`index.wasm`.

## 2. Standing orders and documentation

The three commits leave both the contract and every file named by it
untouched, including the six golden records and their fingerprints.
The browser APIs stay in the app and the page, and the shared code
uses the device capability flags through the flow's front. I found no
new part dependency that breaks the table.

### 2.1 Parts of the browser documentation still describe an earlier job — could fix

**Where.** `docs/HANDOFF.md:45`, `src/app/README.md:34–38,49`,
`src/look/dev.cpp:1–5` and its generated map entry at
`docs/MAP.md:76`, `src/flow/device.h:7–10`, and
`docs/ARCHITECTURE.md:137`.

The handoff still describes the committed work as sitting on
`caa39dc`. The app README says the speakers open at startup without
qualifying the device, and says Escape resumes a paused browser run.
Escape leaves it paused (`src/flow/flow.cpp:150–163`). The app section
of the architecture and one paragraph in the app README describe
saving records only beside the game. The look's first comment and its
map entry still describe the removed “records can't be saved” behavior.
The device header points to `main.cpp` for the capability values now
defined in `src/app/devices.h:13–23`.

**Fix.** Bring the live descriptions into line with decision 28 and
regenerate the map after updating the look's first comment. Keep the
superseded decisions as history with their replacement notices.

## 3. Missing checks

### 3.1 Same-run checks agreement without validating what agreed — should fix

**Where.** `tests/same_run.cmake:52–73,102–143`,
`CMakeLists.txt:362–375`, and
`tests/replay.cmake:107–142`.

A zero exit is enough to mark a transcript readable. If both sides
emit nothing, a shared truncated prefix, or the same malformed text,
the comparison reports success. The fixtures cover one missing file,
one shorter transcript and real differences, but no equally broken
transcripts. Also, supplying the same executable twice runs a
self-comparison. I verified that `same_run.cmake` passes on all six
records with Windows Release as both inputs. The registered comparisons
currently point at the correct distinct executables, and the ordinary
replay check validates transcript shape independently. Those checks
still would not detect a future wiring error that pairs Windows with
itself.

**Fix.** Reuse the replay check's count, step and ending validation for
each transcript. Make the live comparison reject identical resolved
inputs. Add planted cases with two empty or equally truncated
transcripts and a repeated replay path.

### 3.2 The fast-math guard leaves a gap in the actual compile and link commands — should fix

**Where.** `CMakeLists.txt:47–64,88–94,394–429` and
`src/base/exact.h:9–25`.

The CMake flag check reads the environment at configure time.
Emscripten appends the current `EMCC_CFLAGS` at each compile and link.
A plain incremental build after configuration can pick up
`-ffp-model=fast` through that variable, or through target-local
options, without CMake rechecking it. I compiled a multiply/add with
the SDK's Clang, target `wasm32-unknown-emscripten`, including
`base/exact.h` and passing `-ffp-contract=off -ffp-model=fast`. It
compiled and emitted IR marked `reassoc nsz arcp contract afn`. The
default build still uses the intended flags. The header's comment
correctly names the macro gap, and the current negative trials cover
only the flags that set a detectable macro. Their
`PASS_REGULAR_EXPRESSION` also ignores the exit status.

**Fix.** Check the options Emscripten actually receives at compile and
link time, including its late environment options, and cover a
target-local flag with no macro. Retain the header as a second guard
and keep the exact control case. Make the negative trial require both
a failed build and the expected diagnostic.

### 3.3 The map has no check that it covers the configured HTML shell — could fix

**Where.** `tests/map.cmake:40–51,100,139–158`,
`tests/sizes.cmake:30–32`, and `CMakeLists.txt:222–228`.

The map reads the current `page.html` correctly. It also has a useful
positive fixture that leaves out the second paragraph and a negative
fixture with no opening comment. But the page enters the map only by
filename suffix. At `caa39dc` Emscripten was using `page.html.in`.
Both the map and size checks would again ignore the active shell if
the build returned to that name and the map was regenerated. Neither
check ties its inputs to the file CMake actually hands Emscripten.

**Fix.** Recognize HTML templates as HTML in both checks, or pass the
configured shell path to the map and require it to be included.
Add a fixture for a template with no comment or with no closing
delimiter.

## 4. Trouble later

### 4.1 A broken SDK setup is reported as an absent SDK — could fix

**Where.** `check.cmd:43–62,73–74,98–114`.

Once `emcc.exe` and `.emscripten` are present, failure to extract or
find either tool still jumps to the same “there's no Emscripten” branch.
An SDK upgrade can leave stale tool paths in its config, or the config
format can change. The one command can then turn green after only three
presets, even when `WICKSTAND_EMSDK` explicitly selected that install.

**Fix.** Reserve the three-preset fallback for an absent SDK. For a
selected or detected but incomplete SDK, fail with the path and the
missing setting or executable. Test the absent and broken cases
separately.

## Keep these choices

- The page owns the canvas's CSS size, and rendering and pointer input
  use the same fit in output pixels
  (`src/app/page.html:27–32`, `src/app/main.cpp:30–40,148–161`,
  `src/look/look.cpp:372–381`). The `!important` declarations are
  deliberate SDL 3.4.2 workarounds for inline sizing. Keep them until
  the resize, high-DPI and zoom-back paths have been checked on a
  replacement SDL.
- Hex encoding preserves odd bytes in archived saves, and the unpacker
  checks the relative-name restriction and parses the pack before
  writing files (`src/app/storage.cpp:75–121,161–188`). Keep those
  properties when tightening validation. The same save parser and
  version rules work on Windows and in the browser.
- The replay's seconds come from the count of recorded steps, so a dev
  clock skip cannot create fake elapsed seconds. The last line still
  matters at an exact second boundary because a further call may have
  changed the state (`tools/replay.cpp:124–142`). The app's cap on
  steps per frame and integer remainder are deliberate. The resume
  fix belongs before those calculations.
- The browser-only skips leave the test cases registered and visible.
  The whoosh has exact sample checks on the matching math library and
  an envelope check on both builds. The sound library's last-bit
  differences never reach a run. Keep the distinction between the
  audio check and the deterministic rules checks.
- Keeping `Flow(seed, canQuit)` preserves the sound contract's
  callers while the app supplies the fuller device information.
  Keeping `EM_FROZEN_CACHE=1` on both compiler and linker launchers
  also protects the shared SDK cache when building outside
  `check.cmd`.
