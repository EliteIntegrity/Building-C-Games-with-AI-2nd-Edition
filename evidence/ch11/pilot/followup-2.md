One more job, from the second check. The first build's tests are now in `tests/book`, uncommitted, and one fails: "Gear needs a trigger or a perk, and a moment the format knows". The first build refuses a Gear card with no triggers and no perks, and ours loads it. Theirs is the better rule. A Gear card stays in play for the rest of the fight, so one with nothing to do while it's there is a mistake in the data, and Chapter 18's content will want that caught.

So, with my OK, change our contract to match: Gear must have at least one trigger or perk. Change the rule and its problem's words in `docs/DATA.md`, our test at `tests/contracts/Chapter11CardFieldTests.cpp` that says Gear "may only have effects, or nothing", and the loader. Leave the files in `tests/book` as they are. Run every test, and tell me what you changed. Don't commit.

## A Note on the Counters

Added 20 November 2026 by the lead, from the harness's notice: this follow-up took 25 tool uses and about 3 minutes 54 seconds, with the builder's session at 736,121 tokens. A third follow-up came after it, in `followup-3.md`.
