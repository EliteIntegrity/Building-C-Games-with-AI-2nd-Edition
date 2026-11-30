# Part 6 review

Reviewed `6bd3ee3..ccee6c3`. Line references are at `ccee6c3`. The
Windows player README tells players their crash logs are safe to send,
but the report can retain private text and its replay can stop at the
wrong point. The release also needs a verified inventory of the notices
for the binaries it actually ships.

## Coverage and verification

- **Read in full for this review:** the Part 6 diff, the app callbacks
  and crash files, the flow's crash format and results state, the results
  and title drawing paths, and their tests. I followed the path from
  keyboard input and SDL events through the flow to rule calls, record
  serialization and replay. I read the release scripts, validator,
  planted faults and both player READMEs, and checked the relevant target
  settings and cross-build replay registrations.
- I read the standing orders, handoff, design, architecture, decisions
  36–37, and the app, flow and look READMEs. I used the rules and bot
  READMEs for the recording and visibility contracts. I skimmed the
  generated map, earlier decisions, unrelated tests and game systems,
  and third-party source outside the notice and runtime paths. The
  Emscripten port recipe, generated packages, local notice files and
  selected binary strings informed the release review. The exact SDL
  3.4.4 source for the Windows DLL was unavailable in the local copies
  I reviewed.
- `check.cmd` exited 0 with “all 4 presets built, and every check passed
  with each”. CTest passed 36/36 in Windows Debug, 36/36 in Windows
  Release, 35/35 in Windows ASan and 44/44 in web. Both web-versus-Windows
  replay checks passed. The release check accepted both packages, found
  the expected planted faults and rejected the empty inputs.
- I checked the browser callback and page handler together in an
  in-memory JavaScript probe. The other edge cases below are from
  tracing the code and its fixtures. Verification covered the existing
  automated checks and read-only probes. Browser and visual playtests,
  Windows process-fault injection, and the long job were outside that
  run.

## 1. Bugs

### 1.1 Crash reports can retain private text — **must fix**

**Where.** `src/app/main.cpp:120–132,151–154`,
`src/app/crash.cpp:160–183`, `src/flow/crash.cpp:20–26,43–49`,
`tools/release/README-windows.txt:35–39`.

The app copies arbitrary exception text into the report and only
replaces a list of known literal spellings. A path outside the game,
home and save roots survives, as does a computer name or a UNC host
outside those roots. The app also accepts a distinct
`--downloads-folder` but omits it from the list. Even within the list,
a one-character username is deliberately skipped, and bytewise
`tolower` cannot match differently cased UTF-8 names. The tests cover
ASCII names and exact path variants and explicitly accept the
single-character omission. Players are told the file is safe to share.

**Fix.** Use a fixed set of shareable error categories and codes, or
diagnostic text constructed from fields known to be safe. Keep raw
exception text in local diagnostics only if needed. Test that an
arbitrary local or network path, a host name and a Unicode username
cannot enter the shareable file. Update the player-facing promise with
the actual guarantee.

### 1.2 The replay can lose a completed call — **must fix**

**Where.** `src/app/main.cpp:125–128,349–394,421–423`,
`src/flow/flow.cpp:194–197,246–250,287–301,315–319,343–345`,
`src/rules/run.cpp:342–355`, `tests/app_crash_tests.cpp:121–151`.

`inCall` covers entire event dispatches and advances. A pause can
throw while appending its menu moment, before making any run call.
A card choice can succeed and then throw while appending its
`CardTaken` moment. Both paths tell the writer to remove the last
recorded call, even though it already succeeded. A record-vector
allocation can also fail before appending the incoming call. On
restart, creation of the new chamber can fail before replacing the
old run, so the same logic can shorten the old run's record. The app
test throws before the frame reaches `inCall`. The flow and replay
tests hand the writer a record that has already logged the failed
call, so they prove how trimming works when the boundary is correct.

