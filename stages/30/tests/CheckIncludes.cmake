# The include check. It reads every #include in src/ and tests/, and fails on
# any that the table in AGENTS.md doesn't allow. CTest runs it as
#
#     cmake -DROOT=<the project folder> -P tests/CheckIncludes.cmake
#
# Every part may include the C++ standard library and its own files. What
# else each one may include is listed below, under "What each part may use",
# with these names:
#
#     rules content bot words platform sound screen/draw screen the parts
#     tests tests/canvas                                        the tests
#     SDL SDL_ttf SDL_mixer json doctest                        the libraries
#     emscripten                                     Emscripten's own headers
#     windows                     from Part 6's review, Windows' own header
#
# A part that may use only some of the shared headers in rules names them by
# kind, as in rules:View. The kinds are listed in tests/SharedHeaders.cmake,
# and so is the drawing layer's shared header, the canvas, which a part
# that may use only it names as screen/draw:Canvas, and so are the sound
# part's, from Chapter 20, which a part that may use only some of them
# names as sound:Sound, sound:Cues, sound:Mood or sound:MixerSound, and so
# is the screen part's, from Chapter 21, the list of pictures, which a part
# that may use only it names as screen:Pictures. From Chapter 15, the
# real canvas's harness, in tests/canvas, is a part of its own, inside the
# tests' folder, as screen/draw is inside the screen part's, since it may
# use what the rest of the tests may not: the real canvas, and SDL.
cmake_minimum_required(VERSION 3.25)

if(NOT DEFINED ROOT)
    message(FATAL_ERROR "Say which folder to check: "
        "cmake -DROOT=<the project folder> -P ${CMAKE_SCRIPT_MODE_FILE}")
endif()

# From Chapter 23, the folder made whole, as the contract check makes it, so
# that one given by hand as ".", from the folder the check is run in, finds
# the files a whole path does
get_filename_component(ROOT "${ROOT}" ABSOLUTE)

# The parts' folders in src/. screen/draw is inside screen's.
set(PARTS rules content bot words platform sound screen game runner)

# An #include line, with what it includes as written (<map> or "Fight.h"),
# and the name inside the brackets or the quotes
set(INCLUDE_LINE "^[ \t]*#[ \t]*include[ \t]*(<([^>]+)>|\"([^\"]+)\")")

# The shared headers in src/rules, by kind: SHARED_KINDS, and a list for
# each kind, as in SHARED_View; and the drawing layer's, in src/screen/draw,
# in SHARED_DRAW; and from Chapter 20 the sound part's, in src/sound, in
# SHARED_SOUND. The contract check reads them too
include("${CMAKE_CURRENT_LIST_DIR}/SharedHeaders.cmake")

# What each part may use, besides the standard library and its own files.
# The catalog is in the vocabulary, and content takes the data's fingerprint
# with the rules' own hash. From Chapter 15, the tests may include the
# drawing layer's canvas, and nothing else of it, since the rest may use SDL,
# and the screens, to draw them on the recording canvas; and the real
# canvas's harness may use the real canvas, SDL, and the tests' own files,
# for the contract's checks of a canvas's text. From Chapter 20, the sound
# part plays through SDL3_mixer, and the tests may include its shared
# headers, which hold nothing from SDL, to hand a screen the recording
# sound, and to play the real sound into memory, with no speakers. From
# Chapter 21, the real canvas's harness may include the list of pictures,
# to read each picture's file with SDL, and check its pixels. From Chapter
# 22's review, the tests may include the platform's saves, Saves.h, which a
# part that may use only it names as platform:Saves, to save and read back
# files in folders of their own, and from Part 4's review its pointer,
# Pointer.h, as platform:Pointer, to see what it makes of SDL's events.
# From Chapter 23, the platform's shared header, Browser.h, is
# platform:Browser, which only the platform and the game may include: a
# part listed under "What each part may not use", below,
# may not include it, even though it may use the rest of the platform. From
# Chapter 24, the platform's browser side may use Emscripten's own headers,
# such as <emscripten.h>, and nothing else may, as docs/WEB.md says. From
# Chapter 28, the words part holds the words the screens and the runner's
# show both say, and the Field Journal: it may use the rules' Views,
# Choice, Event and vocabulary, and no front, and the screens, the game,
# the runner and the tests may use it, as docs/WORDS.md says. From Chapter
# 30, the game's shared header, Version.h, is game:Version, which the
# screens, the runner and the tests may include, and nothing else of the
# game, and the tests may include the platform's crash log, Crash.h, as
# platform:Crash, as docs/SHIP.md says. From Part 6's review, the platform
# may use Windows' own header, <windows.h>, as windows, for a crash log
# written with Windows' own calls alone, as docs/SHIP.md says.
set(MAY_USE_rules "")
set(MAY_USE_content rules:vocabulary rules:Hash json)
set(MAY_USE_bot rules:View rules:Choice rules:vocabulary)
set(MAY_USE_words rules:View rules:Choice rules:Event rules:vocabulary)
set(MAY_USE_platform SDL emscripten windows)
set(MAY_USE_sound platform SDL SDL_mixer)
set(MAY_USE_screen/draw platform SDL SDL_ttf)
set(MAY_USE_screen
    rules:fronts rules:Choice rules:Event rules:View rules:vocabulary words
    screen/draw sound platform SDL game:Version)
set(MAY_USE_game rules content bot words platform sound screen/draw screen
    SDL)
set(MAY_USE_tests rules content bot words screen screen/draw:Canvas
    sound:Cues sound:Mood sound:Sound sound:MixerSound platform:Saves
    platform:Pointer platform:Assets platform:Crash game:Version doctest)
