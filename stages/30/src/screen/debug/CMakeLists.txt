# The debug screens, in the namespace screen::debug: the choice of a
# practice fight, the fight's door to the card table, its log, the dev
# screen and the list of the data's problems, with the drawing they share.
# The run's fights show their log and the dev screen too
target_sources(screen PRIVATE
    DebugDraw.h
    DebugDraw.cpp
    DevScreen.h
    DevScreen.cpp
    FightChoice.h
    FightChoice.cpp
    FightLog.h
    FightLog.cpp
    FightScreen.h
    FightScreen.cpp
    ProblemList.h
    ProblemList.cpp
    ScrollList.h
    ScrollList.cpp)
