# Wickdown Part 6 code review

Reviewed `c694a9f..9da5521` on `pilot` and `aa22c95..64c4090` on
`supplies`. File and line references are to the tip of the range they
appear under.

I read the save queue and callers, the crash writer and replay reader,
the release scripts and build settings, and the corresponding shipping
tests in full. I followed the table's input, playback, drawing and pace
paths, and read the canvas shape implementation and its pixel tests. I
skimmed the file split, individual art and particle details, Journal and
expedition-log layouts, and the rest of the screen tests. On `supplies`,
I read the rules, record and replay changes, pack UI and tests, and
skimmed the copy and cue changes. I checked the protected-file history
against the contract commits and the recorded owner decisions.

## Pilot findings

### 1. Must fix — a Windows fault can hang in the crash handler

`src/platform/Crash.cpp:149`, `:160`, `:166`, `:202`.
The signal handler reaches the same path as an uncaught C++ exception.
It constructs strings, tries a mutex, copies the notes, formats text and
uses SDL file I/O. The fault can interrupt heap or I/O work that those
operations need. Trying the notes lock only addresses contention on that
one lock. The plain static `writing` flag also provides no cross-thread
exclusion now that the save worker can fail independently. The process
can hang or fault again before it leaves a usable record. Publish a
complete, redacted checkpoint while the game is healthy. Keep the fault
handler to operations supported in its fault context, with a separate
path for ordinary C++ exceptions. Exercise a real fault in a child
process and require bounded termination. [Microsoft's CRT signal-handler restrictions](https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/signal?view=msvc-170#remarks)

### 2. Must fix — the crash log can include private path fragments

`src/platform/Crash.cpp:73`, `:86`, `:110`, `:188`.
Raw exception text is split at whitespace before paths are redacted.
For example, `opening "D:\Private Files\Family\notes.txt"` can retain
`Files\Family\notes.txt`. A path introduced as `path=D:\Private\notes.txt`
also survives because the drive letter is inside the token. The username
replacement cannot remove arbitrary machine names or other personal
text from `what()`. Use a bounded set of diagnostic messages with safe
structured fields, such as a known relative game file, and a generic
message when the source is unclassified. Add cases with spaces, UNC paths,
key-value diagnostics and private text that contains no username. Also
sanitize errors returned by `src/platform/Saves.cpp:225`. A failed
`crashLeft()` rename logs the absolute path at `src/platform/Crash.cpp:282`,
and the same helper can pass the path to the title when setting aside an
old save fails (`src/screen/run/SavedRun.cpp:41`).

### 3. Must fix — a final write failure can go unreported on close

`src/platform/MainCallbacks.cpp:267`, `src/platform/SaveQueue.cpp:272`,
`src/game/RunGameSaves.cpp:216`.
A player can make a choice and immediately close the window. The worker
may fail that write while `SDL_AppQuit()` is draining, after the app has
been destroyed. The worker records the failure in the queue, and only the
game's frame polling reports it. No later frame can warn the player, and
the next launch loads the previous on-disk choice. Keep the game and run
alive until the final outcome is known on an ordinary quit, with a way
to retry a failed run save or leave after seeing the error. Report final
failures in the log even when there is no frame left to draw. Test quit
with a held save, both when it succeeds and when it fails with an older
save in place. `tests/contracts/Chapter30ShipTests.cpp:18` tests the queue
drain directly, which leaves the game's quit path untested.

### 4. Should fix — a finished expedition can disappear from the log

`src/game/RunGameSaves.cpp:134`, `:152`, `:206` and
`src/game/RunGameScreens.cpp:214`.
The completed run is written first. The separate expedition-log write can
fail while `run.txt` is already marked complete, for example if only the
log's staging path is blocked. The log still shows the entry in memory,
and its failure goes only to SDL's log through `followFailures()`.
On restart `savedRun()` drops completed runs and `loadExpeditions()`
reads the old history, so the entry is lost to the game. The same gap is
possible with a refused local-storage write. Expose a failed history
write and keep it pending for retry. Reconcile a completed run with the
history at startup so a restart between the two writes can recover it.
Test a failed history write with a successful terminal run save.

### 5. Should fix — a neighbor's empty slot can steal a targeted play

`src/screen/table/TableLayout.cpp:308`, `:342`,
`src/screen/table/TableEnemies.cpp:169`,
`src/screen/table/CardTableInput.cpp:305`.
The new target box encloses both the sprite square and the entire slot.
The reverse hit scan can give an empty part of a slot priority over an
adjacent painted creature. In a valid test setup with the Unlit followed
by four Drip Bats, the Unlit's square spans x=394–594, and the first
bat's slot starts at x=586 while its sprite starts at x=614. The Unlit's
PNG is opaque at the sampled pixel corresponding to `(588, 445)`, yet
a click there with an attack picked produces a Choice for the bat.
Give the painted figures priority, then fall back to the slot targets
for clicks in the gaps. Test a wide figure and a narrow neighbor in a
full row by asserting the target of the emitted Choice.

### 6. Should fix — crash replay can give a plausible result for the wrong state

`src/game/RunGameSaves.cpp:134`, `src/game/DebugFight.cpp:294`,
`src/runner/CrashLog.cpp:59`, `src/runner/main.cpp:353`.
The run's checkpoint is published after hashing and submitting the save.
Practice publishes after updating the Journal. An exception in either
gap leaves the previous choice in the crash record even though the
rules accepted the new one. The runner also discards the wrapper's data
fingerprint and prints its seed without comparing it to the record. A
log with one run's header and another valid run's record can exit 0 while
describing the header's run. Publish the checkpoint at the rules commit
boundary before these secondary operations, and distinguish a last
completed checkpoint from a missing snapshot. Validate wrapper metadata
against the parsed record before reporting replay success. Cover a mixed
header and record, a fault after a choice commits, and a practice record
with a non-default start and an undo.

### 7. Should fix — the release can pass with a missing notice

`tools/release-notices.ps1:115`, `:161`, `tools/release.ps1:249`, `:281`,
`:326`.
Most missing or empty source notices fail through `Add-Notice()`. The
JSON special case accepts an empty MIT file and zero copyright matches,
then adds a heading and proceeds. The Microsoft Direct3D 12 section of
the existing Windows package contains only a short comment naming MIT,
with no license text in that section. The inventory draws that comment
from the web SDL source tree while Windows ships SDL 3.4.4. The release
report lists entries from the same in-memory array that generated the
license file, so it cannot tell whether an expected notice was omitted
from the list or the copy. The web preset's `page_licenses` check covers
the separate font license files and derives its list from the source
glob (`tests/CheckPageLicenses.cmake:22`). Validate each component and
its full notice against an independent inventory for each packaged
build, then check the actual files in both copies. Tie Windows notices
to the packaged versions, use the complete DirectX notice where
required, and fail a test that removes or empties a required notice.

### 8. Should fix — the relocated release check stops at the title

`tools/release.ps1:46`, `:242`, `:264`, `tools/release-check.ps1:22`,
`:114`, `tools/release-browser.mjs:166`,
`src/screen/draw/SdlPictures.cpp:97`.
The copy's independent working directory and the Windows import scan
catch two real classes of packaging mistakes. Startup still succeeds
without a later asset, such as a card painting or a fight cue. A game
that looks in the source tree only for those files can also pass. The
web check prints missing HTTP requests without failing if the title
appeared. A non-terminating `Copy-Item` error can also leave the script
going with a partial package. The import scan accepts empty `dumpbin`
output without checking its exit status, even on a host that already
has the Visual C++ redistributable. Make copy and inspection failures
fatal, verify required packaged files including the deferred web assets,
and exercise asset loading in the relocated build after startup. Include
a case that removes one deferred asset and one that leaves an asset only
in the source tree.

### 9. Should fix — the crash smoke test accepts a log with no replay

`src/platform/MainCallbacks.cpp:84`, `tools/release-check.ps1:128`,
`:154`, `tests/contracts/Chapter30ShipTests.cpp:130`.
The release starts a fresh copy, throws a fixed message at the title,
and accepts the runner's header and exit code. The existing report shows
seed zero. `runner crash` returns success with an empty record, so this
check would pass if the game never published a run or a practice record.
The unit test constructs its own notes and therefore cannot catch that
wiring failure. Start a known run or practice fight before the injected
error and compare the replay after a known choice. Check the expected
crash exit code and verify the same log is renamed unchanged on the next
start. Keep the title-only case for startup crashes.

### 10. Could fix — save coalescing depends on the path's spelling

`src/platform/SaveQueue.cpp:25`, `:152`, `:296`.
The queue compares the two raw strings for the folder and name. A held
request for a file in `folder` followed by one in `folder/.` writes
both, and reports the older request as `Kept`. That breaks the promise
that a superseded pending write never reaches disk. The later request
still wins if it succeeds, and the game uses one spelling for its own
slots. Give same-destination requests a common queue key and add a held
test for two spellings of one destination.

### 11. Could fix — exercise both glow modes on the same renderer

`tests/canvas/CanvasShapeTests.cpp:320`, `:326`,
`src/screen/draw/SdlShapes.cpp:414`.
The pixel checks for ordinary and additive glows use separate canvases.
They distinguish the two formulas, yet a regression that changes the
cached texture to additive and forgets to switch it back can pass them.
Embers and dust share that texture in a real frame. On one canvas, draw
an additive glow followed by a covering glow over the same known color
at a second position. Check both samples. Also clarify the protection
of the new beyond-contract pixel suite. `AGENTS.md:57` describes the
harness's pixel tests as protected, while `tests/CheckContracts.cmake:151`
pins `CanvasShapeTests.cpp` and omits `CanvasLookTests.cpp`. Confirm the
intended scope with the owner before changing the hash list.

### 12. Could fix — the shipping docs still describe the contract stubs

`docs/SHIP.md:86`, `docs/PLATFORM.md:22`, `docs/HANDOFF.md:61`.
The shipping contract still says `runner crash` is absent and lists the
implemented features as stubs. The platform contract says the ordinary
practice save is written after every choice, while
`src/game/DebugFight.cpp:300` writes it at fight end. The handoff also
calls the look fixes uncommitted even though `9da5521` contains them.
Correct the protected docs with the owner's OK and update the handoff
when the fixes are made.

## Pilot behavior to preserve

- The single worker releases its queue lock during writes. For the
  game's consistently named slots, a newer pending request replaces an
  older pending one, an in-flight write finishes first, and `finishSaves()`
  waits for both an empty queue and no active writer. The staged rename
  preserves the old file on ordinary write failure. Carry On uses the
  in-memory run, including after a write fails. Browser writes remain
  synchronous. Those properties are independent of the close-path issue.
- Pace is passed to screen playback after the rules apply a choice. It
  changes the shown beats and when input can act on them. The accepted
  `Choice` still goes through the same rules and record path. The look
  and pace changes touch no rules, content, bot or game data in this range.
  The fixed long-press threshold is intentional.
- The Windows Release game's files resolve beside its executable.
  Debug and ASan still use source-tree asset paths, although the Windows
  game's working directory now changes in those builds too. The root
  `/MT` setting applies to the Release runner and tests as well as the
  game. The game-only resource definitions and `MSVC` guard keep those
  resource paths and runtime settings out of the web build. The checked
  history records owner approval for the Journal, canvas and shipping
  contract changes outside the initial contract commits.
- The release inventory distinguishes the Windows SDL_ttf dependency
  copies approved by the owner from the web ports. The configured mixer
  builds WAV and stb_vorbis only, and doctest stays in the test targets.
  `-TryWithoutMissing` deliberately labels incomplete folders and exits
  with failure after the smoke checks.

## Supplies findings

### 1. Should fix — the live browser check never carries a supply on

`tests/BrowserPlay.mjs:51`, `tests/CheckBrowser.mjs:91`,
`tests/contracts/Chapter31FightTests.cpp:194`.
The browser change moves the coordinates for Take None. The browser
still skips every offer, so it can pass if a Pack click on a real page
fails, or if that choice never reaches local storage. The rules tests
exercise a choice-by-choice record round trip and the screen tests
exercise Pack on a recording canvas. Add one seeded live check that
packs from an offer, reloads and carries on into the next fight, then
uses the supply and verifies the resulting record and hash. Include a
discovery offer, whose path goes through the same reward screen after a
different transition.

### 2. Could fix — a crowded fan can hide a supply's label

`src/screen/table/Cards.cpp:251`, `src/screen/table/TableEffects.cpp:257`,
`src/screen/table/TableFan.cpp:21`,
`tests/screen/table/SupplyTableTests.cpp:195`.
The label is painted inside each card and subsequent cards paint over it.
The top-left location works in the opening hand. The spacing keeps
shrinking as kept cards accumulate and draw effects add cards, so it can
become narrower than the label. At 17 cards the fan geometry puts the
last letter's center under the next card. A player can still lift the
card to see the full label. Give the mark a visible spot in crowded
hands and verify it on the real canvas with overlapping cards. Counting
text calls alone misses the overlap.

### 3. Could fix — the supplies contract still describes unimplemented words

`docs/WORDS.md:89`, `src/words/Supplies.cpp:9`.
The paragraph says the words are stubs and their cases fail. The builder
implemented the words and wired them into the screens and `runner show`.
Update the contract text with the owner's OK so the next reader can tell
which tests should pass.

## Supplies compatibility and behavior to preserve

- With an empty starting pack and no `PackCard` choices, the old choice
  order is preserved, no extra random number is used, and the empty
  pack and supply fields add nothing to the state hashes or record text.
  The per-choice fixtures in `tests/contracts/Chapter31Steps.txt` were
  captured on `aa22c95` and include the existing browser save. Version 4
  records from `pilot` with matching data continue to replay. Older
  version and data checks still apply.
- Packing is stored as a choice and reconstructed on replay. Tracking
  fight supplies by card number keeps identical cards from the deck and
  pack distinct. The pack view during a fight is deliberately the pack
  at the start of that fight. At fight end, played copies are removed
  and unused copies remain. A record containing `pack` is readable by
  `supplies` and is rejected by `pilot`'s version 4 parser. Keep the
  experimental saves apart when comparing the two builds.

## Verification

`powershell -ExecutionPolicy Bypass -File .\check.ps1` exited 0 in both
existing checkouts. Debug, Release and AddressSanitizer each passed
16 CTest checks per branch. The web preset passed 20 per branch, and
both headless Edge checks replayed their browser saves with the Windows
runner and verified Carry On after reload.

The release inspection used the prior report and package files. The
full balance job and release script were outside the review run. Visual
findings come from the code, checked-in artwork and automated checks.
The report is the only worktree change.