**Fix.** Tie the crash boundary to the last completed actual run call.
Store the record size and last step-row count before entering a
possibly mutating call, and commit the boundary on success. Handle
run replacement as its own transition. Test failure before appending
a call, during a folded step, and after a successful call but before
its surrounding flow work finishes. Compare replay fingerprints with
the intended boundary in each case.

### 1.3 The fault handlers can race the game or fail a second time — **must fix**

**Where.** `src/app/crash.cpp:60–113`,
`src/app/main.cpp:111–155,299–303,472–492`,
`src/app/README.md` under “The speakers” and “A crash log”.

The Windows hooks can run on a worker thread while the game thread is
mutating the live `App`, `doing` or the record vector. The callback
copies that live vector and follows a raw global app pointer while
shutdown can clear or destroy it. The two hooks have separate,
non-atomic re-entry flags. The reporting path also allocates strings
and vectors and calls SDL logging and file APIs, which can fail or
take locks the faulting thread already held. The ordinary C++
exception handler calls the same reporter from its catch clause, so a
second exception during reporting can escape the SDL callback.

**Fix.** Give the Windows fault path a single atomic re-entry guard
and a bounded, stable snapshot of a completed record boundary. Keep
its emergency output independent of mutable game objects and SDL
logging. Ensure reporting failure in the normal catch path still
returns failure to SDL. Exercise the shipped hook in a child process,
including a worker-thread fault and a report that cannot be written.

### 1.4 An interrupted write can produce a believable shorter replay — **must fix**

**Where.** `src/app/crash.cpp:119–156`,
`src/flow/crash.cpp:121–151`, `src/rules/record.cpp:139–225`,
`tests/flow_crash_tests.cpp:115–122`.

`SDL_SaveFile` writes straight to `crash.txt`, replacing whatever is
there. If a write stops after the embedded header, seed and a few calls,
the ordinary record parser can accept that prefix. It also accepts a
last line without a newline, so a truncated `step 0 0 240` can read as
`step 0 0 24`. The crash reader ignores the outer version, seed, steps
and row count. Its “whole record” test appends an invalid command and
never tries a valid-looking truncation. Concurrent crashes can also
overwrite an unarchived report. Archival also checks a destination's
availability before a rename that can replace it. At the 999-report
limit the pending file is reported again at every startup.

**Fix.** Stage each report in a unique file and publish it only after
writing and closing it successfully. Make publication and archival
collision-safe. Give the crash envelope an explicit completion marker
or length and integrity check, and verify it when reading while
preserving the ordinary record format. Test a cut between rows, a cut
inside the final step count and the fate of an existing report after a
failed write.

### 1.5 The browser can stop with its error message still hidden — **should fix**

**Where.** `src/app/page.html:113–147`,
`tools/release/README-web.txt:40–42`.

A WebAssembly trap during an animation-frame callback can be rethrown
by the generated runtime without invoking `Module.onAbort` or
`onExit`. The page's window `error` listener handles script elements
that failed to load and ignores a runtime error reported on the
window. In a probe using the current generated callback and page
handler, an `unreachable` `WebAssembly.RuntimeError` left the note
hidden after startup. Calling the abort hook displayed it.

**Fix.** Handle game runtime errors as well as script-load errors and
promise rejections. Associate the runtime error with the game and
keep the recovery message visible. Add a browser smoke test or shell
test that injects a frame trap after startup.

### 1.6 Restart is enabled before the player can read the results — **should fix**

**Where.** `src/flow/flow.cpp:119–127,330–339`,
`src/look/look.cpp:305–306,344–355`, `src/look/screens.cpp:329–348`,
`src/app/input.cpp:16–19`, `tests/flow_tests.cpp:223–285`.

Skipping sets `canGoAgain()` immediately. A second Enter can restart
in the same SDL event pump, before even one results frame. Even after
a draw, the text is transparent during the one-second drift. The
automatic transition opens the same invisible input interval. Space
also maps to `Confirm`, so two distinct physical keys can advance the
screen and restart, though decision 36 specifies Enter. SDL's repeat
filter helps with a held key and still allows two distinct key-downs.
The flow tests use only commands and expect consecutive Confirms
without a draw to start another run.

