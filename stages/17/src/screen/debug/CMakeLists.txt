# The debug screens, in the namespace screen::debug: the choice of fight,
# the fight, its log, the dev screen and the list of the data's problems,
# which the game shows until the run's screens and the card table take
# their places, with the drawing they share
target_sources(screen PRIVATE
    DebugDraw.h
    DebugDraw.cpp
    DevScreen.h
    DevScreen.cpp
    EnemyDraw.h
    EnemyDraw.cpp
    FightChoice.h
    FightChoice.cpp
    FightDraw.h
    FightDraw.cpp
    FightLog.h
    FightLog.cpp
    FightScreen.h
    FightScreen.cpp
    ProblemList.h
    ProblemList.cpp
    ScrollList.h
    ScrollList.cpp)
