# The build of Wickstand, a real-time survivors-like in C++20 with SDL3:
# its seven parts, each a static library made from its folder under src,
# the game, its tools and its tests, and the checks CTest runs beside the
# tests. CMakePresets.json names its builds: three for Windows, and one
# for the browser, made with Emscripten, whose settings are marked "the
# browser" below.
cmake_minimum_required(VERSION 3.25)
project(Wickstand LANGUAGES CXX)

# C++20 everywhere, without the compilers' own extensions
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Use the SDL3 package in third_party, never one installed elsewhere. The
# browser uses Emscripten's own build of SDL3, its port, which a compile
# or link given -sUSE_SDL=3 uses
if(EMSCRIPTEN)
    add_library(SDL3::SDL3 INTERFACE IMPORTED)
    set_target_properties(SDL3::SDL3 PROPERTIES
        INTERFACE_COMPILE_OPTIONS "-sUSE_SDL=3"
        INTERFACE_LINK_OPTIONS "-sUSE_SDL=3")
else()
    find_package(SDL3 REQUIRED CONFIG
        PATHS "${CMAKE_CURRENT_SOURCE_DIR}/third_party/SDL3/cmake"
        NO_DEFAULT_PATH)
endif()

# A run must replay the same on every build, so no compiler may fuse a
# multiply and an add or use fast math (decision 5 in docs/DECISIONS.md):
# not Visual C++'s, nor Clang's, which Emscripten uses and which takes the
# parts of fast math one by one too. Emscripten hands a link's -ffast-math
# to the optimizer it runs on the whole program, so the links' settings
# are read as well as the compiles', and Emscripten adds EMCC_CFLAGS, from
# the environment, to every compile and link
set(unsteady "fp:fast|fp:contract|fast-math|Ofast|ffp-contract=(fast|on)")
string(APPEND unsteady "|ffp-model=(fast|aggressive)")
string(APPEND unsteady "|funsafe-math-optimizations|menable-unsafe-fp-math")
string(APPEND unsteady "|fassociative-math|freciprocal-math|fapprox-func")
string(APPEND unsteady "|fno-signed-zeros|ffinite-math-only")
string(APPEND unsteady "|fno-honor-nans|fno-honor-infinities")
set(EMCC_CFLAGS "$ENV{EMCC_CFLAGS}")
foreach(flags IN ITEMS CMAKE_CXX_FLAGS CMAKE_CXX_FLAGS_DEBUG
        CMAKE_CXX_FLAGS_RELEASE CMAKE_CXX_FLAGS_RELWITHDEBINFO
        CMAKE_CXX_FLAGS_MINSIZEREL CMAKE_EXE_LINKER_FLAGS
        CMAKE_EXE_LINKER_FLAGS_DEBUG CMAKE_EXE_LINKER_FLAGS_RELEASE
        CMAKE_EXE_LINKER_FLAGS_RELWITHDEBINFO
        CMAKE_EXE_LINKER_FLAGS_MINSIZEREL EMCC_CFLAGS)
    if("${${flags}}" MATCHES "${unsteady}")
        message(FATAL_ERROR "${flags} holds \"${${flags}}\", which would "
            "let one build round fractions differently from another")
    endif()
endforeach()

# The browser. Those settings can still arrive later: given to one target
# alone, or in EMCC_CFLAGS as each compile or link runs, and Clang names
# some of them by no macro that base/exact.h could see. So every compile
# and link is run through tests/exact.cmake, which refuses one given any
# of those words, as Emscripten would really receive it, before running
# it. It also runs each with EM_FROZEN_CACHE=1, since Emscripten's cache,
# of the libraries it has built, SDL among them, is in its folder in
# C:\_tools, which is shared and never changed, so every compile and link
# only reads it, however the build is run: by its preset, which sets the
# same for CMake's own trial compiles, or by Ninja or Visual Studio
if(EMSCRIPTEN)
    set(unsteady_words "${CMAKE_CURRENT_BINARY_DIR}/unsteady.txt")
    file(CONFIGURE OUTPUT "${unsteady_words}" CONTENT "${unsteady}\n")
    set(CMAKE_CXX_COMPILER_LAUNCHER "${CMAKE_COMMAND}"
        "-DWORDS=${unsteady_words}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/exact.cmake" --)
    set(CMAKE_CXX_LINKER_LAUNCHER ${CMAKE_CXX_COMPILER_LAUNCHER})
