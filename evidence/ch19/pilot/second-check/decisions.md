# The Lead's Decisions on the Second Check, Chapters 16 and 20

26 November 2026. The first build's Chapter 16 and 20 tests found eight rules where the two games differ, as `report.md` lists. For each, the lead chose one game's rule.

**Adopted from the first build,** by a follow-up to the run's builder:
- A camp's trim is refused at a lamp level of 10, so a camp's choice is never wasted.
- A cache gives silver when the hero already has every find, so no cache is empty.
- Arriving at a place wakes the finds' `place_entered` trigger, as the design's list of moments says.

**Kept as ours,** each marked to fail once, with its reason:
- The map shows the bottom's boss below the lamplight. It's always at the bottom, so showing it hides nothing a player needs.
- A discovery's option may take a card before its other outcomes. The design leaves it open.
- The tuning's placeholder weights for rare cards and camps, which Part 5's balance runs set.
- The music's base layer at its own level in the Dark, and the lamp's flicker every 2.5 to 6 seconds in the Dim, both of which the design leaves open.

The three tests skipped as not comparable stay skipped, each with its reason.

**Afterward:** the 50 silver stays a fixed number for now, and moves into the run's tuning with Part 5's balance work. The data still can't name `place_entered`, so no find uses it yet. Opening it changes the data's contract, so it waits for the content that needs it. Committed on `run` as `f5513a7`.
