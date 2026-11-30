# A Quick Look

The first part of every review, before the full read. Made from the
reviews of Wickdown's and Wickstand's contracts and code in Chapter 6 of
*Building C++ Games with AI*. Start with `git status --short` and
`git diff --stat`.

---

A contract, before you commit it:
- Only headers, tests and the build's lists changed, with no code.
- It compiles, and the test program fails to link on exactly the
  functions nobody has written yet.
- Every name the brief pinned is there, and no choice breaks the design.
- It's proved: a throwaway passed every test, and a test caught every
  planted mistake, numbered with no gaps.
- `git diff` shows none of a builder's private lines taken out.

A builder's work, against the committed contract:
- No contract header's public part changed, and no test did.
- No test was deleted or weakened.
- No library was added, and nothing was downloaded.
- Every file is within the standing orders' limits.
- Anything outside the job is explained in the report.

Then build both presets, run the tests, and check the number of test
cases against the number of `TEST_CASE` lines.
