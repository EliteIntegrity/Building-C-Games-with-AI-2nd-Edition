# A Fixer's Brief

For a fresh session that fixes what a review found, from its report alone.
Made from Wickdown's and Wickstand's fixers' briefs in Chapter 9 of
*Building C++ Games with AI*, with their game details turned into blanks.

---

A second instance has reviewed [the commit ID, or the commits from FIRST to
LAST], and its report is in `docs/reviews/[name].md`. Read it, then:

- Fix everything it marks **must fix**.
- Fix what it marks **should fix**, unless you disagree. If you do, say
  why instead.
- Leave what it marks **could fix**, and list those for me.
- Don't change anything the report doesn't mention[, but for these: each
  other change you want in the same job].

[Your decision on each finding the report left to you, such as one that
would change the contract, with how far the contract may change.]

Run [every test, or the one command] before you finish. Tell me what you
fixed, what you didn't and why, and anything in the report you think is
wrong.

---

- Commit the report on its own first, so `git diff` shows the fixes alone.
- Decide anything that touches the contract, a shared header or the design
  before the fixer starts, and put it in the brief.
- Expect a test for each fix, and proof that each new test fails without
  its fix.
- The could fixes are yours to schedule: send the ones worth doing now to
  the same session in a follow-up, and keep the rest listed.
