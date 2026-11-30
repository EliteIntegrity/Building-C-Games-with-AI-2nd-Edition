# Builds Wickdown, a C++20 deckbuilder that uses SDL3: the rules, the content
# and the platform, each a library of its own, and the programs that use
# them, the game, the runner and the two test programs. CMakePresets.json
# holds the three ways to build it, windows-debug, windows-release and
# windows-asan, which is windows-debug with AddressSanitizer.
cmake_minimum_required(VERSION 3.25)
project(Wickdown LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# The SDL3 package in third_party holds x64 libraries only.
if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "Wickdown builds for x64 only, because the SDL3 "
        "package in third_party holds x64 libraries only. In a terminal, "
        "start Visual Studio's x64 build tools first, as AGENTS.md shows.")
endif()

# Every warning is an error. /utf-8 reads the code as UTF-8, and stores its
# text that way, as the browser's compiler will.
if(MSVC)
    add_compile_options(/W4 /WX /utf-8)
endif()

# With WICKDOWN_ASAN on, as the windows-asan preset sets it, every program
# is built with AddressSanitizer, which stops a program at its first bad use
# of memory and says where, such as a reference kept to an enemy that a
# call has since moved. Visual C++ can't use it with its run-time checks,
# /RTC1, or with incremental linking, so they're left out.
option(WICKDOWN_ASAN "Build every program with AddressSanitizer" OFF)
if(WICKDOWN_ASAN)
    if(NOT MSVC)
        message(FATAL_ERROR "WICKDOWN_ASAN is for Visual C++ only, so far")
    endif()
    add_compile_options(/fsanitize=address)
    string(REPLACE "/RTC1" "" CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG}")
    string(REGEX REPLACE "/INCREMENTAL[^ ]*" "" CMAKE_EXE_LINKER_FLAGS_DEBUG
        "${CMAKE_EXE_LINKER_FLAGS_DEBUG}")
    add_link_options(/INCREMENTAL:NO)
endif()

# The programs go in the top of the build folder, where SDL3.dll is copied.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")

# Use the SDL3 package in third_party, never another copy on the computer.
find_package(SDL3 REQUIRED CONFIG
    PATHS "${CMAKE_CURRENT_SOURCE_DIR}/third_party/SDL3/cmake"
    NO_DEFAULT_PATH)

enable_testing()

add_subdirectory(src/rules)
add_subdirectory(src/content)
add_subdirectory(src/platform)
add_subdirectory(src/game)
add_subdirectory(src/runner)
add_subdirectory(tests)
