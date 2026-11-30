Codex has reviewed Part 4, and its report is `docs/reviews/part4.md`.
Read `AGENTS.md` first, as always, and then the report. Then:

- Fix everything it marks **must fix**.
- Fix what it marks **should fix**, unless you disagree. If you do, say
  why instead.
- Fix what it marks **could fix** too: each is small, and Part 5 builds
  on this.
- Don't change anything the report doesn't mention.

Two findings need my decisions as the owner, and here they are.

- **Findings 9 and 10 ask for checks in a real browser.** Make them one
  browser check, which the one command runs when Microsoft Edge is
  installed, as it runs the web when Emscripten is, and says plainly
  when it isn't: a served page, headless and muted, with the cache off,
  that shows no request into `later/` before the title's first frame,
  in a wide window and an upright one, then plays a fight and two more
  places, takes the saved run and its hash from the page, replays it with
  the runner, and reloads to Carry On. The scripts in
  `C:\LCPPBBG\WITH AI\evidence\ch24\pilot\browser\tools` show how Edge
  was driven before.
- **Contract files change only with my OK.** You have it for
  `docs/SAME.md`'s wording in finding 12, for the page's licenses in
  finding 7 if `docs/WEB.md` must name them, and for any contract test a
  fix needs, with the hash list rewritten. Say which you changed.

Before each fix, write a test that fails without it, wherever the tests
can reach. Nothing may change a run: no golden record's hash may change.
Drive Edge only headless and muted, and change nothing in `C:\_tools`.
Run `.\check.ps1` before you finish. Tell me what you fixed, what you
didn't and why, and anything in the report you think is wrong.
