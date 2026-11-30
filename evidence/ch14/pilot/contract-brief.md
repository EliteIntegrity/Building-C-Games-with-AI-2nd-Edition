Write the contract for Chapter 14: numbers that explain themselves, and the dev screen's commands. The design says that every number explains itself: an intention shows its parts as well as its total, and the fight's log says how each hit came out. So from this chapter, every number the rules work out comes with the parts that make it up, worked out once by the rules, so that no screen has to redo the rules' sums. And the dev screen's commands become choices, so that a bug found with them comes with its replay. As before, write the contract only, with no code behind the headers.

Read `docs/DESIGN.md` first, especially "Every number explains itself". Later chapters build on these names, so your contract must use them:
- In a new `Part.h`: `PartKind` (Base, Status, Dark, Perk, Floor) and `Part`, with its kind, its amount, the status for a Status part, and the id of the find or card for a Perk part. A number's parts always add up to it, with a Floor part when it would go below 0, and they come in one fixed order, which the header states.
- `Damaged` and `GuardGained` events carry the parts of the whole number, and say where it came from: `by`, who acted, and `id`, the card, move or find that made it.
- An `Intention` carries the parts of its number.
- The choices gain `GiveCard` and `SetHealth`, the dev screen's commands, with the choice's `id` and `amount`, and the events gain `HealthSet`, added at the end.
- A record writes the two dev commands as lines of their own, and reads them back.

Then write the tests, with real numbers: the parts of a hit and of Guard gained with each status, the Dark and each perk, and the floor; the parts of each intention, at each Light; where each number came from; that parts always add up; and the dev commands in play, in records and in replays. Earlier tests must still compile and pass, the golden records included.

When you're done, tell me what you wrote, what you chose that this brief didn't say, what you left for the builder, and anything you think the contract should settle but couldn't.
