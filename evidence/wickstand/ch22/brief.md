Wickstand is now about 13,000 lines of code in seven parts, with tests and
tools besides, and `AGENTS.md` has grown long. Code that grows past what
anyone has read is code nobody can safely change, so keep it readable, for
the next instance and for me. This job is about the documents, not play.

- **A README for each part,** in its folder: what the part does, its files
  and what each holds, what it may use, and where to start reading.
- **A map of the code,** `docs/MAP.md`, made from each file's first comment,
  never by hand. Give every source file a first comment that says what the
  file is for, and add a check to CTest that fails when the map and the
  files disagree, so the map can't go stale.
- **Shorter standing orders:** move what `AGENTS.md` says about each part
  into that part's README, so the standing orders keep the rules, the
  commands and where to read more.
- **A handover,** `docs/HANDOFF.md`, a fresh instance's first read: what the
  game is, how to build and test it, what matters most here, where it
  stands, and what's left, such as the drips and glowcaps the rules don't
  have yet and the results' list of upgrades. End it with a first task:
  before changing anything, explain back how one part works. Add to the
  standing orders that each session ends by bringing it up to date.

Change no code but first comments, and nothing may change a run. Run
`.\check.cmd` before you finish, and tell me what you changed, what the
new check found on its first run, and anything the documents still get
wrong that you couldn't fix.
