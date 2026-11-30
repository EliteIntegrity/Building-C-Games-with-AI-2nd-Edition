Codex has reviewed Part 6, and its report is `docs/reviews/part6.md`.
Read `AGENTS.md` first, as always, then `docs/HANDOFF.md`, and then the
report. Its "Pilot findings" are yours. Its "Supplies findings" are for
another branch, so leave them. Then:

- Fix everything it marks **must fix**.
- Fix what it marks **should fix**, unless you disagree. If you do, say
  why instead.
- Fix what it marks **could fix** too: each is small.
- Keep what it lists under "Pilot behavior to preserve".
- Don't change anything the report doesn't mention.

Some findings need my decisions as the owner, and here they are.

- **Findings 1 and 2, the crash log.** A crash log never carries an
  exception's own words. Each error the game raises itself gets a fixed
  message from a known set, and anything else is "an unexpected error".
  The log's text, with the run or practice fight in play, is made ready
  while the game is well, at each point where it takes notes now. A fault
  only writes that ready text out, with the operating system's own calls
  and nothing that allocates or locks. An ordinary C++ exception keeps a
  path of its own. Prove the fault's path with a real fault in a child
  process, which must end within a few seconds and leave its log, with
  no error dialog. Every message that names a save or a crash log, on a
  screen or in a log, names it from the program's folder, as
  `saves\settings.txt` does, never by its full path. That includes the
  message when setting an old save aside fails.
- **Finding 3, a save that fails as the game closes.** On an ordinary
  quit, the game waits for its saves. If the run's last save failed, it
  says so before it goes, in SDL's own message box. The box says that
  the last choice wasn't saved and why, in words that name no folder,
  with Try Again and Leave. Try Again writes it once more. The failure
  goes in SDL's log as well, whichever the player picks. Test both
  endings with a held save and an older save in place. The browser
  writes its saves at once, so it needs nothing.
- **Finding 4, the expedition log.** A failed history write shows as any
  failed save does, and it's tried again with the next save. As the game
  starts, a finished run in `run.txt` that the history lacks is added to
  it.
- **Finding 6, the runner.** `runner crash` refuses a log whose seed or
  data fingerprint differs from its record's, with a plain message. It
  says whether the log's run ended at its last choice or had no record.
- **Finding 7, the notices.** Download nothing. Where a part's file says
  only that it's under the MIT license, with its copyright line, as
  `d3d12.h` does, its notice is that line with the MIT license's
  standard text, which you may write out. Read what the Vulkan headers
  on this computer say of their terms, and give each what it asks.
  SDL3.dll is 3.4.4, and the only SDL source on this computer is
  Emscripten's 3.4.2. Keep reading from it, and say plainly, in the
  inventory and in your report, which version each notice was read from.
  I'm asking the owner about getting 3.4.4's source to confirm them, and
  I'll do that part myself.
- **Finding 8, the release check.** Make the copy moved away load what
  the game loads after its title. Use what the game already has for its
  checks, or a switch for checks only. A player shouldn't see it, and
  the README shouldn't mention it.
- **Finding 11, the pixel tests' protection.** The protected pixel tests
  are the contract's own, in `CanvasShapeTests.cpp`.
  `CanvasLookTests.cpp` is a builder's test and stays unprotected. Make
  `AGENTS.md` say exactly that.
- **Finding 12, the documents.** `docs/PLATFORM.md` says a practice
  fight's own save is written after every choice, and `DebugFight.cpp`
  writes it as the fight ends. Find what Chapter 30 meant, in its
  contract, its tests and `docs/DECISIONS.md`. If no contract test holds
  it to every choice, the document follows the code, since the crash
  notes now cover a fight in play. Say which you did.
- **Contract files change only with my OK.** You have it for
  `docs/SHIP.md` and `docs/PLATFORM.md` in finding 12, for `AGENTS.md`'s
  line in finding 11, and for any contract test a fix needs, with the
  hash list rewritten. Say which you changed.

Another builder is moving the fight's end box and making every card's
painting one size, in a copy of its own, `C:\LCPPBBG\WITH AI\pilot-polish`,
and I'll merge its work after yours. Don't touch that folder, or
`pilot-supplies`, `pilot-supplies-pack` or any other copy. For finding 5,
change only the targets and their hit tests, so the two meet cleanly.

Before each fix, write a test that fails without it, wherever the tests
can reach. Nothing may change a run: no golden record or batch may
change, and no View. Use no more than 4 processors, since others share
the computer. Play no sound and show no window (SDL_AUDIO_DRIVER=dummy,
SDL_VIDEO_DRIVER=offscreen). The one command's browser check runs Edge
headless and muted, which is fine. Don't run the long job. You may run
`tools\release.ps1` and its check, since findings 7 to 9 need them. Use
the tools in `C:\_tools` as the one command does, but change nothing
there, and never run a command, even to read, with a folder in
`C:\_tools` as its working folder. Download nothing, and write nothing
to the Desktop. Bring the documents up to date. Run `.\check.ps1` before
you finish, and don't commit. Tell me what you fixed, what you didn't
and why, and anything in the report you think is wrong. Aim to finish
within about two and a half hours.
