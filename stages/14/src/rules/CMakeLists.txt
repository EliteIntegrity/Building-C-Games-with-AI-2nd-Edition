# The rules: a fight in plain C++, with no SDL, no files and no clock. The
# library isn't linked to SDL, so an SDL include here won't compile.
add_library(rules STATIC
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
    EnemyName.h
    EnemyName.cpp
    Event.h
    Fight.h
    Fight.cpp
    FightEffects.cpp
    FightSteps.h
    FightSteps.cpp
    Find.h
    Hash.h
    Moments.cpp
    Perk.h
    PerkRules.h
    PerkRules.cpp
    Plans.cpp
    Record.h
    Record.cpp
    Rng.h
    Rng.cpp
    SavedFight.h
    SavedFight.cpp
    StarterFight.h
    StarterFight.cpp
    Status.h
    Status.cpp
    StatusRules.h
    StatusRules.cpp
    Trigger.h
    View.h)

# Every part's headers are included from src/, as in "rules/Fight.h".
target_include_directories(rules PUBLIC "${PROJECT_SOURCE_DIR}/src")
