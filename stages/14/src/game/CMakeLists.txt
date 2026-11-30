# The game, Wickdown.exe. For now it's a choice of fight, against a Pale
# Crawler, two Drip Bats, a Tunnel Worm or a Swarm Mother, with the starting
# deck or one of every card, and a find or none, shown in SDL's debug text,
# with the fight's log and the dev screen, or the list of what's wrong with
# the data files. WIN32 makes a windowed program, so no console window opens
# beside it.
add_executable(Wickdown WIN32
    main.cpp
    DebugDraw.h
    DebugDraw.cpp
    DebugFight.h
    DebugFight.cpp
    DevScreen.h
    DevScreen.cpp
    EnemyDraw.h
    EnemyDraw.cpp
    EventText.h
    EventText.cpp
    FightChoice.h
    FightChoice.cpp
    FightDraw.h
    FightDraw.cpp
    FightLog.h
    FightLog.cpp
    LogText.h
    LogText.cpp
    PartText.h
    PartText.cpp
    ProblemList.h
    ProblemList.cpp
    ScrollList.h
    ScrollList.cpp)
target_link_libraries(Wickdown PRIVATE rules content platform SDL3::SDL3)

# The data files it loads as it starts: the ones in the project's data/,
# as the tests and the runner load them, so a change to them shows without
# a build
target_compile_definitions(Wickdown PRIVATE
    DATA_DIR="${PROJECT_SOURCE_DIR}/data")

# Copy SDL3.dll next to the program after each build, so it runs from
# Visual Studio and the terminal.
add_custom_command(TARGET Wickdown POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different
        "$<TARGET_FILE:SDL3::SDL3>" "$<TARGET_FILE_DIR:Wickdown>"
    VERBATIM)
