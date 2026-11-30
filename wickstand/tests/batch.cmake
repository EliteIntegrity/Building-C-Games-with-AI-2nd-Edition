# The check of the batch tool: a short run the bot plays from a seed, with
# its steering and its cards taken at random, frozen as its summary, its
# record and the fingerprint its record replays to, and played afresh by
# every build's batch tool, Windows's and Node's, each into a folder
# emptied first. It fails unless the fresh summary and records are the
# frozen ones, line for line, and unless each record replays with the
# replay tool to the frozen fingerprint. So a change to the bot, or to the
# flow it plays through, that changes what it does, fails it, as do two
# builds that play the same seed differently. It also fails when the
# frozen folder holds no summary, since a check that passes on nothing is
# telling a lie.
#
# CTest runs it as
#
#     cmake -D PROGRAM=<batch> -D WORDS=<words> -D OUT=<folder>
#           -D FROZEN=<folder> -D REPLAY=<replay> -P tests/batch.cmake
#
# where WORDS are the batch tool's words, a list split by semicolons, and
# FROZEN holds summary.txt, records and fingerprints.txt, with a line of a
# record's name and its fingerprint for each record. Given no PROGRAM, it
# checks what's already in OUT. Given -D EXPECT=<file> as well, it passes
# only if the faults it finds are exactly the lines of that file. That's
# how it shows it finds them. Each path may be named in full or from
# wherever the check is run.
#
# To freeze a run afresh, after a change that changes the bot's play on
# purpose, play it into tests/batch/frozen as the CTest line in
# tests/checks.cmake does, and write fingerprints.txt from the replay tool.
cmake_minimum_required(VERSION 3.25)

if(NOT DEFINED OUT OR NOT DEFINED FROZEN OR NOT DEFINED REPLAY)
    message(FATAL_ERROR "Name the folders and the replay tool, with "
        "-D OUT=<folder> -D FROZEN=<folder> -D REPLAY=<replay>")
endif()

# Each path named in full, with forward slashes. A path that isn't full is
# taken from wherever the check is run
foreach(path IN ITEMS PROGRAM OUT FROZEN REPLAY EXPECT)
    if(DEFINED ${path})
        cmake_path(SET ${path} NORMALIZE "${${path}}")
        cmake_path(ABSOLUTE_PATH ${path} NORMALIZE)
    endif()
endforeach()

# Adds a fault to the list, from the pieces of its message
function(fault)
    string(CONCAT text ${ARGN})
    set(faults ${faults} "${text}" PARENT_SCOPE)
endfunction()

# Sets a variable to a file's lines, without the carriage returns a
# Windows checkout may give them
function(lines_of path variable)
    file(STRINGS "${path}" lines)
    list(TRANSFORM lines REPLACE "\r$" "")
    set(${variable} "${lines}" PARENT_SCOPE)
endfunction()

# A frozen folder with no summary would pass on nothing, so it fails
if(NOT EXISTS "${FROZEN}/summary.txt")
    message(FATAL_ERROR "There's nothing to check: ${FROZEN} holds no "
        "summary.txt. Name the frozen run's folder, such as "
        "tests/batch/frozen, with -D FROZEN=<folder>.")
endif()

set(faults "")

# The run played afresh, into a folder emptied first
if(DEFINED PROGRAM)
    file(REMOVE_RECURSE "${OUT}")
    execute_process(COMMAND "${PROGRAM}" ${WORDS} --out "${OUT}"
        RESULT_VARIABLE exit OUTPUT_QUIET ERROR_VARIABLE said)
    if(NOT exit EQUAL 0)
        message(FATAL_ERROR "The batch tool ended with ${exit}:\n${said}")
    endif()
endif()

# The summary, line for line
if(NOT EXISTS "${OUT}/summary.txt")
    fault("summary.txt: wasn't written")
else()
    lines_of("${FROZEN}/summary.txt" want)
    lines_of("${OUT}/summary.txt" got)
    list(LENGTH want wanted)
    list(LENGTH got found)
    if(NOT wanted EQUAL found)
        fault("summary.txt: has ${found} lines, not ${wanted}")
    else()
        math(EXPR last "${wanted} - 1")
        foreach(i RANGE ${last})
            list(GET want ${i} a)
            list(GET got ${i} b)
            if(NOT a STREQUAL b)
                math(EXPR line "${i} + 1")
                fault("summary.txt: line ${line} differs")
            endif()
        endforeach()
    endif()
endif()

# The records, each the frozen one and replaying to its fingerprint
file(GLOB frozen_records RELATIVE "${FROZEN}/records" "${FROZEN}/records/*")
file(GLOB fresh_records RELATIVE "${OUT}/records" "${OUT}/records/*")
list(SORT frozen_records)
list(SORT fresh_records)
if(NOT frozen_records STREQUAL fresh_records)
    list(JOIN frozen_records ", " wanted)
    list(JOIN fresh_records ", " found)
    fault("records: are ${found}, not ${wanted}")
endif()
lines_of("${FROZEN}/fingerprints.txt" prints)
foreach(name IN LISTS frozen_records)
    if(NOT EXISTS "${OUT}/records/${name}")
        continue()
    endif()
    lines_of("${FROZEN}/records/${name}" want)
    lines_of("${OUT}/records/${name}" got)
    if(NOT want STREQUAL got)
        fault("records/${name}: differs from the frozen record")
    endif()
    set(print "")
    foreach(line IN LISTS prints)
        if(line MATCHES "^${name} ([0-9a-f]+)$")
            set(print "${CMAKE_MATCH_1}")
        endif()
    endforeach()
    execute_process(COMMAND "${REPLAY}" "${OUT}/records/${name}"
        RESULT_VARIABLE exit OUTPUT_VARIABLE replayed
        ERROR_VARIABLE said OUTPUT_STRIP_TRAILING_WHITESPACE)
    if(print STREQUAL "")
        fault("records/${name}: has no frozen fingerprint")
    elseif(NOT exit EQUAL 0)
        fault("records/${name}: wouldn't replay: ${said}")
    elseif(NOT replayed STREQUAL print)
        fault("records/${name}: replays to ${replayed}, not ${print}")
    endif()
endforeach()

if(DEFINED EXPECT)
    lines_of("${EXPECT}" expected)
    list(SORT faults)
    list(SORT expected)
    if(NOT faults STREQUAL expected)
        list(JOIN faults "\n  " found)
        list(JOIN expected "\n  " wanted)
        message(FATAL_ERROR "The check found:\n  ${found}\n"
            "but it should have found:\n  ${wanted}")
    endif()
    list(LENGTH expected count)
    message(STATUS "The check found all ${count} faults it should, and "
        "no others")
elseif(faults)
    list(JOIN faults "\n  " found)
    message(FATAL_ERROR "The batch tool's run isn't the frozen one:\n"
        "  ${found}\nIf the bot's play changed on purpose, freeze it again "
        "as the top of tests/batch.cmake says.")
else()
    list(LENGTH frozen_records count)
    message(STATUS "The batch tool played the frozen run, and its ${count} "
        "record(s) replay to their fingerprints")
endif()