endif()

# A Release build carries Visual C++'s runtime inside each program, rather
# than needing Microsoft's Visual C++ Redistributable installed, so that
# the shipped game runs on any Windows PC with nothing installed first. SDL
# itself needs no runtime of Visual C++'s. Debug builds, and so the
# windows-asan preset's, keep the runtime's DLLs, as before (decision 37)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:DebugDLL>")

# The windows-asan preset turns on AddressSanitizer, which stops a program
# at the first read or write of memory that isn't its own, and every part
# and the tests are built with it. While it's on, Visual C++ can't also
# check the stack with /RTC1 or link in pieces with /INCREMENTAL, so a
# Debug build leaves both out
option(WICKSTAND_ASAN "Build with AddressSanitizer" OFF)
if(WICKSTAND_ASAN)
    if(MSVC)
        add_compile_options(/fsanitize=address)
        string(REPLACE "/RTC1" "" CMAKE_CXX_FLAGS_DEBUG
            "${CMAKE_CXX_FLAGS_DEBUG}")
        string(REGEX REPLACE "/INCREMENTAL( |$)" "/INCREMENTAL:NO\\1"
            CMAKE_EXE_LINKER_FLAGS_DEBUG "${CMAKE_EXE_LINKER_FLAGS_DEBUG}")
    else()
        add_compile_options(-fsanitize=address -fno-omit-frame-pointer)
        add_link_options(-fsanitize=address)
    endif()
endif()

# Gives a target the settings every part of the game is built with: warning
# level 4 with every warning an error, and fractions rounded exactly as
# written, with no multiply and add fused into one step
function(wickstand_settings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /WX /fp:precise /utf-8)
    else()
        target_compile_options(${target} PRIVATE
            -Wall -Wextra -Werror -ffp-contract=off)
    endif()
endfunction()

