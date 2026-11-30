# The check of sizes. It reads every file of code in a folder and the
# folders under it, and fails when a line is longer than 80 characters or a
# file is longer than 500 lines, as the standing orders in AGENTS.md ask.
# Code is C++, CMake, the presets, and scripts and web pages of any kind.
# Other people's code in third_party, what the builds and Visual Studio
# make, and this check's own planted faults in tests/sizes are left out. It
# also fails when it finds no code at all, since a check that passes on
# nothing is telling a lie.
#
# CTest runs it as
#
#     cmake -D TOP=<folder> -P tests/sizes.cmake
#
# The folder may be named in full or from wherever the check is run.
# Given -D EXPECT=<file> as well, it passes only if the faults it finds are
# exactly the lines of that file. That's how it shows it finds them, with
# -D MOST_LINES=<lines> set low, so that a file too long can be short.
cmake_minimum_required(VERSION 3.25)

if(NOT DEFINED TOP)
    message(FATAL_ERROR "Name the folder to check, with -D TOP=<folder>")
endif()

# The longest a line may be, in characters, and a file, in lines
set(LONGEST 80)
if(NOT DEFINED MOST_LINES)
    set(MOST_LINES 500)
endif()

# What counts as code, by how a file's name ends. A web page's template,
# such as page.html.in, which Emscripten fills in as it would a page named
# .html, is a web page too
set(code "\\.(h|hh|hpp|hxx|inl|c|cc|cpp|cxx|cmake|json|cmd|bat|ps1|sh|py")
string(APPEND code "|js|mjs|html|html\\.in|css)$|(^|/)CMakeLists\\.txt$")

# The folders left out: other people's code, what the builds and Visual
# Studio make, git's own, and this check's planted faults
set(left_out third_party build out .vs .git tests/sizes)

# The folder and the file of faults named in full, with forward slashes,
# since file(GLOB) can make paths relative only to a folder named in full.
# A path that isn't full is taken from wherever the check is run
cmake_path(SET TOP NORMALIZE "${TOP}")
cmake_path(ABSOLUTE_PATH TOP NORMALIZE)
string(REGEX REPLACE "([^:/])/+$" "\\1" TOP "${TOP}")
if(DEFINED EXPECT)
    cmake_path(SET EXPECT NORMALIZE "${EXPECT}")
    cmake_path(ABSOLUTE_PATH EXPECT NORMALIZE)
endif()

# Adds a fault to the list, from the pieces of its message
function(fault)
    string(CONCAT text ${ARGN})
    set(faults ${faults} "${text}" PARENT_SCOPE)
endfunction()

# Every file of code, found folder by folder from the top, so that the
# folders left out, which can hold thousands of files, are never searched
set(files "")
file(GLOB entries LIST_DIRECTORIES true RELATIVE "${TOP}" "${TOP}/*")
foreach(entry IN LISTS entries)
    if(entry IN_LIST left_out)
        continue()
    elseif(IS_DIRECTORY "${TOP}/${entry}")
        file(GLOB_RECURSE found LIST_DIRECTORIES false RELATIVE "${TOP}"
            "${TOP}/${entry}/*")
        list(APPEND files ${found})
    else()
        list(APPEND files "${entry}")
    endif()
endforeach()
foreach(folder IN LISTS left_out)
    string(REPLACE "." "\\." folder "${folder}")
    list(FILTER files EXCLUDE REGEX "^${folder}/")
endforeach()
list(FILTER files INCLUDE REGEX "${code}")
list(SORT files)

# A check that finds no code to read would pass on nothing, so it fails
# instead, whether the folder is missing or holds no code
if(NOT files)
    set(why "isn't a folder")
    if(IS_DIRECTORY "${TOP}")
        set(why "holds no file of code")
    endif()
    message(FATAL_ERROR "There's nothing to check: ${TOP} ${why}. Name the "
        "game's folder, with -D TOP=<folder>.")
endif()

set(faults "")
foreach(file IN LISTS files)
    file(READ "${TOP}/${file}" text)
    string(REPLACE "\r" "" text "${text}")

    # A line for each newline, and one more for a last line without one
    string(LENGTH "${text}" size)
    string(REPLACE "\n" "" unbroken "${text}")
    string(LENGTH "${unbroken}" unbroken_size)
    math(EXPR lines "${size} - ${unbroken_size}")
    if(NOT text STREQUAL "" AND NOT text MATCHES "\n$")
        math(EXPR lines "${lines} + 1")
    endif()
    if(lines GREATER MOST_LINES)
        fault("${file}: is ${lines} lines long, more than ${MOST_LINES}")
    endif()

    # Each line on its own. Backslashes, semicolons and square brackets,
    # which CMake's lists treat specially, become other marks of the same
    # length, so that splitting the text at its newlines can't go wrong
    string(REPLACE "\\" "/" flat "${text}")
    string(REPLACE ";" "," flat "${flat}")
    string(REPLACE "[" "(" flat "${flat}")
    string(REPLACE "]" ")" flat "${flat}")
    string(REPLACE "\n" ";" rows "${flat}")
    set(number 0)
    foreach(row IN LISTS rows)
        math(EXPR number "${number} + 1")
        string(LENGTH "${row}" bytes)
        if(NOT bytes GREATER LONGEST)
            continue()
        endif()
        # Characters, rather than bytes: in UTF-8, each byte from 0x80 to
        # 0xBF carries on a character begun before it, so it adds none
        string(HEX "${row}" hex)
        string(REGEX MATCHALL ".." pairs "${hex}")
        list(FILTER pairs INCLUDE REGEX "^[89ab]")
        list(LENGTH pairs carried)
        math(EXPR characters "${bytes} - ${carried}")
        if(characters GREATER LONGEST)
            fault("${file}: line ${number} is ${characters} characters "
                "long, more than ${LONGEST}")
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
        "and no others, in ${count} files")
elseif(faults)
    list(LENGTH faults fault_count)
    list(JOIN faults "\n  " found)
    set(noun "faults")
    if(fault_count EQUAL 1)
        set(noun "fault")
    endif()
    message(FATAL_ERROR "${fault_count} ${noun} in the sizes of lines and "
        "files:\n  ${found}\n"
        "The standing orders in AGENTS.md keep code lines to ${LONGEST} "
        "characters and files to ${MOST_LINES} lines. Break a long line, "
        "and split a long file into files that each do one job.")
else()
    message(STATUS "Every line is within ${LONGEST} characters, and every "
        "file within ${MOST_LINES} lines, in all ${count} files of code")
endif()
