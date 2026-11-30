# The same-order check, from Chapter 25. Nothing that decides a game may use
# what two standard libraries may order differently, or std::shuffle, as
# "The Traps" in docs/SAME.md says, so a run plays the same on Windows and in
# a browser. CTest runs it in every preset, as same_order:
#
#     cmake -DROOT=<the project folder> -P tests/CheckSameOrder.cmake
#
# It reads every C++ file in src/rules, src/content, src/runner and src/bot,
# at any depth, with its comments, strings and characters taken out, as the
# whole numbers check reads them, so a comment may name what it never uses.
# It fails on each of the names below, written with its std::, or in
# std::ranges, saying "<file>:<line> has <name>" on a line of its own for
# each: the unordered containers and their headers; the library's shuffles,
# picks and number distributions; std::rand, std::srand and
# std::random_device; the sorts that aren't stable, and std::partition; a
# heap; std::hash; a std::map, std::set, std::multimap or std::multiset
# keyed by a pointer; and using namespace std, or a using-declaration of any
# of these, so that none is written without its std::. It lets be the
# ordered containers keyed by a value, std::stable_sort and the other
# algorithms whose order the standard fixes, and <random>'s generators, such
# as std::mt19937, which rules::Rng uses. Its own cases are in
# tests/contracts/Chapter25OrderTests.cpp.
#
# From Part 4's review, it reads a name across the line breaks code may put
# in it, as in a std:: at the end of one line and sort on the next, or a
# container's < on the line after its name, and says each is on the line
# its std starts on; and a key that's an alias of a pointer, a using or a
# typedef in any file it reads, or an alias of one, is a pointer too. Our
# own cases of these are in tests/engine/SameOrderCheckTests.cpp.
cmake_minimum_required(VERSION 3.25)

if(NOT DEFINED ROOT)
    message(FATAL_ERROR "Say which folder to check: "
        "cmake -DROOT=<the project folder> -P ${CMAKE_SCRIPT_MODE_FILE}")
endif()

# The folder made whole, as the other checks make it, so that one given by
# hand as "." finds the files a whole path does
get_filename_component(ROOT "${ROOT}" ABSOLUTE)

# The comment stripper, code_only(), and WORDY, a letter, digit or
# underscore, which a word or a number is made of
include("${CMAKE_CURRENT_LIST_DIR}/CodeOnly.cmake")

# The names it fails on, after std:: or std::ranges::, each whole, but the
# number distributions, every name ending in _distribution, which are found
# by their ending: the unordered containers; the shuffles and picks; the
# random numbers that differ from computer to computer; the sorts that
# aren't stable, and std::partition; a heap; and std::hash
set(ORDERED_BY_LIBRARY
    unordered_map unordered_set unordered_multimap unordered_multiset
    shuffle random_shuffle sample generate_canonical
    rand srand random_device
    sort partial_sort partial_sort_copy nth_element partition
    priority_queue make_heap push_heap pop_heap sort_heap
    hash)

# The ordered containers, which visit their entries in their keys' order,
# so only one keyed by a pointer, whose order is where things are in
# memory, is a problem
set(ORDERED_CONTAINERS map set multimap multiset)

# Spaces, tabs and line breaks, which may stand between the pieces of a
# name, since code may break one across lines; and at least one of them, as
# between two words
set(SPACE "[ \t\n]*")
set(SPACES "[ \t\n]+")

# A name from the standard library, as the code writes it, from the std at
# its start: std, then each namespace and the name, each after a ::, perhaps
# with spaces or line breaks about it
set(STD_NAME "^std(${SPACE}::${SPACE}[A-Za-z_][${WORDY}]*)+")

# The headers of the unordered containers, as they're included, on a line
set(UNORDERED_HEADER
    "#[ \t]*include[ \t]*<[ \t]*(unordered_map|unordered_set)[ \t]*>")

# using namespace std, and its std::ranges, through which any of the names
# could be written without std::, from the using it starts with
set(USING_STD "^using${SPACES}namespace${SPACES}(std(${SPACE}::${SPACE}")
string(APPEND USING_STD "ranges)?)(${SPACE}[^${WORDY}: \t\n]|${SPACE}$)")

