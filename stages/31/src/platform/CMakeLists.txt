# The platform: SDL's main callbacks, the letterboxed window, from Chapter
# 23 the pointer and where the game runs, the saves folder, and from
# Chapter 24 the assets. It's the only part that changes for the browser. A
# program that links it starts in MainCallbacks.cpp, which calls makeApp(),
# and the program defines that. From Chapter 24, the browser's build has a
# side of its own, in the branch below, which no Windows build reads.
if(EMSCRIPTEN)
    # The browser's side: the page's storage, and the page itself. From
    # Chapter 25, its assets aren't in it, as below
    add_library(platform STATIC
        App.h
        Assets.h
        Browser.h
        Browser.cpp
        BrowserPage.h
        BrowserPage.cpp
        Crash.h
        Crash.cpp
        MainCallbacks.cpp
        Pointer.h
        Pointer.cpp
        ProgramFolder.h
        ProgramFolder.cpp
        SaveQueue.cpp
        Saves.h
        Saves.cpp
        Window.h
        Window.cpp)

    # From Chapter 25, the two sides of the assets, each given to a program
    # as it's built, as "The Pictures in Node" in docs/SAME.md says: the
    # page's, BrowserAssets.cpp, to the page alone, as wickdown_page() in
    # Page.cmake gives it, and Windows', Assets.cpp, to the programs that
    # run in Node, which has no page, as tests/CMakeLists.txt gives it. Each
    # is a library of objects, so whatever it's given to holds it whole
    add_library(platform_page_assets OBJECT Assets.h BrowserAssets.cpp)
    add_library(platform_file_assets OBJECT Assets.h Assets.cpp)
    foreach(side platform_page_assets platform_file_assets)
        target_include_directories(${side} PUBLIC "${PROJECT_SOURCE_DIR}/src")
        target_link_libraries(${side} PUBLIC SDL3::SDL3)
    endforeach()
else()
add_library(platform STATIC
    App.h
    Assets.h
    Assets.cpp
    Browser.h
    Browser.cpp
    Crash.h
    Crash.cpp
    MainCallbacks.cpp
    Pointer.h
    Pointer.cpp
    ProgramFolder.h
    ProgramFolder.cpp
    SaveQueue.cpp
    Saves.h
    Saves.cpp
    Window.h
    Window.cpp)
endif()
target_include_directories(platform PUBLIC "${PROJECT_SOURCE_DIR}/src")
target_link_libraries(platform PUBLIC SDL3::SDL3)

# From Chapter 24, the browser's build: where the game finds its files in
# the page's own, as docs/WEB.md says, and the function that makes the
# page, which the game's CMakeLists.txt calls
if(EMSCRIPTEN)
    include("${CMAKE_CURRENT_SOURCE_DIR}/Page.cmake")
endif()