set(MAY_USE_tests/canvas tests screen/draw screen:Pictures SDL
    platform:Assets doctest)
set(MAY_USE_runner rules content bot words game:Version)

# What each part may not use, of what it may use above. From Chapter 23,
# only the platform and the game ask platform::inBrowser(): the screens
# learn what the browser changes from the Device, in src/screen/Device.h,
# which the game hands them, and the drawing layer and the sound from what
# the game tells them, as docs/PLATFORM.md says. From Chapter 24, the
# screens draw and play by name, through the Canvas and the Sound, so they
# never reach the assets, platform:Assets, themselves, as docs/WEB.md says
set(MAY_NOT_USE_screen platform:Browser platform:Assets)
set(MAY_NOT_USE_screen/draw platform:Browser)
set(MAY_NOT_USE_sound platform:Browser)

# Sets the variable named by OUT to the part that the file at PATH, relative
# to ROOT, belongs to, or to "" if it's in no part's folder.
function(part_of path out)
    list(JOIN PARTS "|" parts)
    if(path MATCHES "^src/screen/draw/")
        set(part screen/draw)
    elseif(path MATCHES "^src/(${parts})/")
        set(part "${CMAKE_MATCH_1}")
    elseif(path MATCHES "^tests/canvas/")
        set(part tests/canvas)
    elseif(path MATCHES "^tests/")
        set(part tests)
    else()
        set(part "")
    endif()
    set(${out} "${part}" PARENT_SCOPE)
endfunction()

# Sets the variable named by OUT to what the include NAME, in the file at
# FROM, is: a part, or rules:<kind> for a shared header in rules, or
# screen/draw:Canvas for the drawing layer's, or sound:<kind> for the sound
# part's, or screen:Pictures for the screen part's; a library; std for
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
    elseif(found MATCHES "^src/screen/draw/([^/]+)$")
        set(header "${CMAKE_MATCH_1}")
        set(what screen/draw)
        if(header IN_LIST SHARED_DRAW)
            string(REGEX REPLACE "\\.[^.]*$" "" kind "${header}")
            set(what "screen/draw:${kind}")
        endif()
    elseif(found MATCHES "^src/screen/([^/]+)$")
        set(header "${CMAKE_MATCH_1}")
        set(what screen)
        if(header IN_LIST SHARED_SCREEN)
            string(REGEX REPLACE "\\.[^.]*$" "" kind "${header}")
            set(what "screen:${kind}")
        endif()
    elseif(found MATCHES "^src/platform/([^/]+)$")
        # From Chapter 22's review, the platform's saves, which the tests
        # may include, though nothing else of the platform, and from Chapter
        # 23, its shared header, Browser.h, which only some parts may
        set(header "${CMAKE_MATCH_1}")
        set(what platform)
        if(header STREQUAL "Saves.h")
            set(what platform:Saves)
        elseif(header STREQUAL "Pointer.h")
            # From Part 4's review, the pointer, which the tests may
            # include too, to hand it SDL's events and see what it makes
            set(what platform:Pointer)
        elseif(header IN_LIST SHARED_PLATFORM)
            string(REGEX REPLACE "\\.[^.]*$" "" kind "${header}")
            set(what "platform:${kind}")
        endif()
    elseif(found MATCHES "^src/game/([^/]+)$")
        # From Chapter 30, the game's shared header, Version.h, which some
        # parts may include, though nothing else of the game
        set(header "${CMAKE_MATCH_1}")
        set(what game)
        if(header IN_LIST SHARED_GAME)
            string(REGEX REPLACE "\\.[^.]*$" "" kind "${header}")
            set(what "game:${kind}")
        endif()
    elseif(found MATCHES "^src/sound/([^/]+)$")
        set(header "${CMAKE_MATCH_1}")
        set(what sound)
        if(header IN_LIST SHARED_SOUND)
            string(REGEX REPLACE "\\.[^.]*$" "" kind "${header}")
            set(what "sound:${kind}")
        endif()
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
    elseif(name MATCHES "^emscripten(\\.h$|/)")
        set(what emscripten)
    elseif(name STREQUAL "windows.h")
        set(what windows)
    elseif(NOT name MATCHES "[./]")
        set(what std)
    endif()
    set(${out} "${what}" PARENT_SCOPE)
endfunction()

# Sets the variable named by OUT to whether a file in PART may include
# WHAT, which what_is() found.
function(may_use part what out)
    string(REGEX REPLACE ":.*" "" whole "${what}")
    if(what IN_LIST MAY_NOT_USE_${part})
        set(${out} FALSE PARENT_SCOPE)
    elseif(what STREQUAL "std" OR whole STREQUAL part OR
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
        if(NOT allowed AND what IN_LIST MAY_NOT_USE_${part})
            string(CONCAT problem "${file} includes ${written} (${what}), "
                "which ${part} may not use: only the platform and the game "
                "ask whether the game runs in a browser, as "
                "docs/PLATFORM.md says")
            list(APPEND problems "${problem}")
        elseif(NOT allowed)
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

# From Chapter 23, a check that found no files to check has checked
# nothing, so it fails rather than pass on nothing
if(fileCount EQUAL 0)
    list(APPEND problems "${ROOT} has no C++ files in src/ or tests/ to check")
endif()

if(problems)
    list(LENGTH problems problemCount)
    list(JOIN problems "\n  " report)
    message(FATAL_ERROR "The include check found ${problemCount} "
        "problem(s):\n  ${report}\nWhat each part may use is in AGENTS.md "
        "and at the top of tests/CheckIncludes.cmake.")
endif()
message(STATUS "The include check passed: ${includeCount} includes in "
    "${fileCount} files, all of them allowed")