**Fix.** Separate starting the results transition from accepting
restart. Arm restart after the prompt is visibly presented and keep
Space for the contexts where the controls promise it. Test early
Enter, the skip press, two events in one pump, Space, and Enter after
the prompt is visible. Keep the immediate end-of-run save tally and
the existing hold on outstanding card offers.

### 1.7 The layout check assumes the lamp has gone out — **should fix**

**Where.** `src/flow/flow.cpp:269–297`,
`src/rules/lamp.cpp:57–60`, `src/look/light.cpp:243–275,280–304`,
`src/look/fit.h:128–139`, `tests/look_fit_tests.cpp:349–377`.

With all twelve upgrades the last icon row ends at y=224. The caver
target is y=272 and the restart line starts at y=320, leaving only 48
pixels on either side. The test uses `eyesReach(0)` and the helmet
offset. The earliest skip starts the drift at one second and starts
fading text in around two seconds, while the lamp still gutters until
2.6 seconds of simulation. Stalls can also let the flow's results
timer advance one second per frame while the simulation advances by
only a quarter second. The actual eye reach, projected eye and glow
positions, and camera motion can exceed the clearance the test
asserts. The corresponding win path can still show creatures or
sparks when it is skipped early.

**Fix.** Make the transition guarantee a readable overlay over the
scene that is actually drawn, including the earliest skip and stalled
frames. Add rendered or projected extent checks for a still-lit fall,
and verify the all-upgrade layout and restart line on both outcomes.

### 1.8 A long crash-log path escapes the title's vertical space — **should fix**

**Where.** `src/look/fit.cpp:64–92,149–162`,
`src/look/screens.cpp:173–195`, `tests/look_fit_tests.cpp:232–269`.

The normal crash notice fits at y=132 and y=142. Each additional
wrapped line moves down ten pixels. A third line already violates the
standard fixture's limit above the caver, and a sufficiently long
custom save path runs into the rest of the title. The long-path tests
check width and reconstruction only, even for their 90-wide-letter
folder example. The notice is supposed to let the player locate the
file, which also requires a usable spelling when a custom path has
characters outside the game font.

**Fix.** Bound the title notice to its available rows. Show the file
name and a short location, with the full original path available
through an appropriate separate display or copy action. Test the
vertical bounds and the usability of a long custom path.

### 1.9 The notice inventory does not match the shipped artifacts — **must fix**

**Where.** `tools/release/release.cmake:37–52,88–104,127–173`,
`tests/release.cmake:42–47`.

The Windows DLL is SDL 3.4.4 and contains the D3D12 and Vulkan
backends. Its D3D12 entry contains the short copyright and MIT marker
from the web port's SDL 3.4.2 `d3d12.h`, with no MIT terms for that
entry. Its Khronos entry is the MIT notice for `khrplatform.h` even
though the local SDL source's Vulkan headers carry distinct
Apache-2.0 notices. The Windows notice source is assumed to match its
later DLL, without evidence tying the two together. On the web side,
the script also labels the BSD HIDAPI backend and SDL's bundled
dlmalloc as shipped. The local Emscripten SDL config uses the browser
joystick backend, with the platform HIDAPI backends absent, and
defines `HAVE_MALLOC`, which excludes SDL's bundled dlmalloc
implementation. The emsdk may link its own allocator independently.

**Fix.** Tie a per-target inventory to the exact SDL package or port
source and active build, including what is retained when linking the
web binary. Supply the full accompanying texts for the D3D12 and
Vulkan material actually retained and confirm them against the exact
Windows DLL's source or vendor notices. Remove misleading web
entries for components excluded from the build, and identify the
allocator that actually ships. Keep the notice inputs local.

## 2. Broken rules

I found no forbidden dependency or change to a contract file in the
range. The crash format is exposed through the flow's declared front,
and the replay tool can read it without SDL. `src/rules`, the contract
list, the golden records and their fingerprints, and the frozen bot
run are unchanged.

