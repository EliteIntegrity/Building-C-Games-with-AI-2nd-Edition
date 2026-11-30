# The rules: a fight in plain C++, with no SDL, no files and no clock. The
# library isn't linked to SDL, so an SDL include here won't compile.
add_library(rules STATIC
    Card.h
    Card.cpp
    Catalog.h
    Catalog.cpp
    Choice.h
    Effect.h
    Enemy.h
    Enemy.cpp
    EnemyName.h
    EnemyName.cpp
    Event.h
    Fight.h
    Fight.cpp
    FightSteps.h
    FightSteps.cpp
    Hash.h
    Record.h
    Record.cpp
    Rng.h
    Rng.cpp
    StarterFight.h
    StarterFight.cpp
    View.h)

# Every part's headers are included from src/, as in "rules/Fight.h".
target_include_directories(rules PUBLIC "${PROJECT_SOURCE_DIR}/src")
