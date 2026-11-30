# The whole numbers check. The rules use whole numbers only, as AGENTS.md
# says, so that a fight plays the same on every computer, and this fails on
# any float or double in them. CTest runs it as
#
#     cmake -DROOT=<the project folder> -P tests/CheckWholeNumbers.cmake
#
# It reads every C++ file in src/rules, with its comments, its strings and
# its characters taken out, so "double quotes" in a comment is no problem.
# It looks for the words float and double, which long double has too, and
# the standard library's names for them, such as std::float32_t. It looks
# for numbers written with a point or an exponent too, such as 0.5, 2. or
# 1e3, which are doubles without the word, or with an f after them, floats.
cmake_minimum_required(VERSION 3.25)

if(NOT DEFINED ROOT)
    message(FATAL_ERROR "Say which folder to check: "
        "cmake -DROOT=<the project folder> -P ${CMAKE_SCRIPT_MODE_FILE}")
endif()

# A letter, digit or underscore, which a word or a number is made of
set(WORDY "A-Za-z0-9_")

# The words for a type that isn't whole, as in float, double_t and
# std::bfloat16_t
set(NOT_WHOLE_WORD
    "(^|[^${WORDY}])(b?float|double)([0-9]*_t)?([^${WORDY}]|$)")

# A number with a point or an exponent, with nothing just before it that
# could be part of a word or another number, since the 1e3 in 0x1e3 is part
# of a whole one
set(POINT_NUMBER "[0-9]+\\.[0-9]*|\\.[0-9]+")
set(EXPONENT "[eE][-+]?[0-9]+")
set(NOT_WHOLE_NUMBER
    "(^|[^${WORDY}.])(${POINT_NUMBER}|[0-9]+${EXPONENT})")

# Where a ' separates the digits of a number, as in 1'000 or 0xFF'FF: just
# after the start of a number, which is a digit after anything that's no
# part of a word
set(IN_NUMBER "(^|[^${WORDY}.])[0-9][${WORDY}.]*$")

# Sets the variable named by OUT to TEXT, C++ code, with its comments,
# strings and characters taken out, each one left as a space, but with its
# line breaks kept, so everything else stays on its own line. A ' that
# separates a number's digits goes too
function(code_only text out)
    set(code "")
    while(NOT text STREQUAL "")
        # Everything up to the next thing that might start a comment, a
        # string or a character
        if(text MATCHES "^[^/\"']+")
            set(taken "${CMAKE_MATCH_0}")
            string(APPEND code "${taken}")
        elseif(text MATCHES "^//[^\n]*")
            set(taken "${CMAKE_MATCH_0}")
            string(APPEND code " ")
        elseif(text MATCHES "^/\\*")
            string(SUBSTRING "${text}" 2 -1 inside)
            string(FIND "${inside}" "*/" end)
            if(end EQUAL -1)
                set(taken "${text}")
            else()
                math(EXPR end "${end} + 4")
                string(SUBSTRING "${text}" 0 ${end} taken)
            endif()
            string(REGEX REPLACE "[^\n]" "" breaks "${taken}")
            string(APPEND code " ${breaks}")
        elseif(text MATCHES "^\"" AND
               code MATCHES "(^|[^${WORDY}])(u8|u|U|L)?R$")
            # A raw string, R"name(...)name", which ends at its name
            if(text MATCHES "^\"([^(]*)\\(")
                set(close ")${CMAKE_MATCH_1}\"")
                string(FIND "${text}" "${close}" end)
            else()
                set(end -1)
            endif()
            if(end EQUAL -1)
                set(taken "${text}")
            else()
                string(LENGTH "${close}" closeLength)
                math(EXPR end "${end} + ${closeLength}")
                string(SUBSTRING "${text}" 0 ${end} taken)
            endif()
            string(REGEX REPLACE "[^\n]" "" breaks "${taken}")
            string(APPEND code " ${breaks}")
        elseif(text MATCHES "^\"([^\"\\\n]|\\\\.)*\"")
            set(taken "${CMAKE_MATCH_0}")
            string(APPEND code " ")
        elseif(text MATCHES "^'" AND code MATCHES "${IN_NUMBER}")
            set(taken "'")
        elseif(text MATCHES "^'([^'\\\n]|\\\\.)*'")
            set(taken "${CMAKE_MATCH_0}")
            string(APPEND code " ")
        else()
            # A / that starts no comment, or a quote that's never closed
            string(SUBSTRING "${text}" 0 1 taken)
            string(APPEND code "${taken}")
        endif()
        string(LENGTH "${taken}" length)
        string(SUBSTRING "${text}" ${length} -1 text)
    endwhile()
    set(${out} "${code}" PARENT_SCOPE)
endfunction()

file(GLOB_RECURSE files RELATIVE "${ROOT}" LIST_DIRECTORIES false
    "${ROOT}/src/rules/*")
list(FILTER files INCLUDE REGEX "\\.(h|hpp|c|cc|cpp|cxx|inl|ipp)$")
list(SORT files)

set(problems "")
set(fileCount 0)
foreach(file IN LISTS files)
    math(EXPR fileCount "${fileCount} + 1")
    file(READ "${ROOT}/${file}" text)
    string(REPLACE "\r\n" "\n" text "${text}")
    code_only("${text}" code)

    # Its lines, as a list, as the length check makes them
    string(REGEX REPLACE "[];[\\]" " " lines "${code}")
    string(REPLACE "\n" ";" lines "${lines}")
    set(number 0)
    foreach(line IN LISTS lines)
        math(EXPR number "${number} + 1")
        if(line MATCHES "${NOT_WHOLE_WORD}")
            string(CONCAT problem "${file}:${number} has the type "
                "${CMAKE_MATCH_2}${CMAKE_MATCH_3}")
            list(APPEND problems "${problem}")
        elseif(line MATCHES "${NOT_WHOLE_NUMBER}")
            string(CONCAT problem "${file}:${number} has the number "
                "${CMAKE_MATCH_2}, which isn't whole")
            list(APPEND problems "${problem}")
        endif()
    endforeach()
endforeach()

if(fileCount EQUAL 0)
    list(APPEND problems "${ROOT}/src/rules has no C++ files")
endif()

if(problems)
    list(LENGTH problems problemCount)
    list(JOIN problems "\n  " report)
    message(FATAL_ERROR "The whole numbers check found ${problemCount} "
        "problem(s):\n  ${report}\nThe rules use whole numbers only, as "
        "AGENTS.md says.")
endif()
message(STATUS "The whole numbers check passed: no float or double in the "
    "${fileCount} files in src/rules")
