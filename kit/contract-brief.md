# A Contract Brief

For a contract, written by a fresh session before any code. Made from
Wickdown's and Wickstand's contract briefs and the follow-ups that proved
them, in Chapter 6 of *Building C++ Games with AI*.

---

Write the contract for [the feature, and everything it needs]. A contract
is the public part of the rules' headers, and the tests that say what the
code behind them must do. Write the contract only, with no code behind the
headers, since the next session writes that.

Read [the design, and any other documents] first. This [step] brings in
[each rule that applies now, with its numbers]. [What comes later, so
leave it out.]

Later [steps] build on these names, so your contract must use them:
- [Each header, type, function, event and id, and what it holds.]

Then write the tests: one for each rule above that the code could get
wrong, with real numbers. [How a test builds its world, and which orders
it must test.] Every earlier test must still compile, and pass once the
code is written. Nothing is behind the new headers yet, so the build
should fail until the code exists.

Then prove the tests: write a throwaway version of the code in the build
folder that git ignores, and run every test against it. Plant mistakes a
builder might make, one at a time, and check that a test catches each.
Delete the throwaway afterwards. If the proof shows that a test is wrong,
fix the test, and tell me which and why.

When you're done, tell me what you wrote, what you chose that this brief
didn't say, what you left for the builder, and anything you think the
contract should settle but couldn't.

---

- Pin only the names that later work builds on. The rest is the contract
  writer's to choose, and yours to judge.
- Ask for the planted mistakes as a numbered list, with the test that
  caught each, and look for missing numbers.
- Expect the build to fail at the link, on exactly the functions nobody
  has written. If it builds, some tests aren't being compiled.
