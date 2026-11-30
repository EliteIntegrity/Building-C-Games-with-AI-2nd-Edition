# The platform: SDL's main callbacks, the letterboxed window, from Chapter
# 23 the pointer and where the game runs, the saves folder, and from
# Chapter 24 the assets. It's the only part that changes for the browser. A
# program that links it starts in MainCallbacks.cpp, which calls makeApp(),
# and the program defines that. From Chapter 24, the browser's build has a
# side of its own, in the branch below, which no Windows build reads.
if(EMSCRIPTEN)
    # The browser's side: its assets, in place of Windows' Assets.cpp, the
    # page's storage, and the page itself
    add_library(platform STATIC
        App.h
        Assets.h
        BrowserAssets.cpp
        Browser.h
        Browser.cpp
        BrowserPage.h
        BrowserPage.cpp
        MainCallbacks.cpp
        Pointer.h
        Pointer.cpp
        Saves.h
        Saves.cpp
        Window.h
        Window.cpp)
else()
add_library(platform STATIC
    App.h
    Assets.h
    Assets.cpp
    Browser.h
    Browser.cpp
    MainCallbacks.cpp
    Pointer.h
    Pointer.cpp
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
