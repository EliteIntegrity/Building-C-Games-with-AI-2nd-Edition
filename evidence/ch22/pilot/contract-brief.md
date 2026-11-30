Write the contract for Chapter 22: keeping up with the game's own code. The game is now tens of thousands of lines with its tests, and `AGENTS.md` has grown past what any session should have to read before a job, so the documents drift from the code. Before anyone writes the documents or the check that keeps them honest, write down what they must be, and the tests of that check. As before, write the contract only, with no check behind the tests.

Read `AGENTS.md`, `docs/ARCHITECTURE.md` and `docs/DECISIONS.md` first, and see what's in `src` and `tests` today. Where they leave a rule open, decide, and say so.

Later chapters build on these names, so your contract must use them:
- `docs/DOCS.md`: the rules for the documents. Every source file opens with a comment that says what it's for. Every part has a `README.md` with the same four headings: what it does, what it may use, where to start reading, and its files. A map of the code, `docs/MAP.md`, is made from the first comments by the check, never by hand. A name in code font in a document is one the project really has. A handover, `docs/HANDOFF.md`, is a fresh instance's first read, brought up to date at the end of every session.
- `tests/DocsCheckTests.cmake`: the check's own tests, as cases with planted faults, each saying what the check must report: a file with no first comment, a map line that's stale, missing or for a file that's gone, a README missing a heading or one of its part's files, a name in code font the project doesn't have, and a tree with every rule kept, which must pass.
- `tests/CheckDocs.cmake`: the check itself, which the builder writes, so leave only a stand-in that fails every case.

Prove your cases with a throwaway check that passes them all, and with mistakes planted in it, each of which a case must catch. Then delete the throwaway check. Every earlier test must still pass, and `check.ps1` must stay as the standing orders say for a contract job.

When you're done, tell me what you wrote, what you chose that this brief didn't say, what you left for the builder, and anything you think the contract should settle but couldn't.
