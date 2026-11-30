Codex has reviewed Part 6, and its report is `docs/reviews/part6.md`.
Read `AGENTS.md` first, as always, then `docs/HANDOFF.md`, and then the
report. Then:

- Fix everything it marks **must fix**.
- Fix what it marks **should fix**, unless you disagree. If you do, say
  why instead.
- Fix what it marks **could fix** too: each is small.
- Keep what it lists under "What to keep".
- Don't change anything the report doesn't mention.

Some findings need my decisions as the owner, and here they are.

- **1.1, what a crash log may hold.** A crash log never carries an
  exception's own words. Each error the game raises itself gets a fixed
  message from a known set, and anything else is "an unexpected error".
  Then nothing needs finding and replacing, so the list of spellings to
  replace can go. Make the players' READMEs promise exactly what the log
  holds, no more.
- **1.3, the fault's path.** The log's text, with the run's record to its
  last finished call, is made ready while the game is well. A fault only
  writes that ready text out, behind one guard, with the operating
  system's own calls and nothing that allocates, locks or logs. Prove it
  with a real fault in a child process, which must end within a few
  seconds and leave its log, with no error dialog.
- **1.4, a log cut short.** A crash log is written to a file of its own
  and given its name only once it's whole, and it ends with a line that
  says it's whole, which the replay tool requires. A log without one is
  refused with a plain message, never replayed in part. When 999 logs are
  kept, the oldest goes to make room.
- **1.6, the run's end.** Enter goes again only once the results are on
  the screen in full, and Space never does: decision 36 gave it to Enter
  alone. The first Enter still skips the end scene.
- **1.7, the run's end with the lamp still lit.** Keep the run's end as
  the owner approved it, with no new panel behind the words, unless
  nothing else works. Where you find the scene and the words really
  meeting, with the lamp still lit or after a stalled frame, put it right
  with the timing first, such as words that wait for the view to settle.
  Take before and after pictures of what you find, with the look check's
  tools in `C:\LCPPBBG\WITH AI\evidence\ch31\look-check\wickstand\tools`,
  in a folder of your own in the system's temporary folder, and say
  where.
- **1.8, a long crash log path on the title.** The title keeps the two
  lines it has now, and no more. When the path doesn't fit, shorten it
  in the middle with "...", keeping its start and the file's name. Show
  any letter the game's font lacks as "?". The full path goes in SDL's
  log. A long path only comes from `--save-folder`, so nothing more is
  needed.
- **1.9 and 3.1, the notices.** Download nothing. Where a part's file
  says only that it's under the MIT license, with its copyright line, as
  `d3d12.h` does, its notice is that line with the MIT license's
  standard text, which you may write out. Read what the Vulkan headers
  on this computer say of their terms, and give each what it asks. Leave
  out what the web build doesn't carry, once you've shown it doesn't, and
  name the allocator it does carry. SDL3.dll is 3.4.4, and the only SDL
  source on this computer is Emscripten's 3.4.2. Keep reading from it,
  and say plainly, in the release's inventory and in your report, which
  version each notice was read from. I'm asking the owner about getting
  3.4.4's source to confirm them, and I'll do that part myself.
- **4.1, the documents.** The credit is settled: decision 22 of the
  book's plan gave the line both READMEs and both notice files carry
  now, with no paragraph of copyright terms. Record that, and the last
  commit, in place of the open question.
- **Contract files change only with my OK.** You have it for any
  contract test a fix needs, with the hash list rewritten. Say which you
  changed.

Before each fix, write a test that fails without it, wherever the tests
can reach. Nothing may change a run: no golden fingerprint, batch or
recorded run may change, and the version stays 0.5.0. Use no more than 3
processors, since others share the computer. Play no sound and show no
window (SDL_AUDIO_DRIVER=dummy, SDL_VIDEO_DRIVER=offscreen). A headless,
muted Edge is fine if a browser test needs one. Don't run the long job.
Use the tools in `C:\_tools` as the one command does, but change nothing
there, and never run a command, even to read, with a folder in
`C:\_tools` as its working folder. Download nothing, and write nothing
to the Desktop. Bring the documents up to date. Run `check.cmd` before
you finish, and don't commit. Tell me what you fixed, what you didn't
and why, and anything in the report you think is wrong. Aim to finish
within about two and a half hours.
