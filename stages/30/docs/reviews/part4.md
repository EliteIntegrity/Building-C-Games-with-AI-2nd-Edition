# Part 4 review

Reviewed `566c75e` through `cd25795`. The browser can commit a game
choice when the operating system cancels a touch. The other findings are
in page startup and asset loading, save feedback, and the checks that
protect those paths.

## Scope and verification

- Read in full the platform's page, browser bridges, SDL callbacks, window,
  pointer and saves, the app's device handling, the title, the picture
  cache, the mixer's asset loading, page packaging, and the download,
  same-order, no-decoder and runner checks. Read the platform and web
  contracts and checked the protected paths against the commit history.
- Followed the run's screen and save routing, the practice fight's sound
  path, the rules' map sort and seeded replay inputs, and the relevant
  Chapter 23–25 fixtures. Skimmed the other screen changes, picture
  conversion and binary asset changes, book adapters, and unrelated
  rules and content.
- `.\check.ps1` exited 0. Each Windows preset passed all 15 CTest
  entries, and the web preset passed all 18. Each ran 683 game test
  cases, 195 book cases with the same four skips, and 28 canvas cases.
  The title download measured 1,502,178 bytes against 15,728,640.
  The range also passed `git diff --check`.
- Replayed the checked-in browser save directly with the Windows Debug and
  web Node runners. Both printed `ad7c2d4c15509e5f`, which matches the
  checked-in hash. The builder's capture is described in
  `docs/DECISIONS.md:301`. I did not recapture it or play the page in a
  browser during this review. I exercised the generated page's JavaScript
  with an in-memory Node harness for the asset findings below.

## Bugs

1. **Must fix — cancelling a touch can commit a choice.**
   `src/platform/MainCallbacks.cpp:52`, `src/platform/Pointer.cpp:10`,
   `src/game/DeviceApp.cpp:37`. The pinned SDL web port maps a DOM
   `pointercancel` to `SDL_EVENT_FINGER_CANCELED` and emits a synthetic
   left mouse-up for the tracked finger first. The app handles that
   mouse-up as a normal release before it calls `leave()`. A short
   cancelled tap over End Turn on an idle table can therefore end the
   turn and save the choice. The card-drop path can also commit on the synthetic release.
   Track the primary browser touch in the platform and distinguish its
   release from cancellation before dispatch. Cancel the active press
   without making a choice, and cover both a cancelled button press and
   a cancelled drag. The translation order is in the pinned SDL port's
   `SDL_emscriptenevents.c:935` and `SDL_touch.c:387`.

2. **Should fix — a failed write can stall the page's asset queue.**
   `src/platform/Page.html:195`, `src/platform/Page.html:217`,
   `src/platform/Page.html:337`. The rejection handler paired with the
   download's fulfillment handler catches fetch and response failures.
   A throw inside that fulfillment handler, such as a failure in
   `FS.writeFile()`, skips the rejection handler and the code that returns
   the queue slot. In the Node harness, six forced writes stranded all six
   slots and the next requested sound never fetched. At startup a throw
   during file staging likewise skips `fail()` and leaves the loading
   screen waiting. Catch failures across both chains, release the later
   queue slot in a `finally`, and route startup staging failures to the
   loading screen's error state.

3. **Should fix — the first presented frame can start later downloads before
   the title is shown.** `src/platform/MainCallbacks.cpp:100`,
   `src/platform/Page.html:280`, `src/platform/Page.html:453`. Every first
   render reaches the same callback, including the rotate-phone note and
   a data-error screen. The callback starts downloading title music and
   enables page-wide audio activation. A cold portrait launch can fetch
   `later/music/title/` before any title frame, and a tap on the note can
   unlock the context even though the game ignores it. In a landscape
   launch, a fast click can also light the title while its four music
   files are still arriving. The music starts automatically once ready
   if the player stays on the title, but it can be skipped entirely by
   moving on first. Separate “the app presented a frame” from “the title
   is visible,” restrict audio activation to eligible title input, and
   make loading the opening music explicit if the gesture beats the
   download. Keep the first-frame download gate and test a cold,
   throttled launch. The two timing requirements are in
   `docs/WEB.md:31` and `docs/WEB.md:85`.

4. **Should fix — turning upright pauses fight playback and mood updates.**
   `src/game/DeviceApp.cpp:79`, `src/screen/table/CardTable.cpp:280`,
   `src/game/RunGameSound.cpp:73`, `src/game/DebugFight.cpp:85`.
   Card-table playback advances in `draw()`. The upright note replaces
   that call, so a run's music keeps getting the table's stale shown
   Light and the table catches up only after the player turns back. In
   practice fights, the entire mood update is inside `DebugFight::draw()`,
   which also stops. Keep time-based playback and the appropriate mood
   update running without drawing or sending input to the hidden screen.
   Test orientation changes mid-beat in both modes.
   `docs/PLATFORM.md:40` requires playback and music to continue.

5. **Should fix — the browser keeps decoded pixels for pictures the
   player has already left.** `src/platform/Page.html:246`,
   `src/platform/Page.html:443`, `src/screen/draw/SdlPictures.cpp:201`.
   Decoding can finish after a fight or deck page stops drawing the
   picture. Only `take()` clears the resulting RGBA buffer, so an
   unclaimed buffer can live for the rest of the session. The 600-frame
   canvas eviction cannot reach it. The Node harness still received the
   unclaimed buffer after 700 frame notifications. Expire unclaimed
   decoded buffers or discard a completion after its draw demand expires.
   Keep the compressed copy available for later decoding.