# An alias of a type, a using or a typedef, up to its ;, after anything that
# could be part of another name; and how each names its alias and its type
set(ALIAS "(^|[^${WORDY}])(using${SPACES}[A-Za-z_][${WORDY}]*${SPACE}=")
string(APPEND ALIAS "[^;{}]*|typedef${SPACES}[^;{}]*)")
set(USING_ALIAS "using${SPACES}([A-Za-z_][${WORDY}]*)${SPACE}=(.*)$")
set(TYPEDEF_ALIAS "typedef${SPACES}(.*[^${WORDY}])")
string(APPEND TYPEDEF_ALIAS "([A-Za-z_][${WORDY}]*)${SPACE}$")

# How much of the code from a name on is read for what follows it, such as
# a container's key, and how much before it, for a using
set(WINDOW 4000)
set(LOOK_BACK 64)

# Sets the variable named by OUT to the first thing TEXT holds before its
# first comma or closing > that isn't inside brackets of its own, which is
# a template's first argument when TEXT is what follows its <, or to "" if
# TEXT ends first
function(first_argument text out)
    set(depth 0)
    set(argument "")
    while(NOT text STREQUAL "")
        if(text MATCHES "^[^<>(){},]+")
            set(taken "${CMAKE_MATCH_0}")
        else()
            string(SUBSTRING "${text}" 0 1 taken)
            if(taken MATCHES "[<({]")
                math(EXPR depth "${depth} + 1")
            elseif(taken MATCHES "[>)}]")
                if(depth EQUAL 0)
                    set(${out} "${argument}" PARENT_SCOPE)
                    return()
                endif()
                math(EXPR depth "${depth} - 1")
            elseif(depth EQUAL 0)
                set(${out} "${argument}" PARENT_SCOPE)
                return()
            endif()
        endif()
        string(APPEND argument "${taken}")
        string(LENGTH "${taken}" length)
        string(SUBSTRING "${text}" ${length} -1 text)
    endwhile()
    set(${out} "" PARENT_SCOPE)
endfunction()

# Whether TYPE, a template's argument, is a pointer: one that ends with a *,
# perhaps const after it, or one of the standard library's smart pointers,
# which compare by where they point too; or from Part 4's review, a name
# that POINTER_ALIASES holds, an alias of one of those, perhaps const, and
# perhaps in a namespace
function(is_pointer type out)
    set(pointer OFF)
    set(smart "^${SPACE}(const${SPACE})?std${SPACE}::${SPACE}")
    string(APPEND smart "(shared_ptr|unique_ptr|weak_ptr)${SPACE}<")
    set(named "^${SPACE}((const|volatile|typename)${SPACES})*")
    string(APPEND named "([A-Za-z_][${WORDY}]*${SPACE}::${SPACE})*")
    string(APPEND named "([A-Za-z_][${WORDY}]*)")
    string(APPEND named "(${SPACES}(const|volatile))*${SPACE}$")
    if(type MATCHES "\\*(${SPACE}(const|volatile))*${SPACE}$" OR
       type MATCHES "${smart}")
        set(pointer ON)
    elseif(type MATCHES "${named}")
        if(CMAKE_MATCH_4 IN_LIST POINTER_ALIASES)
            set(pointer ON)
        endif()
    endif()
    set(${out} ${pointer} PARENT_SCOPE)
endfunction()

# Sets the variable named by OUT to how many line breaks TEXT holds
function(count_breaks text out)
    string(REGEX REPLACE "[^\n]" "" breaks "${text}")
    string(LENGTH "${breaks}" count)
    set(${out} ${count} PARENT_SCOPE)
endfunction()

