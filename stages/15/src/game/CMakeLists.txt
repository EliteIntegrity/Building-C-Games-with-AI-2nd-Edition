# The game, Wickdown.exe, which wires the parts together. For now it's a
# choice of fight, against a Pale Crawler, two Drip Bats, a Tunnel Worm or
# a Swarm Mother, with the starting deck or one of every card, and a find
# or none, on the debug screens in the screen part, with the fight's log
# and the dev screen, or the list of what's wrong with the data files.
# Every screen draws on the real canvas, which the drawing layer's CanvasApp
# makes, so nothing here draws with SDL itself. WIN32 makes a windowed
# program, so no console window opens beside it.
add_executable(Wickdown WIN32
    main.cpp
    DebugFight.h
    DebugFight.cpp
    FightOffer.h
    FightOffer.cpp
    ProblemApp.h
    ProblemApp.cpp)
target_link_libraries(Wickdown PRIVATE
    rules content platform screen screen_draw SDL3::SDL3)

# The data files it loads as it starts, the ones in the project's data/, as
# the tests and the runner load them, so a change to them shows without a
# build; and the folders of its font and its pictures
target_compile_definitions(Wickdown PRIVATE
    DATA_DIR="${PROJECT_SOURCE_DIR}/data"
    FONT_DIR="${FONT_DIR}"
    PICTURES_DIR="${PICTURES_DIR}")

# SDL3.dll and SDL3_ttf.dll go next to the program, so it runs from Visual
# Studio and the terminal
add_dependencies(Wickdown runtime_dlls)
