# The include check. It reads every #include in src/ and tests/, and fails on
# any that the table in AGENTS.md doesn't allow. CTest runs it as
#
#     cmake -DROOT=<the project folder> -P tests/CheckIncludes.cmake
#
# Every part may include the C++ standard library and its own files. What
# else each one may include is listed below, under "What each part may use",
# with these names:
#
#     rules content bot platform sound screen                  the parts
#     screen/draw screen/art
#     SDL SDL_ttf SDL_mixer json doctest                        the libraries
#
# A part that may use only some of the shared headers in rules names them by
# kind, as in rules:View. The kinds are listed under "The shared headers".
cmake_minimum_required(VERSION 3.25)

if(NOT DEFINED ROOT)
    message(FATAL_ERROR "Say which folder to check: "
        "cmake -DROOT=<the project folder> -P ${CMAKE_SCRIPT_MODE_FILE}")
endif()
# A folder given from where the check is run, such as ".", becomes a full
# path, or the globs below would find nothing and the check would pass
get_filename_component(ROOT "${ROOT}" ABSOLUTE)

# The parts' folders in src/. screen/draw and screen/art are inside screen's.
set(PARTS rules content bot platform sound screen game runner)

# An #include line, with what it includes as written (<map> or "Fight.h"),
# and the name inside the brackets or the quotes
set(INCLUDE_LINE "^[ \t]*#[ \t]*include[ \t]*(<([^>]+)>|\"([^\"]+)\")")

# The shared headers: the headers in src/rules that docs/ARCHITECTURE.md
# lists under "Where the Parts Meet", by kind. When one is added, list it
# here too. Any other header in src/rules is the rules' own, which only the
# rules and the programs may include.
set(SHARED_KINDS vocabulary fronts Choice Event View)
set(SHARED_vocabulary Card.h Catalog.h Effect.h Enemy.h Find.h Map.h Outcome.h
    Part.h Perk.h Status.h Trigger.h Tuning.h)
set(SHARED_fronts Fight.h Run.h)
set(SHARED_Choice Choice.h)
set(SHARED_Event Event.h)
set(SHARED_View View.h)

# What each part may use, besides the standard library and its own files.
# The catalog is in the vocabulary.
set(MAY_USE_rules "")
set(MAY_USE_content rules:vocabulary json)
set(MAY_USE_bot rules:View rules:Choice rules:vocabulary)
set(MAY_USE_platform SDL)
set(MAY_USE_sound platform SDL SDL_mixer)
set(MAY_USE_screen/draw platform SDL SDL_ttf)
set(MAY_USE_screen/art screen/draw)
set(MAY_USE_screen
    rules:fronts rules:Choice rules:Event rules:View rules:vocabulary
    screen/draw screen/art sound platform SDL)
set(MAY_USE_game rules content bot platform sound screen/draw screen/art
    screen SDL)
set(MAY_USE_tests rules content bot sound screen/draw screen/art screen
    doctest)
set(MAY_USE_runner rules content bot)

# Sets the variable named by OUT to the part that the file at PATH, relative
# to ROOT, belongs to, or to "" if it's in no part's folder.
function(part_of path out)
    list(JOIN PARTS "|" parts)
    if(path MATCHES "^src/screen/draw/")
        set(part screen/draw)
    elseif(path MATCHES "^src/screen/art/")
        set(part screen/art)
    elseif(path MATCHES "^src/(${parts})/")
        set(part "${CMAKE_MATCH_1}")
    elseif(path MATCHES "^tests/")
        set(part tests)
    else()
        set(part "")
    endif()
    set(${out} "${part}" PARENT_SCOPE)
endfunction()

