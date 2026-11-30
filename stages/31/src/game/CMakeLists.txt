# The game, Wickdown.exe, which wires the parts together. From Chapter 16
# it's a whole run, RunGame: the title, the map, a screen for each kind of
# place, the run's fights on the card table, with the fight's log and the
# dev screen, and the run's end, saved after every choice; or the list of
# what's wrong with the data files. The title opens the practice fights,
# DebugFight: the choice of fight from before, whose fights take their
# cards back.
# Every screen draws on the real canvas, which the drawing layer's CanvasApp
# makes, so nothing here draws with SDL itself. WIN32 makes a windowed
# program, so no console window opens beside it.
add_executable(Wickdown WIN32
    main.cpp
    DebugFight.h
    DebugFight.cpp
    DebugFightSaves.cpp
    DeviceApp.h
    DeviceApp.cpp
    FightOffer.h
    FightOffer.cpp
    ProblemApp.h
    ProblemApp.cpp
    RunGame.h
    RunGame.cpp
    RunGameChecks.cpp
    RunGameSaves.cpp
    RunGameScreens.cpp
    RunGameSound.cpp
    RunSave.h
    RunSave.cpp
    Version.h)
target_link_libraries(Wickdown PRIVATE
    rules content words platform sound screen screen_draw SDL3::SDL3)

# The data files it loads as it starts, the ones in the project's data/, as
# the tests and the runner load them, so a change to them shows without a
# build; the folders of its font and its pictures; and from Chapter 20, its
# assets folder, which holds its sounds and music, as the real sound finds
# them. From Chapter 24, the browser's build makes the game the page, whose
# folders for these are in the page's own files, as src/platform/Page.cmake
# says. From Chapter 30's seams, as the owner decided, the windows-release
# build, the one that ships, names them from the program's folder, as the
# release's folder holds them, data, font, assets/pictures and assets, and
# the platform makes that the working folder as it starts, so a copy of
# that folder runs whole wherever it is, as docs/SHIP.md says; Debug and
# the tests read the project's own, as before
if(EMSCRIPTEN)
    wickdown_page(Wickdown)
elseif(CMAKE_BUILD_TYPE STREQUAL "Release")
target_compile_definitions(Wickdown PRIVATE
    DATA_DIR="data"
    FONT_DIR="font"
    PICTURES_DIR="assets/pictures"
    ASSETS_DIR="assets")
else()
target_compile_definitions(Wickdown PRIVATE
    DATA_DIR="${PROJECT_SOURCE_DIR}/data"
    FONT_DIR="${FONT_DIR}"
    PICTURES_DIR="${PICTURES_DIR}"
    ASSETS_DIR="${PROJECT_SOURCE_DIR}/assets")
endif()

# SDL3.dll and SDL3_ttf.dll go next to the program, so it runs from Visual
# Studio and the terminal
add_dependencies(Wickdown runtime_dlls)
