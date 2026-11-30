# Builds Wickdown, a C++20 deckbuilder that uses SDL3: the rules, the
# content, the platform, the sound, the screens and the drawing layer they
# draw through, each a library of its own, and the programs that use them, the
# game, the runner, the two test programs and the real canvas's harness.
# CMakePresets.json holds the three ways to build it, windows-debug,
# windows-release and windows-asan, which is windows-debug with
# AddressSanitizer.
cmake_minimum_required(VERSION 3.25)

# C as well as C++, from Chapter 20, for SDL3_mixer, which the sound part
# builds from its source in third_party
project(Wickdown LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# The SDL3 package in third_party holds x64 libraries only.
if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "Wickdown builds for x64 only, because the SDL3 "
        "package in third_party holds x64 libraries only. In a terminal, "
        "start Visual Studio's x64 build tools first, as AGENTS.md shows.")
endif()

# Every warning is an error. /utf-8 reads the code as UTF-8, and stores its
# text that way, as the browser's compiler will. SDL3_mixer, which is other
# people's code, keeps its own warning level, as src/sound/CMakeLists.txt
# says.
if(MSVC)
    add_compile_options(/W4 /WX /utf-8)
endif()

# With WICKDOWN_ASAN on, as the windows-asan preset sets it, every program
# is built with AddressSanitizer, which stops a program at its first bad use
# of memory and says where, such as a reference kept to an enemy that a
# call has since moved. Visual C++ can't use it with its run-time checks,
# /RTC1, or with incremental linking, so they're left out, from SDL3_mixer's
# C as well as our C++.
option(WICKDOWN_ASAN "Build every program with AddressSanitizer" OFF)
if(WICKDOWN_ASAN)
    if(NOT MSVC)
        message(FATAL_ERROR "WICKDOWN_ASAN is for Visual C++ only, so far")
    endif()
    add_compile_options(/fsanitize=address)
    string(REPLACE "/RTC1" "" CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG}")
    string(REPLACE "/RTC1" "" CMAKE_C_FLAGS_DEBUG "${CMAKE_C_FLAGS_DEBUG}")
    string(REGEX REPLACE "/INCREMENTAL[^ ]*" "" CMAKE_EXE_LINKER_FLAGS_DEBUG
        "${CMAKE_EXE_LINKER_FLAGS_DEBUG}")
    add_link_options(/INCREMENTAL:NO)
endif()

# The programs go in the top of the build folder, where SDL3.dll and
# SDL3_ttf.dll are copied.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")

# Use the SDL3 and SDL3_ttf packages in third_party, never other copies on
# the computer.
find_package(SDL3 REQUIRED CONFIG
    PATHS "${CMAKE_CURRENT_SOURCE_DIR}/third_party/SDL3/cmake"
    NO_DEFAULT_PATH)
find_package(SDL3_ttf REQUIRED CONFIG
    PATHS "${CMAKE_CURRENT_SOURCE_DIR}/third_party/SDL3_ttf/cmake"
    NO_DEFAULT_PATH)

# Copies SDL3.dll and SDL3_ttf.dll into the top of the build folder, so the
# programs that need them run from Visual Studio and the terminal. Each of
# those depends on this, so it's done before they're linked, and only here,
# so two programs built at once never copy the same file at once.
add_custom_target(runtime_dlls
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different
        "$<TARGET_FILE:SDL3::SDL3>" "$<TARGET_FILE:SDL3_ttf::SDL3_ttf>"
        "${CMAKE_BINARY_DIR}"
    VERBATIM)

# The folders the game finds its font and its pictures in: Roboto Mono in
# third_party, and the pictures in assets/pictures, which has none yet, so
# every picture is drawn as a labeled box until the art arrives
set(FONT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/RobotoMono")
set(PICTURES_DIR "${CMAKE_CURRENT_SOURCE_DIR}/assets/pictures")

enable_testing()

add_subdirectory(src/rules)
add_subdirectory(src/content)
add_subdirectory(src/platform)
add_subdirectory(src/sound)
add_subdirectory(src/screen)
add_subdirectory(src/game)
add_subdirectory(src/runner)
add_subdirectory(tests)
