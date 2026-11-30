# The length check. It fails on any line of code over 80 characters, and on
# any file of code over 500 lines, as the code style in AGENTS.md asks.
# CTest runs it as
#
#     cmake -DROOT=<the project folder> -P tests/CheckLengths.cmake
#
# The code is every C++ file, CMake file and PowerShell script in src/, in
# tests/ and in the project folder itself, and from Chapter 30's seams every
# script the project writes, wherever it is but third_party/, out/ and the
# folders whose names start with a dot: its PowerShell scripts, its
# JavaScript, .js and .mjs, and its CMake files, CMakeLists.txt among them,
# as tools/ holds the release's and the long job's. The data files, the
# docs and the records aren't code, and nor is anything in third_party/ or
# out/. A character is one letter of UTF-8, however many bytes it takes,
# and a tab is one character. The line break at the end of a line isn't
# counted, "\r" included, and a file's last line needn't have one.
cmake_minimum_required(VERSION 3.25)

if(NOT DEFINED ROOT)
    message(FATAL_ERROR "Say which folder to check: "
        "cmake -DROOT=<the project folder> -P ${CMAKE_SCRIPT_MODE_FILE}")
endif()

# From Chapter 23, the folder made whole, as the contract check makes it, so
# that one given by hand as ".", from the folder the check is run in, finds
# the files a whole path does
get_filename_component(ROOT "${ROOT}" ABSOLUTE)

# The most a line of code may have, in characters, and a file, in lines
set(MOST_CHARACTERS 80)
set(MOST_LINES 500)

# The names of the files that are code: these two, and any file with one of
# these endings
set(CODE_NAMES "CMakeLists\\.txt|CMakePresets\\.json")
set(CODE_ENDINGS "h|hpp|c|cc|cpp|cxx|inl|ipp|cmake|ps1|js|mjs")
set(CODE_FILE "(^|/)(${CODE_NAMES}|[^/]+\\.(${CODE_ENDINGS}))$")

# Sets the variable named by OUT to how many characters LINE has: its
# bytes, less those that carry on a letter of UTF-8, 0x80 to 0xBF, which
# never start one
function(characters_in line out)
    string(LENGTH "${line}" count)
    string(HEX "${line}" hex)
    string(REGEX MATCHALL "[0-9a-f][0-9a-f]" bytes "${hex}")
    list(FILTER bytes INCLUDE REGEX "^[89ab]")
    list(LENGTH bytes carried)
    math(EXPR count "${count} - ${carried}")
    set(${out} ${count} PARENT_SCOPE)
endfunction()

# The files in the project folder itself, and from Chapter 30's seams in
# every folder in it but third_party/, out/ and those starting with a dot,
# such as .git/, which hold none of the project's own code
file(GLOB top RELATIVE "${ROOT}" LIST_DIRECTORIES false "${ROOT}/*")
file(GLOB folders RELATIVE "${ROOT}" LIST_DIRECTORIES true "${ROOT}/*")
set(below "")
foreach(folder IN LISTS folders)
    if(IS_DIRECTORY "${ROOT}/${folder}" AND
       NOT folder MATCHES "^(third_party|out|\\..*)$")
        file(GLOB_RECURSE inside RELATIVE "${ROOT}" LIST_DIRECTORIES false
            "${ROOT}/${folder}/*")
        list(APPEND below ${inside})
    endif()
endforeach()
set(files ${top} ${below})
list(FILTER files INCLUDE REGEX "${CODE_FILE}")
list(SORT files)

set(problems "")
set(fileCount 0)
set(lineCount 0)
foreach(file IN LISTS files)
    math(EXPR fileCount "${fileCount} + 1")
    file(READ "${ROOT}/${file}" text)
    string(REPLACE "\r\n" "\n" text "${text}")

    # Its lines, as a list. A list splits at semicolons, but not between
    # square brackets or after a backslash, so each of those becomes a byte
    # that does neither, and every line keeps its length
    string(REGEX REPLACE "[];[\\]" "_" lines "${text}")
    string(REPLACE "\n" ";" lines "${lines}")

    # The list has one more than the line breaks, and that last one is
    # empty when the file ends with a line break
    list(LENGTH lines count)
    if(text MATCHES "\n$")
        math(EXPR count "${count} - 1")
    endif()
    math(EXPR lineCount "${lineCount} + ${count}")
    if(count GREATER MOST_LINES)
        string(CONCAT problem "${file} has ${count} lines, more than "
            "${MOST_LINES}, so it wants splitting")
        list(APPEND problems "${problem}")
    endif()

    set(number 0)
    foreach(line IN LISTS lines)
        math(EXPR number "${number} + 1")
        string(LENGTH "${line}" bytes)
        if(bytes GREATER MOST_CHARACTERS)
            characters_in("${line}" characters)
            if(characters GREATER MOST_CHARACTERS)
                string(CONCAT problem "${file}:${number} is ${characters} "
                    "characters long, more than ${MOST_CHARACTERS}")
                list(APPEND problems "${problem}")
            endif()
        endif()
    endforeach()
endforeach()

if(fileCount EQUAL 0)
    list(APPEND problems "${ROOT} has no code in it")
endif()

if(problems)
    list(LENGTH problems problemCount)
    list(JOIN problems "\n  " report)
    message(FATAL_ERROR "The length check found ${problemCount} "
        "problem(s):\n  ${report}")
endif()
message(STATUS "The length check passed: ${lineCount} lines in ${fileCount} "
    "files of code, none over ${MOST_CHARACTERS} characters, and no file "
    "over ${MOST_LINES} lines")
