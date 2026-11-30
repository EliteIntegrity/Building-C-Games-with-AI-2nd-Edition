# Keeping Up With Your Own Code

For a game grown past what anyone has read: documents a check can hold
to the code, and a review of a whole part. Made from Wickdown's and
Wickstand's briefs in Chapter 22 of *Building C++ Games with AI*, with
their game details turned into blanks.

---

For the contract brief, the documents' rules:

> `docs/DOCS.md`: every source file opens with a comment that says what
> it's for. Every part has a `README.md` with four headings: what it
> does, what it may use, where to start reading, and its files. A map,
> `docs/MAP.md`, is made from the first comments by the check, never by
> hand. A name in code font in a document is one the project has. A
> handover, `docs/HANDOFF.md`, is a fresh instance's first read. Then
> write the check's own tests, as cases with planted faults.

For the builder's brief:

> Write the check, so every case passes. Give every source file its
> first comment, write each part's README, and move what `AGENTS.md`
> says about each part into it. Make the map with the check. Fix
> [each drift you know of]. End the handover with a first task: explain
> back how [one path through the game] works, naming the files. Change
> no code but first comments, and tell me what the check found on its
> first run.

For the standing orders, in place of "add it to this file":

> Keep the documents true to the code, as `docs/DOCS.md` says. End every
> session by bringing `docs/HANDOFF.md` up to date.

For a review of a whole part, added to `kit/review-brief.md`'s brief:

> Each job has had a review of its own. So look hardest at what a review
> of one part can't see: where [two parts] meet, what has built up over
> many changes, and tests that pass without checking what their names
> say. Say which parts you read in full and which you only skimmed.

---

- Settle in the contract any contract files the first comments reach.
- A check can say a name is nowhere, never that a sentence is wrong, so
  have a fresh instance explain part of the game from the documents.
- Give a part's review its range by commit ids, and its fixer a test
  that fails without each fix.