# Sets the variable named by OUT to what the include NAME, in the file at
# FROM, is: a part, or rules:<kind> for a shared header; a library; std for
# the standard library; or "" if the check can't tell.
function(what_is name from out)
    # The project's own files are found beside the file, or from src/
    get_filename_component(from_folder "${from}" DIRECTORY)
    set(found "")
    foreach(folder "${from_folder}" src)
        get_filename_component(path "${folder}/${name}" ABSOLUTE
            BASE_DIR "${ROOT}")
        if(EXISTS "${path}" AND NOT IS_DIRECTORY "${path}")
            file(RELATIVE_PATH found "${ROOT}" "${path}")
            break()
        endif()
    endforeach()

    set(what "")
    if(found MATCHES "^src/rules/([^/]+)$")
        set(header "${CMAKE_MATCH_1}")
        set(what rules)
        foreach(kind IN LISTS SHARED_KINDS)
            if(header IN_LIST SHARED_${kind})
                set(what "rules:${kind}")
            endif()
        endforeach()
    elseif(found MATCHES "^(src|tests)/")
        part_of("${found}" what)
    elseif(name MATCHES "^SDL3/")
        set(what SDL)
    elseif(name MATCHES "^SDL3_ttf/")
        set(what SDL_ttf)
    elseif(name MATCHES "^SDL3_mixer/")
        set(what SDL_mixer)
    elseif(name MATCHES "^nlohmann/")
        set(what json)
    elseif(name MATCHES "^doctest/")
        set(what doctest)
    elseif(NOT name MATCHES "[./]")
        set(what std)
    endif()
    set(${out} "${what}" PARENT_SCOPE)
endfunction()

# Sets the variable named by OUT to whether a file in PART may include
# WHAT, which what_is() found.
function(may_use part what out)
    string(REGEX REPLACE ":.*" "" whole "${what}")
    if(what STREQUAL "std" OR whole STREQUAL part OR
       what IN_LIST MAY_USE_${part} OR whole IN_LIST MAY_USE_${part})
        set(${out} TRUE PARENT_SCOPE)
    else()
        set(${out} FALSE PARENT_SCOPE)
    endif()
endfunction()

file(GLOB_RECURSE files RELATIVE "${ROOT}" LIST_DIRECTORIES false
    "${ROOT}/src/*" "${ROOT}/tests/*")
list(SORT files)

set(problems "")
set(fileCount 0)
set(includeCount 0)
foreach(file IN LISTS files)
    if(NOT file MATCHES "\\.(h|hpp|c|cc|cpp|cxx|inl|ipp)$")
        continue()
    endif()
    math(EXPR fileCount "${fileCount} + 1")

    part_of("${file}" part)
    if(part STREQUAL "")
        list(APPEND problems "${file} isn't in any part's folder")
        continue()
    endif()

    # A semicolon splits a line in two here, so a piece that doesn't start
    # with #include is the end of the line before it
    file(STRINGS "${ROOT}/${file}" lines REGEX "^[ \t]*#[ \t]*include")
    foreach(line IN LISTS lines)
        if(NOT line MATCHES "^[ \t]*#[ \t]*include")
            continue()
        endif()
        if(NOT line MATCHES "${INCLUDE_LINE}")
            list(APPEND problems
                "${file} has an #include the check can't read: ${line}")
            continue()
        endif()
        set(written "${CMAKE_MATCH_1}")
        set(name "${CMAKE_MATCH_2}${CMAKE_MATCH_3}")
        math(EXPR includeCount "${includeCount} + 1")

        what_is("${name}" "${file}" what)
        if(what STREQUAL "")
            string(CONCAT problem "${file} includes ${written}, which isn't "
                "in the project, a library the table names, or the standard "
                "library, whose headers have no .h, as in <cstdio>")
            list(APPEND problems "${problem}")
            continue()
        endif()

        may_use("${part}" "${what}" allowed)
        if(NOT allowed)
            if(MAY_USE_${part})
                list(JOIN MAY_USE_${part} ", " others)
                set(others "the standard library, its own files and ${others}")
            else()
                set(others "the standard library and its own files")
            endif()
            string(CONCAT problem "${file} includes ${written} (${what}), "
                "but ${part} may use only ${others}")
            list(APPEND problems "${problem}")
        endif()
    endforeach()
endforeach()

if(problems)
    list(LENGTH problems problemCount)
    list(JOIN problems "\n  " report)
    message(FATAL_ERROR "The include check found ${problemCount} "
        "problem(s):\n  ${report}\nWhat each part may use is in AGENTS.md "
        "and at the top of tests/CheckIncludes.cmake.")
endif()
message(STATUS "The include check passed: ${includeCount} includes in "
    "${fileCount} files, all of them allowed")
