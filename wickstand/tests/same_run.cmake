# The check that a run is the same on two builds. It replays every record
# in a folder with two replay tools, such as a Windows build's and the web
# build's in Node, a second at a time, and fails unless the two print the
# same fingerprint at every second of every record, and the same at its
# end, saying at which second of which record they first part. It also
# fails when either can't replay a record, or prints for it anything but a
# line for each whole second of its steps and one for its end, as
# tests/seconds.cmake tells, since two tools that print nothing, or the
# same few lines, agree on nothing. And it fails when the two tools are
# one and the same, which can only agree with itself, and when the folder
# holds no record, since a check that passes on nothing is telling a lie.
#
# CTest runs it in the web build, after check.cmd has built the Windows
# ones, as
#
#     cmake -D RECORDS=<folder> -D FIRST=<replay> -D SECOND=<replay>
#           -P tests/same_run.cmake
#
# Each replay tool is a program, run as "<replay> --seconds <record>", or a
# folder of what one printed for each record, named after it, such as
# wander.printed for wander.txt, as the planted faults in tests/same_run
# give. Given -D EXPECT=<file> as well, it passes only if the faults it
# finds are exactly the lines of that file. That's how it shows it finds
# them. Each path may be named in full or from wherever the check is run,
# and each fault names the replay tools as they were given.
cmake_minimum_required(VERSION 3.25)

if(NOT DEFINED RECORDS OR NOT DEFINED FIRST OR NOT DEFINED SECOND)
    message(FATAL_ERROR "Name the folder of records and the two replay "
        "tools, with -D RECORDS=<folder> -D FIRST=<replay> "
        "-D SECOND=<replay>")
endif()

# Each path named in full, with forward slashes, though the faults name
# the replay tools as they were given. A path that isn't full is taken
# from wherever the check is run
set(first_name "${FIRST}")
set(second_name "${SECOND}")
foreach(path IN ITEMS RECORDS FIRST SECOND EXPECT)
    if(DEFINED ${path})
        cmake_path(SET ${path} NORMALIZE "${${path}}")
        cmake_path(ABSOLUTE_PATH ${path} NORMALIZE)
    endif()
endforeach()
string(REGEX REPLACE "([^:/])/+$" "\\1" RECORDS "${RECORDS}")

# What a replay tool prints a second at a time, and how it's told whole
include("${CMAKE_CURRENT_LIST_DIR}/seconds.cmake")

# Adds a fault to the list, from the pieces of its message
function(fault)
    string(CONCAT text ${ARGN})
    set(faults ${faults} "${text}" PARENT_SCOPE)
endfunction()

# Sets a variable to the lines a replay tool prints for a record a second
# at a time, and another to whether it could replay it at all: by running
# the tool, or by reading what it printed, from a folder
function(replay_lines tool name lines_out ok_out)
    set(printed "")
    set(ok FALSE)
    if(IS_DIRECTORY "${tool}")
        if(EXISTS "${tool}/${name}.printed")
            file(READ "${tool}/${name}.printed" printed)
            set(ok TRUE)
        endif()
    elseif(EXISTS "${tool}")
        execute_process(COMMAND "${tool}" --seconds "${RECORDS}/${name}.txt"
            OUTPUT_VARIABLE printed ERROR_QUIET RESULT_VARIABLE result)
        if(result EQUAL 0)
            set(ok TRUE)
        endif()
    endif()
    string(REPLACE "\r" "" printed "${printed}")
    string(STRIP "${printed}" printed)
    string(REPLACE ";" "," printed "${printed}")
    string(REPLACE "\n" ";" printed "${printed}")
    set(${lines_out} "${printed}" PARENT_SCOPE)
    set(${ok_out} ${ok} PARENT_SCOPE)
endfunction()

