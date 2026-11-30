# The check of the settings that each compile and link of the browser's
# build is really given, which CMake runs every one of them through, as
# its launcher. It refuses a command, failing by the words "fractions must
# be exact", if it holds any setting that would let one build round
# fractions differently from another, as Emscripten would receive it: on
# its own command line, in a file of arguments named there by an @, or in
# EMCC_CFLAGS, which Emscripten adds to every command as it runs. That
# sees what base/exact.h can't, a setting given to one target alone that
# Clang names by no macro, such as -ffp-model=fast. Otherwise it runs the
# command with EM_FROZEN_CACHE=1, so that Emscripten only reads its cache,
# and ends as the command did. Decision 5 in docs/DECISIONS.md says why.
#
# CMakeLists.txt makes it the launcher as
#
#     cmake -D WORDS=<file> -P tests/exact.cmake -- <command>...
#
# where the file holds the settings to refuse, as one regular expression,
# the one CMakeLists.txt checks its own settings by.
cmake_minimum_required(VERSION 3.29)

if(NOT DEFINED WORDS OR NOT EXISTS "${WORDS}")
    message(FATAL_ERROR "Name the file of settings to refuse, with "
        "-D WORDS=<file>, before -P and the command")
endif()
file(READ "${WORDS}" unsteady)
string(STRIP "${unsteady}" unsteady)

# The command, which is everything after the --
math(EXPR last "${CMAKE_ARGC} - 1")
set(command "")
set(begun FALSE)
foreach(at RANGE ${last})
    if(begun)
        list(APPEND command "${CMAKE_ARGV${at}}")
    elseif(CMAKE_ARGV${at} STREQUAL "--")
        set(begun TRUE)
    endif()
endforeach()
if(NOT command)
    message(FATAL_ERROR "Give the command to run after --")
endif()

# Each setting the command will really be given, with what a file of
# arguments holds, and EMCC_CFLAGS as it is now
set(given "")
foreach(argument IN LISTS command)
    list(APPEND given "${argument}")
    if(argument MATCHES "^@(.+)$" AND EXISTS "${CMAKE_MATCH_1}")
        file(READ "${CMAKE_MATCH_1}" held)
        list(APPEND given "${held}")
    endif()
endforeach()
if(NOT "$ENV{EMCC_CFLAGS}" STREQUAL "")
    list(APPEND given "EMCC_CFLAGS=$ENV{EMCC_CFLAGS}")
endif()
foreach(setting IN LISTS given)
    if(setting MATCHES "${unsteady}")
        message(FATAL_ERROR "Wickstand's fractions must be exact, but this "
            "command is given ${CMAKE_MATCH_0}, which would let one build "
            "round them differently from another, in \"${setting}\"")
    endif()
endforeach()

set(ENV{EM_FROZEN_CACHE} 1)
execute_process(COMMAND ${command} RESULT_VARIABLE result)
if(NOT result MATCHES "^[0-9]+$")
    message(FATAL_ERROR "The command stopped: ${result}")
endif()
cmake_language(EXIT ${result})
