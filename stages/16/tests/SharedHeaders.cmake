# The shared headers: the headers in src/rules that docs/ARCHITECTURE.md
# lists under "Where the Parts Meet", by kind, which change only with the
# owner's OK. The include check reads these lists to see which parts may
# include each one, and the contract check reads them to hold each one to
# its hash in tests/contracts.sha256. When one is added, list it here too.
# Any other header in src/rules is the rules' own, which only the rules and
# the programs may include.
# From Chapter 16, the map, the outcomes and the run's numbers are in the
# vocabulary, and the run is a front, as the fight is
set(SHARED_KINDS vocabulary fronts Choice Event View Hash)
set(SHARED_vocabulary Card.h Catalog.h Effect.h Enemy.h Find.h Map.h
    Outcome.h Part.h Perk.h Status.h Trigger.h Tuning.h)
set(SHARED_fronts Fight.h Record.h Run.h)
set(SHARED_Choice Choice.h)
set(SHARED_Event Event.h)
set(SHARED_View View.h)
set(SHARED_Hash Hash.h)

# From Chapter 15, the drawing layer's shared header, in src/screen/draw:
# the canvas that every screen draws through, which docs/ARCHITECTURE.md
# lists with the others. The tests may include it too, as screen/draw:Canvas,
# so a test can hand a screen the recording canvas, and the contract check
# holds it to its hash with the rest. Any other header in src/screen/draw is
# the drawing layer's own
set(SHARED_DRAW Canvas.h)
