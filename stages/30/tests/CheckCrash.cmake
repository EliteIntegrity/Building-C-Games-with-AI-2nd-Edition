# From Part 6's review: the crash check of a real game, as docs/SHIP.md
# says, which CTest runs as crash in the windows-debug preset:
#
#     cmake -DGAME=<Wickdown.exe> -DRUNNER=<runner.exe> -DWORK=<a folder>
#           -P tests/CheckCrash.cmake
#
# It copies the game, with SDL's DLLs beside it, into a folder of its own
# for each case, under WORK, so its saves folder is the copy's, and starts
# it there in a child process, unseen and silent, with WICKDOWN_CRASH_CHECK
# set as each case asks: 1, the crash check's error; fault, a real fault,
# which must end the game within FAULT_SECONDS and leave its log, with no
# error dialog, which would keep it open; other, an error the game didn't
# raise, whose words the log mustn't carry; and practice, a practice fight
# with a known choice before the error, whose log runner crash replays as
# runner events replays its record. Then it starts the practice case's copy
# again, with WICKDOWN_TITLE_CHECK, to see the log renamed unchanged.
cmake_minimum_required(VERSION 3.25)

foreach(needed GAME RUNNER WORK)
    if(NOT DEFINED ${needed})
        message(FATAL_ERROR "Say ${needed}: cmake -DGAME=<Wickdown.exe> "
            "-DRUNNER=<runner.exe> -DWORK=<a folder> -P "
            "${CMAKE_SCRIPT_MODE_FILE}")
    endif()
endforeach()

# How long, in seconds, a case may take, from its start to its end, and a
# fault, which must end at once
set(CASE_SECONDS 30)
set(FAULT_SECONDS 15)

# The code a crash closes the game with, and its log's first lines' words
set(CRASH_EXIT 3)
set(ERROR_LINE "error the crash check's error, at the title's first frame")
set(FAULT_LINE
    "error a fault: the game read or wrote memory that isn't there")
set(OTHER_LINE "error an unexpected error")

get_filename_component(built "${GAME}" DIRECTORY)
set(problems "")

# Starts a fresh copy of the game, in WORK/<name>, with this variable of
# the environment set to this, and sets <name>_CODE, <name>_SAID, what it
# said in SDL's log, <name>_SECONDS, how long it ran, and <name>_LOG, its
# crash log's text, or "" if it left none
function(start_copy name variable value)
    set(copy "${WORK}/${name}")
    if(NOT variable STREQUAL "WICKDOWN_TITLE_CHECK")
        file(REMOVE_RECURSE "${copy}")
        file(MAKE_DIRECTORY "${copy}")
        file(COPY "${GAME}" "${built}/SDL3.dll" "${built}/SDL3_ttf.dll"
            DESTINATION "${copy}")
    endif()
    string(TIMESTAMP started "%s")
    execute_process(
        COMMAND "${CMAKE_COMMAND}" -E env SDL_VIDEO_DRIVER=offscreen
            SDL_AUDIO_DRIVER=dummy "${variable}=${value}"
            "${copy}/Wickdown.exe"
        WORKING_DIRECTORY "${WORK}"
        RESULT_VARIABLE code
        OUTPUT_VARIABLE out
        ERROR_VARIABLE said
        TIMEOUT ${CASE_SECONDS})
    string(TIMESTAMP ended "%s")
    math(EXPR seconds "${ended} - ${started}")
    set(log "")
    if(EXISTS "${copy}/saves/crash.txt")
        file(READ "${copy}/saves/crash.txt" log)
    endif()
    set(${name}_CODE "${code}" PARENT_SCOPE)
    set(${name}_SAID "${out}${said}" PARENT_SCOPE)
    set(${name}_SECONDS "${seconds}" PARENT_SCOPE)
    set(${name}_LOG "${log}" PARENT_SCOPE)
endfunction()

# Notes a problem with a case, in these words, joined
function(problem)
    string(CONCAT words ${ARGV})
    set(problems "${problems}  ${words}\n" PARENT_SCOPE)
endfunction()

