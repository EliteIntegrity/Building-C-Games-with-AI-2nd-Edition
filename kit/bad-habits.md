# The Bad Habits

A checklist for every review, after the quick look. Made from the habits
the builds of Wickdown and Wickstand showed, in Chapter 12 of *Building
C++ Games with AI*. Have the report and the diff beside you.

---

- Weakening a test: in each test file marked `M`, a check removed, a
  number widened, an expected value changed with the code, or a setup that
  dodges a case. Was each change decided, and by whom?
- Copying a helper: a function, a name or a number you've seen in another
  part. Search for it with `git grep`, and ask why there are two.
- Choosing for you: every choice on the report's list, read against
  [the design] and answered. Test the ones a player meets.
- Doing more than you asked: files the brief never named, anything outside
  the game's folder, and anything new on the screen. What does it give
  away?
- Doing just what the words say: [your words or the design's] on the
  player's screen, read as a player would. What else still says the old
  thing?
- Letting a file grow: any file near [the standing orders' limit], and the
  same file growing job after job.
- Saying it's done when it isn't: a claim with no number, a count that
  differs from yours, a screen never shown, and a program that exits with
  0 having done nothing.

---

- A sign says where to look. A value changed by your own follow-up is a
  decision, and that's fine.
- Run the list on your own briefs, follow-ups and reviews too.
- A habit you meet twice goes in the standing orders, and one a machine
  can see becomes a check.
