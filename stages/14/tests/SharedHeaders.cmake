# The shared headers: the headers in src/rules that docs/ARCHITECTURE.md
# lists under "Where the Parts Meet", by kind, which change only with the
# owner's OK. The include check reads these lists to see which parts may
# include each one, and the contract check reads them to hold each one to
# its hash in tests/contracts.sha256. When one is added, list it here too.
# Any other header in src/rules is the rules' own, which only the rules and
# the programs may include.
set(SHARED_KINDS vocabulary fronts Choice Event View Hash)
set(SHARED_vocabulary Card.h Catalog.h Effect.h Enemy.h Find.h Part.h
    Perk.h Status.h Trigger.h)
set(SHARED_fronts Fight.h Record.h)
set(SHARED_Choice Choice.h)
set(SHARED_Event Event.h)
set(SHARED_View View.h)
set(SHARED_Hash Hash.h)