# Checks that a case crashed as a crash must, leaving a log that says the
# version and this error line, and nothing of the player's
macro(check_crashed name line)
    if(NOT "${${name}_CODE}" STREQUAL "${CRASH_EXIT}")
        problem("${name}: the game closed with ${${name}_CODE}, not "
            "${CRASH_EXIT}, in ${${name}_SECONDS} s. It said:\n${${name}_SAID}")
    elseif(${name}_LOG STREQUAL "")
        problem("${name}: the game left no saves\\crash.txt")
    else()
        if(NOT ${name}_LOG MATCHES "^crash\nversion [0-9.]+\ndata [0-9a-f]+\n")
            problem("${name}: the log doesn't start as one: ${${name}_LOG}")
        endif()
        string(FIND "${${name}_LOG}" "\n${line}\nrecord\n" at)
        if(at LESS 0)
            problem("${name}: the log doesn't say \"${line}\":\n"
                "${${name}_LOG}")
        endif()
        foreach(told "Private" "home-pc" "$ENV{USERNAME}" "${WORK}")
            if(NOT told STREQUAL "")
                string(FIND "${${name}_LOG}" "${told}" at)
                if(at GREATER_EQUAL 0)
                    problem("${name}: the log names ${told}")
                endif()
            endif()
        endforeach()
    endif()
endmacro()

file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")

# The crash check's error, which the game raises itself
start_copy(error WICKDOWN_CRASH_CHECK 1)
check_crashed(error "${ERROR_LINE}")

# A real fault, which ends the game at once, with its log and no dialog
start_copy(fault WICKDOWN_CRASH_CHECK fault)
check_crashed(fault "${FAULT_LINE}")
if(fault_SECONDS GREATER FAULT_SECONDS)
    problem("fault: the game took ${fault_SECONDS} s to end, over "
        "${FAULT_SECONDS}")
endif()

# An error the game didn't raise, whose words the log never carries
start_copy(other WICKDOWN_CRASH_CHECK other)
check_crashed(other "${OTHER_LINE}")

# A practice fight with a known choice, which runner crash replays as
# runner events replays its record
start_copy(practice WICKDOWN_CRASH_CHECK practice)
check_crashed(practice "${ERROR_LINE}")
if(NOT practice_LOG MATCHES "\nseed 22\n")
    problem("practice: the log isn't of seed 22:\n${practice_LOG}")
endif()
string(FIND "${practice_LOG}" "\nrecord\n" at)
if(at GREATER_EQUAL 0)
    math(EXPR from "${at} + 8")
    string(SUBSTRING "${practice_LOG}" ${from} -1 record)
    file(WRITE "${WORK}/practice-record.txt" "${record}")
    execute_process(
        COMMAND "${RUNNER}" crash "${WORK}/practice/saves/crash.txt"
        RESULT_VARIABLE crashed OUTPUT_VARIABLE crash_said)
    execute_process(COMMAND "${RUNNER}" events "${WORK}/practice-record.txt"
        RESULT_VARIABLE evented OUTPUT_VARIABLE events_said)
    string(REPLACE "\r\n" "\n" crash_said "${crash_said}")
    string(REPLACE "\r\n" "\n" events_said "${events_said}")
    set(second "The record ends at the last choice made before the error, ")
    string(APPEND second "choice 1\n")
    if(NOT crashed EQUAL 0 OR NOT evented EQUAL 0)
        problem("practice: runner crash closed with ${crashed}, and runner "
            "events with ${evented}:\n${crash_said}")
    elseif(NOT crash_said MATCHES "^A crash in Wickdown [0-9.]+, at seed 22: ")
        problem("practice: runner crash didn't say the crash:\n${crash_said}")
    else()
        string(FIND "${crash_said}" "\n" first_end)
        math(EXPR rest_at "${first_end} + 1")
        string(SUBSTRING "${crash_said}" ${rest_at} -1 rest)
        if(NOT rest STREQUAL "${second}${events_said}")
            problem("practice: runner crash, after its first line, isn't "
                "the line that says where the record ends and runner events' "
                "replay:\n${rest}\n---\n${events_said}")
        endif()
    endif()
endif()

# Started again, the practice case's copy renames its log unchanged, byte
# for byte
set(left "${practice_LOG}")
start_copy(practice WICKDOWN_TITLE_CHECK 1)
set(renamed "${WORK}/practice/saves/last-crash.txt")
if(NOT practice_CODE EQUAL 0)
    problem("again: the game closed with ${practice_CODE}, not 0")
elseif(EXISTS "${WORK}/practice/saves/crash.txt" OR NOT EXISTS "${renamed}")
    problem("again: saves\\crash.txt wasn't renamed saves\\last-crash.txt")
else()
    file(READ "${renamed}" kept)
    if(NOT kept STREQUAL left)
        problem("again: saves\\last-crash.txt isn't the log as it was left")
    endif()
endif()

if(NOT problems STREQUAL "")
    message(FATAL_ERROR "The crash check found these problems:\n${problems}")
endif()
message(STATUS "The crash check passed: the error, a fault in "
    "${fault_SECONDS} s, another error and a practice fight each left their "
    "log, and the log was renamed unchanged")
