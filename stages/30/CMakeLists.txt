# Builds Wickdown, a C++20 deckbuilder that uses SDL3: the rules, the
# content, from Chapter 26 the bot, the platform, the sound, the screens and
# the drawing layer they draw through, each a library of its own, and the
# programs that use them, the game, the runner, the two test programs and
# the real canvas's harness.
# CMakePresets.json holds the three ways to build it, windows-debug,
# windows-release and windows-asan, which is windows-debug with
# AddressSanitizer, and from Chapter 24 a fourth, web, for the browser, made
# with Emscripten where it's set up, whose settings are in the branches
# marked "the browser's build", which no Windows build reads.
cmake_minimum_required(VERSION 3.25)

# C as well as C++, from Chapter 20, for SDL3_mixer, which the sound part
# builds from its source in third_party
project(Wickdown LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# The SDL3 package in third_party holds x64 libraries only. The browser's
# build is WebAssembly, and uses Emscripten's own SDL3
if(NOT EMSCRIPTEN AND NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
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

# From Chapter 30's seams, as the owner decided for the release, as
# Wickstand's is: a Release build carries Visual C++'s runtime inside each
# program, so the release's Wickdown.exe needs no DLL but Windows' own and
# SDL's, on a computer with nothing installed first. Debug builds, the
# windows-asan preset's among them, keep the runtime's DLLs, as before
if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:DebugDLL>")
endif()

# The browser's build, from Chapter 24, as docs/WEB.md says: every warning
# Emscripten's Clang gives by default is an error, as /WX makes them on
# Windows. Emscripten's cache, where its ports of SDL3 and SDL3_ttf are
# built already, is in C:\_tools, which nothing changes, so every compile
# and link only reads it, with EM_FROZEN_CACHE, however the build is run:
# by its preset, which sets it for CMake's own trial compiles too, or by
# Ninja or Visual Studio. A build that wants a port the cache hasn't got
# fails, rather than fetch it. From Chapter 25, -Wswitch, one of Clang's
# warnings, which finds switches that Visual C++'s /W4 doesn't, is an error
# too, since every switch on an enum names its cases, as docs/SAME.md says
if(EMSCRIPTEN)
    add_compile_options(-Werror)
    set(frozen "${CMAKE_COMMAND}" -E env EM_FROZEN_CACHE=1)
    foreach(language C CXX)
        set(CMAKE_${language}_COMPILER_LAUNCHER ${frozen})
        set(CMAKE_${language}_LINKER_LAUNCHER ${frozen})
    endforeach()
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
# the computer. The browser's build uses Emscripten's own, its ports, SDL
# 3.4.2 and SDL_ttf 3.2.2, which a compile or link given -sUSE_SDL=3 or
# -sUSE_SDL_TTF=3 takes from its cache, so they're named here as SDL3's
# package names them, for every part to use as it does on Windows, and
# SDL3::Headers for SDL3_mixer, which looks for it
if(EMSCRIPTEN)
    foreach(port SDL3::SDL3 SDL3::Headers SDL3_ttf::SDL3_ttf)
        add_library(${port} INTERFACE IMPORTED GLOBAL)
    endforeach()
    set_target_properties(SDL3::SDL3 SDL3::Headers PROPERTIES
        INTERFACE_COMPILE_OPTIONS "-sUSE_SDL=3"
        INTERFACE_LINK_OPTIONS "-sUSE_SDL=3")
    set_target_properties(SDL3_ttf::SDL3_ttf PROPERTIES
        INTERFACE_COMPILE_OPTIONS "-sUSE_SDL_TTF=3"
        INTERFACE_LINK_OPTIONS "-sUSE_SDL_TTF=3"
        INTERFACE_LINK_LIBRARIES SDL3::SDL3)
else()
find_package(SDL3 REQUIRED CONFIG
    PATHS "${CMAKE_CURRENT_SOURCE_DIR}/third_party/SDL3/cmake"
    NO_DEFAULT_PATH)
find_package(SDL3_ttf REQUIRED CONFIG
    PATHS "${CMAKE_CURRENT_SOURCE_DIR}/third_party/SDL3_ttf/cmake"
    NO_DEFAULT_PATH)
endif()

# Copies SDL3.dll and SDL3_ttf.dll into the top of the build folder, so the
# programs that need them run from Visual Studio and the terminal. Each of
# those depends on this, so it's done before they're linked, and only here,
# so two programs built at once never copy the same file at once. In the
# browser's build, SDL is built into each program, so there's nothing to copy
if(EMSCRIPTEN)
    add_custom_target(runtime_dlls)
else()
add_custom_target(runtime_dlls
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different
        "$<TARGET_FILE:SDL3::SDL3>" "$<TARGET_FILE:SDL3_ttf::SDL3_ttf>"
        "${CMAKE_BINARY_DIR}"
    VERBATIM)
endif()

# The folders the game finds its font and its pictures in, as Debug and the
# tests name them: Roboto Mono in third_party, and the pictures in
# assets/pictures. From Chapter 30's seams, the windows-release build names
# its own from the program's folder, as src/game/CMakeLists.txt says
set(FONT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/RobotoMono")
set(PICTURES_DIR "${CMAKE_CURRENT_SOURCE_DIR}/assets/pictures")

enable_testing()

add_subdirectory(src/rules)
add_subdirectory(src/content)
add_subdirectory(src/bot)
add_subdirectory(src/words)
add_subdirectory(src/platform)
add_subdirectory(src/sound)
add_subdirectory(src/screen)
add_subdirectory(src/game)
add_subdirectory(src/runner)
add_subdirectory(tests)