## 3. Missing checks

### 3.1 A copyright name can stand in for a complete notice — **should fix**

**Where.** `tests/release.cmake:38–47,84–105,273–282`.

The check only searches for names and short phrases. A license body
can disappear while its copyright line remains, and one LLVM section
can disappear while another still supplies “LLVM Exceptions”. The
planted faults change names rather than remove sections or terms.
The standalone release command therefore accepts some incomplete
license bundles.

**Fix.** Compare each required section against the full approved
local notice text or an independently approved digest. Plant a
missing notice body with its copyright left in place, and a missing
LLVM section with the other sections present.

### 3.2 The Windows check can certify a failed launch — **should fix**

**Where.** `tests/release.cmake:112–135,150–175,270–286`,
`src/app/main.cpp:425–430`.

The game logs that it drew its title while ignoring the return from
`SDL_RenderPresent`. The checker accepts that line and absence of
`crash.txt` even if the process exits immediately with a failure.
The import check captures `dumpbin`'s status and ignores it, so a
failed inspection with no DLL names can pass. Copying the game away
is useful, but the child still inherits the build shell's PATH and
runs only on offscreen and dummy drivers. The planted replay binary
tests the missing marker. It leaves failure after the marker and a
dependency that resolves only on the developer's computer untested.

**Fix.** Require a successful presentation for the title marker and
verify expected child lifetime or a deliberate successful test exit.
Fail if PE inspection fails and launch with a controlled DLL search
environment. Plant an unexpected DLL import, an inspection failure
and a process that reports the title and exits with an error.

### 3.3 The web check omits the HTML comparison — **should fix**

**Where.** `tests/release.cmake:181–226,283–295`,
`tools/release/release.cmake:216–218`.

`check_page` hashes the files named inside the HTML and script.
The list omits `index.html` itself. A changed page can still
mention `index.js` and pass with both unchanged assets. A stale
canvas or a script reference inside an HTML comment can therefore
pass without a page that starts. Copying the whole web build folder
also makes packaging depend on any stale extra files in that folder,
which the checker catches only after packaging.

**Fix.** Package and compare all three expected web files explicitly,
including the HTML. Plant a changed HTML file with the original
script reference intact. Keep a separate actual page startup check
for broken output produced by the build itself.

## 4. Documentation and maintenance

### 4.1 The handoff and player controls lag the release — **could fix**

**Where.** `docs/HANDOFF.md:45,74`, `docs/DECISIONS.md:577`,
`tools/release/release.cmake:111–115`,
`tools/release/README-windows.txt:21,41–43`,
`tools/release/README-web.txt:24,44–46`.

The handoff calls the final title change uncommitted. The handoff and
decision log also say the release lacks an author credit, but both
READMEs and both notice files name John Horton and refer to the book
repository's terms. The release READMEs say Enter goes again after a
run without explaining the first Enter can skip the end scene.

**Fix.** Record the final commit and the existing credit, keep the
license-terms question open if it remains undecided, and explain the
end-scene and results controls once their input behavior is settled.

## What to keep

- The Release runtime is selected before target creation. The generated
  Release rules use `/MT` and `/fp:precise`, and the replay executable
  links the same rules library as the game. The checked-in fingerprints
  and the two second-by-second web comparisons passed. I found no
  deterministic play change from the runtime switch.
- The crash log embeds the regular record format. Trimming one step
  from a folded row is correct when the failing recorded call is known.
  Keeping the crash-envelope checks outside the ordinary record parser
  also preserves replay of existing standalone records.
- A pending card holds simulation time, the winning step returns before
  offering a new card, and sparks collected after winning affect the
  tally without creating a new offer. The end tally is guarded against
  counting the same win twice. The results input issue concerns leaving
  the display, with those boundaries intact.
- Using both an import check and an off-project launch is appropriate for
  finding two different kinds of packaging fault. The development PC's
  Visual C++ Redistributable could mask a dynamic runtime dependency in a
  launch-only check. Keep both checks and make each reject inconclusive
  results.

