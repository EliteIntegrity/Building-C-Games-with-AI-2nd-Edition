# The check of the contract. The contract is the files that a brief fixes
# before a job is done against them: the rules' fronts and the systems'
# declarations, the rules' tests and their helpers, the sound's and the
# art's fronts and the tests of the fronts, and the stored records.
# tests/contract.txt lists each of them with the SHA-256 hash of its text,
# and this check fails when a listed file is missing or its text no longer
# has its hash. So a change to the contract can't pass without a change to
# the list, which stands out in a diff. It also fails on a file of those
# kinds that the list doesn't hold, so that a new one can't be left out of
# it by mistake, and when the list names no file, since a check that
# passes on nothing is telling a lie.
#
# CTest runs it as
#
#     cmake -D TOP=<folder> -D LIST=<file> -P tests/contract.cmake
#
# where the list's paths are from the folder. Given -D EXPECT=<file> as
# well, it passes only if the faults it finds are exactly the lines of that
# file. That's how it shows it finds them. Each path may be named in full
# or from wherever the check is run.
cmake_minimum_required(VERSION 3.25)

if(NOT DEFINED TOP OR NOT DEFINED LIST)
    message(FATAL_ERROR "Name the game's folder and the contract's list, "
        "with -D TOP=<folder> -D LIST=<file>")
endif()

# Each path named in full, with forward slashes. A path that isn't full is
# taken from wherever the check is run
foreach(path IN ITEMS TOP LIST EXPECT)
    if(DEFINED ${path})
        cmake_path(SET ${path} NORMALIZE "${${path}}")
        cmake_path(ABSOLUTE_PATH ${path} NORMALIZE)
    endif()
endforeach()
string(REGEX REPLACE "([^:/])/+$" "\\1" TOP "${TOP}")

# The list as its faults name it: from the folder, if it's inside it
file(RELATIVE_PATH list_name "${TOP}" "${LIST}")
if(list_name MATCHES "^\\.\\./")
    set(list_name "${LIST}")
endif()

# Adds a fault to the list, from the pieces of its message
function(fault)
    string(CONCAT text ${ARGN})
    set(faults ${faults} "${text}" PARENT_SCOPE)
endfunction()

# The hash of a file's text. Windows line endings become Unix ones first,
# as git makes them, so that a file's hash doesn't hang on how it was
# checked out
function(text_hash path out)
    file(READ "${path}" text)
    string(REPLACE "\r\n" "\n" text "${text}")
    string(SHA256 hash "${text}")
    set(${out} "${hash}" PARENT_SCOPE)
endfunction()

# A SHA-256 hash, written as 64 hexadecimal digits, small or capital
string(REPEAT "[0-9a-fA-F]" 64 hex64)

# Each line of the list, with CMake's list marks turned into others, so
# that splitting it at its newlines can't go wrong
file(READ "${LIST}" text)
string(REPLACE "\r" "" text "${text}")
string(REPLACE "\\" "/" text "${text}")
string(REPLACE ";" "," text "${text}")
string(REPLACE "[" "(" text "${text}")
string(REPLACE "]" ")" text "${text}")
string(REPLACE "\n" ";" rows "${text}")

set(faults "")
set(seen "")
set(number 0)
foreach(row IN LISTS rows)
    math(EXPR number "${number} + 1")
    string(STRIP "${row}" row)
    # A blank line, or a note after a #, lists no file
    if(row STREQUAL "" OR row MATCHES "^#")
        continue()
    endif()
    if(row MATCHES "^(${hex64})[ \t]+([^ \t].*)$")
        string(TOLOWER "${CMAKE_MATCH_1}" listed)
        set(file "${CMAKE_MATCH_2}")
    elseif(row MATCHES "^[^ \t]+$")
        # A path alone, with its hash still to come
        set(listed "")
        set(file "${row}")
    else()
        fault("${list_name}: line ${number} isn't a hash and a path")
        continue()
    endif()

    if(file IN_LIST seen)
        fault("${file}: is in the list twice")
        continue()
    endif()
    list(APPEND seen "${file}")
    if(NOT EXISTS "${TOP}/${file}" OR IS_DIRECTORY "${TOP}/${file}")
        fault("${file}: is in the contract, but there's no such file")
        continue()
    endif()
    # A fault's words can't hold a semicolon, which would split it in two
    text_hash("${TOP}/${file}" now)
    if(listed STREQUAL "")
        fault("${file}: has no hash in the list yet, and its line would be "
            "${now}  ${file}")
    elseif(NOT now STREQUAL listed)
        fault("${file}: has changed since its hash was listed, and its line "
            "would now be ${now}  ${file}")
    endif()
endforeach()

# Every file of the contract's kinds that the list doesn't hold, which no
# hash would guard: the rules' fronts and systems.h, the rules' tests and
# the helpers they share, whose names begin with rules_, the sound's and
# the art's fronts, the tests of a front, whose names end in
# _front_tests.cpp, and the stored records, though not their fingerprints.
# Windows doesn't mind the case of a name, so neither does this
set(kinds
    src/rules/events.h src/rules/record.h src/rules/run.h
    src/rules/systems.h src/rules/tuning.h src/rules/world.h
    tests/rules_*.cpp tests/rules_*.h src/sound/sound.h src/art/art.h
    tests/*_front_tests.cpp tests/records/*.txt)
set(held "${seen}")
list(TRANSFORM held TOLOWER)
foreach(kind IN LISTS kinds)
    file(GLOB found LIST_DIRECTORIES false RELATIVE "${TOP}" "${TOP}/${kind}")
    list(SORT found)
    foreach(file IN LISTS found)
        string(TOLOWER "${file}" lower)
        if(NOT lower IN_LIST held)
            text_hash("${TOP}/${file}" now)
            fault("${file}: is of a kind the contract holds, but isn't in the "
                "list, and its line would be ${now}  ${file}")
        endif()
    endforeach()
endforeach()

# A list that names no file would pass on nothing, so it fails
list(LENGTH seen count)
if(count EQUAL 0)
    message(FATAL_ERROR "There's nothing to check: ${LIST} names no file "
        "of the contract.")
endif()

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
        "and no others, in ${count} listed files")
elseif(faults)
    list(LENGTH faults fault_count)
    list(JOIN faults "\n  " found)
    set(noun "faults")
    if(fault_count EQUAL 1)
        set(noun "fault")
    endif()
    message(FATAL_ERROR "${fault_count} ${noun} in the contract:\n"
        "  ${found}\n"
        "The contract's files change only when a brief changes them. When "
        "one does, or adds one, the new lines above go into ${list_name}, "
        "in place of the old ones or beside them, so that the change "
        "stands out in the diff.")
else()
    message(STATUS "All ${count} of the contract's files are as "
        "${list_name} has them, and it holds every file of their kinds")
endif()
