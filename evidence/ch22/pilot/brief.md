Chapter 22's contract is in place: `docs/DOCS.md`, the rules for the
game's documents, and `tests/DocsCheckTests.cmake`, the check's own tests,
with a stand-in check that fails them all. This job is about the documents,
not the game's play.

- Write `tests/CheckDocs.cmake` to `docs/DOCS.md`'s rules, so every case in
  `tests/DocsCheckTests.cmake` passes, and the check passes on the game.
- Give every source file the first comment the rules ask for. The
  contract's own files already have theirs.
- Write a README for each part, with the rules' four headings. Move what
  `AGENTS.md` says about each part into its README, so the standing orders
  keep the rules, the commands, the table of includes and where to read
  more, within the rules' length. Take out "Who Owns What, in Part 3",
  since the three builders are done.
- Make `docs/MAP.md` with the check, never by hand.
- Fix every name in code font that the project doesn't have, such as
  `rules/EnemyName.h`, which is gone. Where a name isn't one of the
  project's, write it as plain words instead.
- Bring the documents up to date with what's built: the sound and the art
  are in Chapters 20 and 21, not 19 and 20; the sound part's size; the
  test times, now about six minutes for the AddressSanitizer build; and a
  decision that promised this chapter would light the title's lamp layer
  by layer, which it doesn't.
- Write `docs/HANDOFF.md`, a fresh instance's first read: what the game
  is, how to build and test it, what matters most here, where it stands,
  and what's under way. End it with a first task that tests understanding:
  before changing anything, explain back how one part works. From now on,
  each session ends by bringing it up to date, so add that to the
  standing orders.

Change no code but first comments. Another builder may be finishing a
small change to the run at the same time, in a copy of its own. Run
`.\check.ps1` before you finish, and tell me what you changed, what the
check found on its first run, and anything the documents still get wrong
that you couldn't fix.