# Sets the variables named by AT, to where the next whole WORD starts in
# TEXT, from FROM on, or to -1 if there's none, and by BREAKS, to the line
# breaks between FROM and there. A word is whole with nothing just before
# it that could be part of another name
function(next_word text word from at breaks)
    string(LENGTH "${word}" wordLength)
    set(place ${from})
    set(counted 0)
    while(TRUE)
        string(SUBSTRING "${text}" ${place} -1 rest)
        string(FIND "${rest}" "${word}" found)
        if(found EQUAL -1)
            set(${at} -1 PARENT_SCOPE)
            set(${breaks} 0 PARENT_SCOPE)
            return()
        endif()
        string(SUBSTRING "${rest}" 0 ${found} skipped)
        count_breaks("${skipped}" more)
        math(EXPR counted "${counted} + ${more}")
        math(EXPR start "${place} + ${found}")
        set(whole ON)
        if(start GREATER 0)
            math(EXPR previous "${start} - 1")
            string(SUBSTRING "${text}" ${previous} 1 before)
            if(before MATCHES "[${WORDY}]")
                set(whole OFF)
            endif()
        endif()
        if(whole)
            set(${at} ${start} PARENT_SCOPE)
            set(${breaks} ${counted} PARENT_SCOPE)
            return()
        endif()
        math(EXPR place "${start} + ${wordLength}")
    endwhile()
endfunction()

# Sets the variable named by OUT to NUMBER with zeros before it, six digits
# long, so findings sort by their lines
function(padded number out)
    string(LENGTH "${number}" digits)
    string(SUBSTRING "000000${number}" ${digits} 6 six)
    set(${out} "${six}" PARENT_SCOPE)
endfunction()

file(GLOB_RECURSE files RELATIVE "${ROOT}" LIST_DIRECTORIES false
    "${ROOT}/src/rules/*" "${ROOT}/src/content/*" "${ROOT}/src/runner/*"
    "${ROOT}/src/bot/*")
list(FILTER files INCLUDE REGEX "\\.(h|hpp|c|cc|cpp|cxx|inl|ipp)$")
list(SORT files)

# Each file's code, kept by its place among the files, with no brackets or
# backslashes, which say nothing here and which CMake's lists would read;
# and from Part 4's review, its aliases of types, each as its name and what
# it names
set(ALIAS_NAMES "")
set(ALIAS_TYPES "")
set(place 0)
foreach(file IN LISTS files)
    file(READ "${ROOT}/${file}" text)
    string(REPLACE "\r\n" "\n" text "${text}")
    code_only("${text}" code)
    string(REGEX REPLACE "[][\\]" " " code_${place} "${code}")
    string(REGEX MATCHALL "${ALIAS}" aliases "${code_${place}}")
    foreach(alias IN LISTS aliases)
        if(alias MATCHES "${USING_ALIAS}")
            list(APPEND ALIAS_NAMES "${CMAKE_MATCH_1}")
            list(APPEND ALIAS_TYPES "${CMAKE_MATCH_2}")
        elseif(alias MATCHES "${TYPEDEF_ALIAS}")
            list(APPEND ALIAS_NAMES "${CMAKE_MATCH_2}")
            list(APPEND ALIAS_TYPES "${CMAKE_MATCH_1}")
        endif()
    endforeach()
    math(EXPR place "${place} + 1")
endforeach()

# The aliases that name a pointer, or an alias of one, looked for again
# until no more are found, in whichever files they are
set(POINTER_ALIASES "")
set(more ON)
while(more)
    set(more OFF)
    set(at 0)
    foreach(name IN LISTS ALIAS_NAMES)
        list(GET ALIAS_TYPES ${at} type)
        math(EXPR at "${at} + 1")
        if(NOT name IN_LIST POINTER_ALIASES)
            is_pointer("${type}" pointer)
            if(pointer)
                list(APPEND POINTER_ALIASES "${name}")
                set(more ON)
            endif()
        endif()
    endforeach()
endwhile()

