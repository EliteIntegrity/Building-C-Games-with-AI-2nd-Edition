Read `AGENTS.md` first, as always, and then `docs/HANDOFF.md`. This job makes the card table easier to read, from John's seventh playtest, in `C:\LCPPBBG\WITH AI\evidence\ch27\pilot\playtest-7`. Read his words there first: they're the brief's reasons.

- **Creatures seem to attack when they don't.** An enemy's resting movement looks like a blow. Make it plainly not one, so a blow is only ever a blow.
- **The `///` beside the next move** is the mark for a kind of blow, and nothing says so. Say it in words, or make the mark explain itself.
- **An enemy's health** reads "X / Y health", as the hero's does, and **Bleed** reads "Bleed", never "B".
- **What is, and what comes next.** John has twice read the Guard in an enemy's Next box as its Guard now, and misjudged what the Last Lamplighter would do. Lay out each enemy's panel so what is true now (its health, Guard and statuses) and what it will do next can't be mistaken for each other. The first build's card table, in `C:\LCPPBBG\WITH AI\game`, read more clearly here: compare the two, by its code or its pictures in `C:\LCPPBBG\WITH AI\evidence`, and keep whichever reads more plainly.
- **Targeting:** while a card that needs a target is aimed, the enemy it will hit is plainly highlighted.
- **A discovery's mend** shows the mended card's text in full, as the camp now does.

Every change is to how the table draws, not to the rules, so no run changes: no golden record or batch may change. Save before-and-after pictures of the table from an unseen run, so the changes can be seen. Before each change, write a test that fails without it, wherever the tests can reach. Keep the one command passing on all four presets, the browser check among them, and bring the documents up to date. Don't commit. Report what you changed, where the pictures are, and anything you'd like decided.
