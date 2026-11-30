# The rules: a fight, and from Chapter 16 a whole run, in plain C++, with no
# SDL, no files and no clock. The library isn't linked to SDL, so an SDL
# include here won't compile.
add_library(rules STATIC
    Allowed.cpp
    Amounts.h
    Amounts.cpp
    Card.h
    Card.cpp
    Catalog.h
    Catalog.cpp
    Choice.h
    Describe.h
    Describe.cpp
    Effect.h
    Enemy.h
    Enemy.cpp
    Event.h
    Fight.h
    Fight.cpp
    FightEffects.cpp
    FightSteps.h
    FightSteps.cpp
    Find.h
    Hash.h
    Map.h
    Map.cpp
    Moments.cpp
    Outcome.h
    Perk.h
    PerkRules.h
    PerkRules.cpp
    Plans.cpp
    Record.h
    Record.cpp
    Rng.h
    Rng.cpp
    Run.h
    Run.cpp
    RunAllows.cpp
    RunOutcomes.cpp
    RunSetup.cpp
    RunSteps.h
    RunSteps.cpp
    RunView.h
    SavedFight.h
    SavedFight.cpp
    StarterFight.h
    StarterFight.cpp
    Status.h
    Status.cpp
    StatusRules.h
    StatusRules.cpp
    TakeBack.cpp
    Trigger.h
    Tuning.h
    View.h)

# Every part's headers are included from src/, as in "rules/Fight.h".
target_include_directories(rules PUBLIC "${PROJECT_SOURCE_DIR}/src")
