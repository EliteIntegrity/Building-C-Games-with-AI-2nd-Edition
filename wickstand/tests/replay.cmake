# The check of the replay tool. It replays every record in a folder with the
# tool, and fails unless the tool prints the fingerprint saved beside each
# one, and unless its fingerprints at every second have a line for each
# whole second of the record's steps, at the right step, and end with that
# same fingerprint, as tests/seconds.cmake tells. It also fails when the
# folder holds no record, since a check that passes on nothing is telling
# a lie.
#
# CTest runs it as
#
#     cmake -D RECORDS=<folder> -D PROGRAM=<replay> -P tests/replay.cmake
#
# Each record is a .txt file, with its fingerprint in a .fingerprint file of
# the same name, as the golden runs in tests/records are. Given
# -D EXPECT=<file> as well, it passes only if the faults it finds are
# exactly the lines of that file. That's how it shows it finds them. Each
# path may be named in full or from wherever the check is run.
cmake_minimum_required(VERSION 3.25)

if(NOT DEFINED RECORDS OR NOT DEFINED PROGRAM)
    message(FATAL_ERROR "Name the folder of records and the replay tool, "
        "with -D RECORDS=<folder> -D PROGRAM=<replay>")
endif()

# What the replay tool prints a second at a time, and how it's told whole
include("${CMAKE_CURRENT_LIST_DIR}/seconds.cmake")

# Each path named in full, with forward slashes. A path that isn't full is
# taken from wherever the check is run
foreach(path IN ITEMS RECORDS PROGRAM EXPECT)
    if(DEFINED ${path})
        cmake_path(SET ${path} NORMALIZE "${${path}}")
        cmake_path(ABSOLUTE_PATH ${path} NORMALIZE)
    endif()
endforeach()
string(REGEX REPLACE "([^:/])/+$" "\\1" RECORDS "${RECORDS}")

# Adds a fault to the list, from the pieces of its message
function(fault)
    string(CONCAT text ${ARGN})
    set(faults ${faults} "${text}" PARENT_SCOPE)
endfunction()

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
foreach(file IN LISTS files)
    string(REGEX REPLACE "\\.txt$" "" name "${file}")
    set(saved_path "${RECORDS}/${name}.fingerprint")
    if(NOT EXISTS "${saved_path}")
        fault("${file}: has no fingerprint saved beside it, in "
            "${name}.fingerprint")
        continue()
    endif()
    file(READ "${saved_path}" saved)
    string(STRIP "${saved}" saved)
    string(TOLOWER "${saved}" saved)

    # The fingerprint alone, once the record's last call is made
    execute_process(COMMAND "${PROGRAM}" "${RECORDS}/${file}"
        OUTPUT_VARIABLE printed ERROR_QUIET RESULT_VARIABLE result)
    string(STRIP "${printed}" printed)
    if(NOT result EQUAL 0)
        fault("${file}: the replay tool couldn't replay it")
        continue()
    elseif(NOT printed MATCHES "^${hex16}$")
        fault("${file}: the replay tool printed something other than a "
            "fingerprint")
        continue()
    elseif(NOT printed STREQUAL saved)
        fault("${file}: the replay tool prints another fingerprint than the "
            "${saved} that ${name}.fingerprint holds")
        continue()
    endif()

    # The fingerprints at every second: a line for each whole second of
    # the record's steps, and one for its end, with the same fingerprint
    execute_process(COMMAND "${PROGRAM}" --seconds "${RECORDS}/${file}"
        OUTPUT_VARIABLE seconds ERROR_QUIET RESULT_VARIABLE result)
    if(NOT result EQUAL 0)
        fault("${file}: the replay tool couldn't replay it a second at a "
            "time")
        continue()
    endif()
    string(REPLACE "\r" "" seconds "${seconds}")
    string(STRIP "${seconds}" seconds)
    string(REPLACE "\n" ";" lines "${seconds}")
    seconds_fault("${RECORDS}/${file}" "${lines}" "the replay tool" wrong
        ending)
    if(NOT wrong STREQUAL "")
        fault("${file}: ${wrong}")
    elseif(NOT ending STREQUAL printed)
        fault("${file}: the replay tool's fingerprints at every second end "
            "with another than the one it prints alone")
    endif()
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
    message(FATAL_ERROR "${fault_count} ${noun} in replaying the records:\n"
        "  ${found}\n"
        "The test of the golden runs, in tests/rules_golden_tests.cpp, says "
        "whether the rules reach each saved fingerprint, and the replay tool "
        "is tools/replay.cpp.")
else()
    message(STATUS "The replay tool prints the saved fingerprint of all "
        "${count} records, alone and at every second")
endif()