6. **Should fix — failed volume saves are invisible in the game.**
   `src/game/RunGameSound.cpp:54`, `src/game/RunGameSaves.cpp:89`.
   The volume changes in memory and a failed `settings.txt` write goes
   only to the console. A player with storage disabled sees the new
   volume until reload, then gets the old setting or the default. The
   title's existing save message is populated from the run-save status.
   Track a settings-save error separately and display it on the title
   until a settings save succeeds. Test a write rejection with an old
   value already in local storage. `docs/WEB.md:78` calls for visible
   save failures.

## Broken rules

7. **Should fix — the deployable page omits its bundled font licenses.**
   `src/platform/MakePage.cmake:72`, `src/platform/MakePage.cmake:138`.
   The page copies the two TTFs and its cleanup removes unlisted files.
   The resulting font folder contains just the TTFs. Their metadata names
   and links to the licenses, while the repository holds their full text.
   Copy the existing license files under `later/licenses/` in the
   deployable package and keep them out of the startup request manifest. Check the packaged files.
   `third_party/RobotoMono/RobotoMono-LICENSE.txt:90` and
   `third_party/RobotoMono/RobotoMono-SemiBold-OFL.txt:63`.

The protected-file changes in the range are in the designated contract
commits `541282b`, `19611c6` and `202ef1a`. I found no unauthorized
dependency in the changed runtime paths I traced.

## Missing checks

8. **Should fix — `same_order` misses ordinary forms of banned code.**
   `tests/CheckSameOrder.cmake:59`, `tests/CheckSameOrder.cmake:136`,
   `tests/CheckSameOrder.cmake:171`,
   `tests/contracts/Chapter25OrderTests.cpp:47`. The detector matches a
   standard-library name on one physical line. It misses `std::` followed
   by `sort(...)` on the next line. It also misses a pointer-keyed
   `std::map` with its opening `<` on the next line, and a key such as
   `CardPtr` declared as `using CardPtr = const Card*`. These can pass
   while letting a library or pointer address determine iteration order.
   Scan tokens across whitespace with line numbers retained, cover
   straightforward pointer aliases, and add fixtures for these forms.

9. **Should fix — the download check leaves the request boundary untested.**
   `tests/CheckDownload.cmake:45`, `tests/CMakeLists.txt:472`,
   `tests/contracts/Chapter24Tests.cpp:133`. The check correctly measures
   the package outside top-level `later/`. It would still pass if the
   loader fetched those files immediately, including on a portrait
   launch as in finding 3. Keep the size check and add a browser
   request-order check with cache disabled. Require zero `later/` requests
   before a real title frame, then check title music and the first
   eligible gesture. Include landscape and portrait starts.

10. **Should fix — the runner check verifies replay but cannot verify the
    browser save path.** `tests/CheckRunner.cmake:81`,
    `tests/contracts/Chapter25Tests.cpp:98`,
    `tests/contracts/Chapter25Tests.cpp:173`. A `browser-` prefix and a
    `run` header serve as the presence gate. The positive fixture creates
    exactly that by renaming a copy of `run-22.txt`. The committed record
    is a separate, documented browser capture. Future breakage in
    local-storage writes, the console hash, or Carry On can leave every
    runner check green. Keep the golden replay and add a repeatable
    served-page smoke test that plays through a fight and two further
    places, captures `wickdown/run.txt` and the corresponding console
    hash, checks replay, and reloads to verify Carry On.

11. **Could fix — `no_decoder` has no real-build positive control.**
    `tests/CheckNoDecoder.cmake:31`, `tests/CMakeLists.txt:478`,
    `tests/contracts/Chapter25Tests.cpp:132`. The current script finds both diagnostic
    strings in the real Node `tests.wasm` and passes the page's
    `Wickdown.wasm`. The synthetic fixtures verify the
    scanner, but a port update can change those messages and leave both
    the fixtures and a page with the newly worded decoder green. Keep the
    page check and have CTest also require both signatures in a real
    artifact known to link the readers, so a marker change is visible.

## Trouble later

12. **Could fix — the handoff and asset descriptions disagree with the
    shipped wiring.** `docs/HANDOFF.md:53` calls the Chapter 25 book test
    uncommitted even though `cd25795` adds it. `docs/SAME.md:40` says the
    web runner is given the files implementation, but only the three
    test programs link it and the runner needs no assets.
    `src/platform/BrowserAssets.cpp:17` still describes the pre-Chapter 25
    Node behavior. Update the handoff and source comment, and bring the
    protected wording to the owner. `tests/CMakeLists.txt:457` and
    `docs/DECISIONS.md:301` describe the current wiring.

## Worth keeping

- Separate asset implementations are selected at link time. This keeps
  Node's tests on the real PNG path and the page on browser decoding.
  The SDL pixel-conversion code can retain its copy of `stb_image` without
  linking the two SDL file readers. `src/platform/CMakeLists.txt:25` and
  `docs/SAME.md:48`.
- A save is written with one `localStorage.setItem()`, and the byte-wise
  bridge preserves line endings and embedded zero bytes. Keep those
  properties when adding save-failure coverage.
  `src/platform/BrowserPage.cpp:40` and `src/platform/BrowserPage.cpp:63`.
- `leave()` clears hover and tips while preserving an ordinary press.
  Cancellation needs its own handling. The explicit unused enum cases
  and stable sort of integer route columns also preserve rules behavior
  across the compilers. `src/screen/table/CardTableInput.cpp:73`,
  `src/rules/Fight.cpp:190` and `src/rules/Map.cpp:116`.