# A replay tool that isn't there would make every record a fault, so it
# stops the check at once, saying which, and how it's made
foreach(tool IN ITEMS FIRST SECOND)
    if(NOT EXISTS "${${tool}}")
        string(TOLOWER "${tool}" side)
        message(FATAL_ERROR "There's no replay tool at ${${side}_name}. "
            "Build it first, as check.cmd does, building every Windows "
            "preset before the web's.")
    endif()
endforeach()

file(GLOB files LIST_DIRECTORIES false RELATIVE "${RECORDS}"
    "${RECORDS}/*.txt")
list(SORT files)

# A check that finds no record would pass on nothing, so it fails instead,
# whether the folder is missing or holds no record
if(NOT files)
    set(why "isn't a folder")
    if(IS_DIRECTORY "${RECORDS}")
        set(why "holds no record")
    endif()
    message(FATAL_ERROR "There's nothing to check: ${RECORDS} ${why}. Name "
        "a folder of records, such as tests/records, with "
        "-D RECORDS=<folder>.")
endif()

set(faults "")

# One replay tool given twice, even by two names for one file or folder,
# can only agree with itself, so the records aren't replayed at all
file(REAL_PATH "${FIRST}" first_real)
file(REAL_PATH "${SECOND}" second_real)
if(first_real STREQUAL second_real)
    fault("${first_name} and ${second_name} are one replay tool, which can "
        "only agree with itself")
    set(files "")
endif()

foreach(file IN LISTS files)
    string(REGEX REPLACE "\\.txt$" "" name "${file}")
    replay_lines("${FIRST}" "${name}" first_lines first_ok)
    replay_lines("${SECOND}" "${name}" second_lines second_ok)
    set(whole TRUE)
    foreach(side IN ITEMS first second)
        if(NOT ${side}_ok)
            fault("${file}: ${${side}_name} couldn't replay it")
            set(whole FALSE)
            continue()
        endif()
        seconds_fault("${RECORDS}/${file}" "${${side}_lines}"
            "${${side}_name}" wrong ending)
        if(NOT wrong STREQUAL "")
            fault("${file}: ${wrong}")
            set(whole FALSE)
        endif()
    endforeach()
    if(NOT whole)
        continue()
    endif()

    # Both are whole, so they hold as many lines, and the first line where
    # the two differ is the second they part, or their end, the last line
    set(line 0)
    foreach(first_line second_line IN ZIP_LISTS first_lines second_lines)
        math(EXPR line "${line} + 1")
        if(NOT first_line STREQUAL second_line)
            set(at "second ${line}")
            if(first_line MATCHES "^end ")
                set(at "the end")
            endif()
            fault("${file}: the two part at ${at}, where ${first_name} "
                "prints \"${first_line}\" and ${second_name} prints "
                "\"${second_line}\"")
            break()
        endif()
    endforeach()
endforeach()

list(LENGTH files count)
if(DEFINED EXPECT)
    file(STRINGS "${EXPECT}" expected)
    list(TRANSFORM expected REPLACE "\r$" "")
    list(SORT faults)
    list(SORT expected)
    if(NOT faults STREQUAL expected)
        list(JOIN faults "\n  " found)
        list(JOIN expected "\n  " wanted)
        message(FATAL_ERROR "The check found:\n  ${found}\n"
            "but it should have found:\n  ${wanted}")
    endif()
    list(LENGTH expected expected_count)
    message(STATUS "The check found all ${expected_count} faults it should, "
        "and no others, in ${count} records")
elseif(faults)
    list(LENGTH faults fault_count)
    list(JOIN faults "\n  " found)
    set(noun "faults")
    if(fault_count EQUAL 1)
        set(noun "fault")
    endif()
    message(FATAL_ERROR "${fault_count} ${noun} in replaying the records "
        "on two builds:\n  ${found}\n"
        "A record replays the same on every build only if the rules and "
        "base keep the habits under \"The Same Run on Every Build\" in "
        "docs/ARCHITECTURE.md.")
else()
    message(STATUS "${first_name} and ${second_name} print the same "
        "fingerprints at every second of all ${count} records")
endif()