# Makes one of the seven parts: a static library of every file in its folder
# under src, so a new file needs no change here. The parts it may use come
# after its name, as in the table in docs/ARCHITECTURE.md
function(wickstand_part name)
    file(GLOB sources CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/src/${name}/*.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/${name}/*.h")
    # main.cpp belongs to the program itself rather than to the app's
    # library, so the tests can build it again without SDL's own main
    list(REMOVE_ITEM sources "${CMAKE_CURRENT_SOURCE_DIR}/src/app/main.cpp")
    add_library(${name} STATIC ${sources})
    wickstand_settings(${name})
    if(ARGN)
        target_link_libraries(${name} PUBLIC ${ARGN})
    endif()
endfunction()

# The parts. Every header is included by its part's folder, as in
# "rules/run.h", so src is the one folder for includes. Only the app and
# the look link SDL, so an SDL include anywhere else fails to build
wickstand_part(base)
target_include_directories(base PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
wickstand_part(rules base)
wickstand_part(flow rules base)
wickstand_part(art base)
wickstand_part(sound flow rules base)
wickstand_part(look flow rules art base SDL3::SDL3)
wickstand_part(app look sound flow art rules base SDL3::SDL3)

# Copies SDL3.dll next to a program after each build, so it runs from
# Visual Studio or a double-click. The browser's SDL is built into each
# program, so there's nothing to copy there
function(copy_sdl_next_to target)
    if(EMSCRIPTEN)
        return()
    endif()
    add_custom_command(TARGET ${target} POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different
            "$<TARGET_FILE:SDL3::SDL3>" "$<TARGET_FILE_DIR:${target}>"
        VERBATIM)
endfunction()

# Copies AddressSanitizer's own library next to a program built with it,
# as SDL3.dll is, so that it runs outside Visual Studio's command prompts
# too. Visual C++ keeps the library beside the compiler, and a Debug build
# uses the same one as the others
function(copy_asan_next_to target)
    if(WICKSTAND_ASAN AND MSVC)
        get_filename_component(tools "${CMAKE_CXX_COMPILER}" DIRECTORY)
        add_custom_command(TARGET ${target} POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                "${tools}/clang_rt.asan_dynamic-x86_64.dll"
                "$<TARGET_FILE_DIR:${target}>"
            VERBATIM)
    endif()
endfunction()

# The game. WIN32 makes it a windowed program, so no console window opens
# with it. Its Release build, which is the one shipped, carries Visual
# C++'s runtime inside it, as every program of that build does, so that it
# needs nothing installed but Windows itself (decision 37)
add_executable(Wickstand WIN32 src/app/main.cpp)
wickstand_settings(Wickstand)
target_link_libraries(Wickstand PRIVATE app)
copy_sdl_next_to(Wickstand)
copy_asan_next_to(Wickstand)

# The tools in tools, which are never shipped. The replay tool replays a
# run's record without a window, or the record a crash log holds, and
# prints the fingerprints its run reaches, or with --tally what its run
# did, from tools/tally.cpp, which the tests build too, so it needs only
# the rules, and the flow, which reads a crash log
add_executable(replay tools/replay.cpp tools/tally.cpp)
wickstand_settings(replay)
target_link_libraries(replay PRIVATE flow rules)
copy_asan_next_to(replay)

# The sounds tool writes each of the game's sounds alone to a WAV file, and
# a minute of the cave's ambience and a busy minute of play, so that
# someone can listen to them one by one without playing. It needs only the
# sound, and the parts the sound uses
add_executable(sounds tools/sounds.cpp)
wickstand_settings(sounds)
target_link_libraries(sounds PRIVATE sound)
copy_asan_next_to(sounds)

# The bot, a player in code, which the tests and the batch tool share: what
# it sees of a run, its rules, and the runs it plays through the flow. It's
# every file in tools/bot, whose headers are included by that folder, as in
# "bot/bot.h". The check of borders holds its rules to what it sees
file(GLOB bot_sources CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/tools/bot/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/tools/bot/*.h")
add_library(bot STATIC ${bot_sources})
wickstand_settings(bot)
target_include_directories(bot PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/tools")
target_link_libraries(bot PUBLIC flow rules base)

# The batch tool, in which the bot plays a number of runs from a first seed
# and the tool writes a summary of them and their records. It needs only
# the bot, and the parts the bot uses
add_executable(batch tools/batch.cpp)
wickstand_settings(batch)
target_link_libraries(batch PRIVATE bot)
copy_asan_next_to(batch)

# doctest, the one-header test library, as it came. Its warnings, like
# SDL's, are its own business
add_library(doctest INTERFACE)
target_include_directories(doctest SYSTEM INTERFACE
    "${CMAKE_CURRENT_SOURCE_DIR}/third_party")

# The tests: one program, which also builds main.cpp without SDL's own main
# so that it can run the program's four callbacks itself, and the replay
# tool's tally, tools/tally.cpp, so that it can test the tally in-process
file(GLOB test_sources CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/*.cpp")
add_executable(tests ${test_sources} src/app/main.cpp tools/tally.cpp)
wickstand_settings(tests)
target_compile_definitions(tests PRIVATE SDL_MAIN_HANDLED)
# Whether one program can start another, which the tests of the replay tool
# do: on Windows, but not in a browser or in Node, where Emscripten's SDL has
# no SDL_CreateProcess, SDL_ReadProcess or SDL_DestroyProcess at all. Where
# it can't, those tests are skipped, and their calls on SDL are never built
# And whether a throw can be caught, which the tests of the batch's
# crashes do: on Windows, but not in Node, where Emscripten's programs, as
# they're built here, end at a throw, and so do the batch tool's there
if(EMSCRIPTEN)
    target_compile_definitions(tests PRIVATE WICKSTAND_STARTS_PROGRAMS=0
        WICKSTAND_CATCHES_THROWS=0)
else()
    target_compile_definitions(tests PRIVATE WICKSTAND_STARTS_PROGRAMS=1
        WICKSTAND_CATCHES_THROWS=1)
endif()
target_link_libraries(tests PRIVATE app bot doctest)
copy_sdl_next_to(tests)
copy_asan_next_to(tests)

# The browser. Emscripten makes each program a .js file and a .wasm file,
# and the game a page as well, made from src/app/page.html in place of
# Emscripten's own, in a folder of its own, out/build/web/Wickstand, which
# holds all that a web server needs to send. The game is for browsers
# only, and the tests, the replay tool and the batch tool are for Node,
# which Emscripten's toolchain runs them with. Every program's memory
# grows as it needs, and its stack is a megabyte, as on Windows. The tests
# and the tools for Node end with the code their main returns, so that a
# failure fails CTest. The tests keep their files in memory, as the game
# does in a browser, with
# the golden runs packed in where their source files say they are. The
# replay tool and the batch tool read and write the computer's own files,
# as on Windows, so they can replay any record they're given, and write a
# batch's summary and records where they're told
if(EMSCRIPTEN)
    foreach(program IN ITEMS Wickstand tests replay sounds batch)
        target_link_options(${program} PRIVATE
            -sALLOW_MEMORY_GROWTH=1 -sSTACK_SIZE=1048576)
    endforeach()
    set(page "${CMAKE_CURRENT_SOURCE_DIR}/src/app/page.html")
    set(site "${CMAKE_CURRENT_BINARY_DIR}/Wickstand")
    set_target_properties(Wickstand PROPERTIES
        OUTPUT_NAME index SUFFIX ".html"
        RUNTIME_OUTPUT_DIRECTORY "${site}"
        LINK_DEPENDS "${page}")
    target_link_options(Wickstand PRIVATE
        -sENVIRONMENT=web "SHELL:--shell-file \"${page}\"")
    target_compile_options(tests PRIVATE
        "-ffile-prefix-map=${CMAKE_CURRENT_SOURCE_DIR}=/wickstand")
    set(records "${CMAKE_CURRENT_SOURCE_DIR}/tests/records")
    target_link_options(tests PRIVATE -sENVIRONMENT=node -sEXIT_RUNTIME=1
        "SHELL:--embed-file \"${records}@/wickstand/tests/records\"")
    # The golden runs packed into the tests are what their link reads, so
    # each of their files is one of its inputs, and so is a list of them,
    # made again whenever one is added or taken away, since a file taken
    # away would otherwise leave the link as it was
    file(GLOB packed CONFIGURE_DEPENDS "${records}/*")
    list(SORT packed)
    list(JOIN packed "\n" packed_list)
    set(packed_names "${CMAKE_CURRENT_BINARY_DIR}/packed-records.txt")
    file(CONFIGURE OUTPUT "${packed_names}" CONTENT "${packed_list}\n")
    set_property(TARGET tests APPEND PROPERTY LINK_DEPENDS
        ${packed} "${packed_names}")
    # What each link makes beside its .html or .js file, which Ninja would
    # otherwise never miss: the game's script, and every program's
    # WebAssembly. Named as what follows the link, they're its outputs, so
    # one gone missing makes the link run again
    add_custom_command(TARGET Wickstand POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E true
        BYPRODUCTS "${site}/index.js" "${site}/index.wasm" VERBATIM)
    foreach(program IN ITEMS tests replay sounds batch)
        add_custom_command(TARGET ${program} POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E true
            BYPRODUCTS "${CMAKE_CURRENT_BINARY_DIR}/${program}.wasm"
            VERBATIM)
    endforeach()
    foreach(program IN ITEMS replay batch)
        target_link_options(${program} PRIVATE
            -sENVIRONMENT=node -sEXIT_RUNTIME=1 -sNODERAWFS=1)
    endforeach()
endif()

# Sets a variable to how the checks' scripts run a program: by its own
# file, or in the browser's build, by a launcher beside it that runs it in
# Node, as CTest itself runs the tests there
function(program_for_scripts target variable)
    if(NOT EMSCRIPTEN)
        set(${variable} "$<TARGET_FILE:${target}>" PARENT_SCOPE)
        return()
    endif()
    list(JOIN CMAKE_CROSSCOMPILING_EMULATOR "\" \"" node)
    if(CMAKE_HOST_WIN32)
        set(launcher "$<TARGET_FILE_DIR:${target}>/${target}.cmd")
        set(script "@\"${node}\" \"%~dp0${target}.js\" %*\r\n")
    else()
        set(launcher "$<TARGET_FILE_DIR:${target}>/${target}.sh")
        set(script "#!/bin/sh\nexec \"${node}\" ")
        string(APPEND script "\"$(dirname \"$0\")/${target}.js\" \"$@\"\n")
    endif()
    file(GENERATE OUTPUT "${launcher}" CONTENT "${script}"
        FILE_PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE)
    set(${variable} "${launcher}" PARENT_SCOPE)
endfunction()
program_for_scripts(tests tests_program)
program_for_scripts(replay replay_program)
# The batch tool's launcher is for running it in Node by hand, as in
# out\build\web\batch.cmd --runs 100, since no script runs it
program_for_scripts(batch batch_program)

# What CTest runs, the tests and the checks beside them, is set out in
# tests/checks.cmake, which shares this file's folders and settings
include(tests/checks.cmake)
