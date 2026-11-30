Wickstand now builds for the browser, and a run there reached the same
fingerprints as on Windows. This job makes sure it stays so, on every
build, without anyone having to remember.

- **The one command builds both.** `check.cmd` builds and tests the web
  too whenever Emscripten is installed, setting it up itself from
  `C:\_tools\emsdk`, and says plainly when it isn't there, so a reader
  with Windows alone still gets its pass.
- **Every test in Node.** Six test cases are left out of the web build
  today, as `C:\LCPPBBG\WITH AI\evidence\wickstand\ch24\builder-report.md`
  says: three that quit from the pause screen, the whoosh's exact
  samples, and two that start a process. Make each pass in Node, or apply
  only where it can, by what the device allows rather than by the
  compiler's name, so the counts in Node and on Windows differ only by
  what's said.
- **The same run, compared.** A check that replays every golden run on
  Windows and in Node and fails if any fingerprint differs, with a case
  of its own that shows it catches a difference.
- **A record from the browser.** A run played in a browser must be
  replayable on Windows, since a record is the bug report. Where the dev
  screen can't save beside the program, its Save hands the record to the
  player as a download. Show one made in headless Edge replaying on
  Windows to the fingerprint the browser showed.
- **Fast math, however it arrives.** A guard in `base` that fails the
  build if the compiler was told to take shortcuts with fractions, for a
  setting given to one part alone, which the configure check can't see.
- **The page's name.** The map check learns HTML's comments, so the page
  can be `page.html`.

These change shared code as well as the web's, with my OK. Nothing may
change a run, so no golden fingerprint may change. Keep `check.cmd`
passing in both kinds of shell, and tell me what you built, what the two
platforms' counts are, and anything you'd like decided.
