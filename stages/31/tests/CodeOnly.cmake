# C++ code without its comments, strings and characters, for the checks
# that look for words in the code itself, the whole numbers check and the
# drawing check, so that "double quotes" or SDL_RenderClear in a comment is
# no problem. A check includes it, and calls code_only().

# A letter, digit or underscore, which a word or a number is made of
set(WORDY "A-Za-z0-9_")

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
