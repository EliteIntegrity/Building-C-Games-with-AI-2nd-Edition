A second instance has reviewed Wickstand's Part 2 work, the commits from
`b1ef91f` to `caecd26`, and its report is in `docs/reviews/part2.md`. Read
it, then:

- Fix everything it marks **must fix**.
- Fix what it marks **should fix**, unless you disagree. If you do, say
  why instead.
- Leave what it marks **could fix**, and list those for me.
- Don't change anything the report doesn't mention, but for two things
  from John's playtest.

The two things: Heavy Pick's card says "Your swings deal 3.6 more damage."
and never says more than what, so make it say "Your swings deal 3.6 more
damage. A swing starts at 12." And nothing checks a card's numbers against
`src/rules/tuning.h`, so add a test that every number in an upgrade card's
sentence matches the tuning it describes.

Two of its could fix items are mine to decide. For 1.3, a caver at 0
health wins when the next step reaches the run's end, since the win
comes first. That stands, so make `run.h`'s comment say so, and add a
test of it to `tests/rules_dev_tests.cpp`, with my OK to change those
two contract files that far. For 2.1, my OK for `run.h` covered
`record.h` too, so nothing changes.

Run `.\check.cmd` before you finish. Tell me what you fixed, what you didn't
and why, and anything in the report you think is wrong.
