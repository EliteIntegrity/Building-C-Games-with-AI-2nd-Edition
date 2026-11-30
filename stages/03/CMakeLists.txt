# Builds the game: a C++20 deckbuilder that uses SDL3.
cmake_minimum_required(VERSION 3.25)
project(CaveDeckbuilder LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Use the SDL3 package in third_party, never another copy on the computer.
find_package(SDL3 REQUIRED CONFIG
    PATHS "${CMAKE_CURRENT_SOURCE_DIR}/third_party/SDL3/cmake"
    NO_DEFAULT_PATH)

# WIN32 makes a windowed program, so no console window opens beside it.
add_executable(CaveDeckbuilder WIN32
    src/main.cpp
    src/battle.cpp src/battle.h
    src/run.cpp src/run.h
    src/game.cpp src/game.h
    src/art.cpp src/art.h
    src/canvas.cpp src/canvas.h
    src/font.cpp src/font.h
    src/sound.cpp src/sound.h
    src/shots.cpp src/shots.h)
target_link_libraries(CaveDeckbuilder PRIVATE SDL3::SDL3)

# Ask the compiler to warn about everything worth a second look.
if(MSVC)
    target_compile_options(CaveDeckbuilder PRIVATE /W4)
endif()

# Copy SDL3.dll next to the program after each build, so it runs from
# Visual Studio.
add_custom_command(TARGET CaveDeckbuilder POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different
        "$<TARGET_FILE:SDL3::SDL3>" "$<TARGET_FILE_DIR:CaveDeckbuilder>"
    VERBATIM)