set(problems "")
set(fileCount 0)
set(rulesCount 0)
set(place 0)
foreach(file IN LISTS files)
    math(EXPR fileCount "${fileCount} + 1")
    if(file MATCHES "^src/rules/")
        math(EXPR rulesCount "${rulesCount} + 1")
    endif()
    set(code "${code_${place}}")
    math(EXPR place "${place} + 1")

    # What it finds, each as its line, padded, a |, and the name as it
    # says it. Two names on one line are two findings
    set(found "")

    # The headers, each on a line of its own, as the preprocessor has them,
    # read as a list of lines, so with no ; of their own
    string(REPLACE ";" " " lines "${code}")
    string(REPLACE "\n" ";" lines "${lines}")
    set(number 0)
    foreach(line IN LISTS lines)
        math(EXPR number "${number} + 1")
        if(line MATCHES "${UNORDERED_HEADER}")
            padded(${number} six)
            list(APPEND found "${six}|<${CMAKE_MATCH_1}>")
        endif()
    endforeach()

    # using namespace std, and each name from the standard library, read
    # from where each starts, across any line breaks in it
    foreach(word using std)
        set(from 0)
        set(line 1)
        while(TRUE)
            next_word("${code}" ${word} ${from} start breaks)
            if(start EQUAL -1)
                break()
            endif()
            math(EXPR line "${line} + ${breaks}")
            string(SUBSTRING "${code}" ${start} ${WINDOW} window)
            set(taken 1)
            set(name "")
            if(word STREQUAL "using")
                if(window MATCHES "${USING_STD}")
                    string(REGEX REPLACE "[ \t\n]" "" written
                        "${CMAKE_MATCH_1}")
                    set(name "using namespace ${written}")
                endif()
            elseif(window MATCHES "${STD_NAME}")
                set(match "${CMAKE_MATCH_0}")
                string(LENGTH "${match}" taken)
                string(REGEX REPLACE "[ \t\n]" "" written "${match}")
                string(REGEX REPLACE "^.*::" "" last "${written}")
                string(SUBSTRING "${window}" ${taken} -1 after)
                if(last IN_LIST ORDERED_BY_LIBRARY OR
                   last MATCHES "^[${WORDY}]+_distribution$")
                    set(name "${written}")
                elseif(last IN_LIST ORDERED_CONTAINERS AND
                       after MATCHES "^${SPACE}<")
                    # Its key is its first argument, which may go on to
                    # the lines after this one
                    string(FIND "${after}" "<" open)
                    math(EXPR open "${open} + 1")
                    string(SUBSTRING "${after}" ${open} -1 following)
                    first_argument("${following}" key)
                    is_pointer("${key}" pointer)
                    if(pointer)
                        set(name "${written} keyed by a pointer")
                    endif()
                endif()

                # A using-declaration of it, with only spaces and line
                # breaks between the using and its std
                if(NOT name STREQUAL "")
                    set(back 0)
                    if(start GREATER LOOK_BACK)
                        math(EXPR back "${start} - ${LOOK_BACK}")
                    endif()
                    math(EXPR length "${start} - ${back}")
                    string(SUBSTRING "${code}" ${back} ${length} before)
                    if(before MATCHES "(^|[^${WORDY}])using${SPACES}$")
                        set(name "using ${name}")
                    endif()
                endif()
            endif()
            if(NOT name STREQUAL "")
                padded(${line} six)
                list(APPEND found "${six}|${name}")
            endif()

            # On from just after what it read, counting its line breaks
            string(SUBSTRING "${code}" ${start} ${taken} read)
            count_breaks("${read}" inside)
            math(EXPR line "${line} + ${inside}")
            math(EXPR from "${start} + ${taken}")
        endwhile()
    endforeach()

    list(REMOVE_DUPLICATES found)
    list(SORT found)
    foreach(finding IN LISTS found)
        string(REGEX MATCH "^0*([0-9]+)[|](.*)$" parts "${finding}")
        list(APPEND problems
            "${file}:${CMAKE_MATCH_1} has ${CMAKE_MATCH_2}")
    endforeach()
endforeach()

if(rulesCount EQUAL 0)
    string(CONCAT problem "${ROOT}/src/rules has no C++ files, so there's "
        "nothing that decides a game to check")
    list(APPEND problems "${problem}")
endif()

if(problems)
    list(LENGTH problems problemCount)
    list(JOIN problems "\n  " report)
    message(FATAL_ERROR "The same-order check found ${problemCount} "
        "problem(s):\n  ${report}\nWhat decides a game uses nothing two "
        "standard libraries may order differently, as \"The Traps\" in "
        "docs/SAME.md says: std::stable_sort, an ordered container keyed by "
        "a value, or rules::Rng's own shuffle and picks, instead.")
endif()
message(STATUS "The same-order check passed: nothing two standard "
    "libraries may order differently in the ${fileCount} files that decide "
    "a game")
