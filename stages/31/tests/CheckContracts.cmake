# The contract check. The contract is the owner's, and more than its tests:
# its files are every file in tests/contracts, the shared headers, which
# docs/ARCHITECTURE.md lists and tests/SharedHeaders.cmake names, the
# drawing layer's canvas, the sound part's and the list of pictures among
# them, and docs/DATA.md, and from Chapter 22, docs/DOCS.md and the docs
# check's own tests, DocsCheckTests.cmake and DocsCheckTree.cmake, and from
# Chapter 23, docs/PLATFORM.md, the rules for what the browser changes, and
# the real canvas's harness's test of every picture's pixels,
# tests/canvas/CanvasPictureFileTests.cpp, and from Chapter 24, docs/WEB.md,
# the rules for the browser's build, and the harness's tests of the assets,
# tests/canvas/CanvasAssetTests.cpp, and from Chapter 25, docs/SAME.md, the
# rules for the same game on Windows and in a browser, and from Chapter 26,
# docs/BOT.md, the rules for the bot and the runner's batches, and the bot's
# shared header, src/bot/Bot.h, and from Chapter 27, docs/BALANCE.md, the
# rules for balancing the game by the numbers, and from Chapter 28,
# docs/JOURNAL.md and docs/WORDS.md, the rules for the Field Journal and the
# words a player is told, and the words part's shared headers, and from
# Chapter 29, the real canvas's harness's tests of the canvas's tinted
# pictures, rounded boxes and glows, tests/canvas/CanvasShapeTests.cpp,
# and from Chapter 30, docs/SHIP.md, the rules for shipping the game, the
# game's shared header, src/game/Version.h, and the two headers the run's
# screens share with the game's saves, src/screen/run/Settings.h and
# src/screen/run/Expeditions.h.
# No one edits one to make a test pass, as AGENTS.md says, so this checks
# each of them against tests/contracts.sha256, the list of them with the
# SHA-256 hash of each one's text as the owner last committed it.
# It fails on a contract file whose text has changed, one the list doesn't
# have, one the list has that's gone or is a contract file no longer, and
# a shared header that isn't there. So no change to the contract can pass
# without a change to the list, which stands out in the diff. CTest runs it
# as
#
#     cmake -DROOT=<the project folder> -P tests/CheckContracts.cmake
#
# Each line of the list is a hash, two spaces and a contract file's path
# from the project folder, in the order of the paths, as sha256sum writes
# them. A hash is of the file's text with Unix line endings, which is how
# git keeps it. When a change to the contract has the owner's OK, the list
# is written again, in the project folder, with
#
#     cmake -DROOT=. -DWRITE=ON -P tests/CheckContracts.cmake
cmake_minimum_required(VERSION 3.25)

if(NOT DEFINED ROOT)
    message(FATAL_ERROR "Say which folder to check: "
        "cmake -DROOT=<the project folder> -P ${CMAKE_SCRIPT_MODE_FILE}")
endif()
get_filename_component(ROOT "${ROOT}" ABSOLUTE)

set(LIST_FILE "tests/contracts.sha256")

# The shared headers in src/rules, by kind, from Chapter 15 the drawing
# layer's, in src/screen/draw, and from Chapter 20 the sound part's, in
# src/sound, as the include check has them
include("${CMAKE_CURRENT_LIST_DIR}/SharedHeaders.cmake")

# Sets the variable named by OUT to the SHA-256 hash of the text of the
# file at PATH, from ROOT, with its line endings made Unix ones
function(hash_of path out)
    file(READ "${ROOT}/${path}" text)
    string(REPLACE "\r\n" "\n" text "${text}")
    string(SHA256 hash "${text}")
    set(${out} "${hash}" PARENT_SCOPE)
endfunction()

# The contract files, as paths from ROOT
file(GLOB_RECURSE contracts RELATIVE "${ROOT}" LIST_DIRECTORIES false
    "${ROOT}/tests/contracts/*")
list(LENGTH contracts testCount)
set(headers "")
foreach(kind IN LISTS SHARED_KINDS)
    foreach(header IN LISTS SHARED_${kind})
        list(APPEND headers "src/rules/${header}")
    endforeach()
endforeach()

# and from Chapter 15, the drawing layer's, the canvas, in src/screen/draw
foreach(header IN LISTS SHARED_DRAW)
    list(APPEND headers "src/screen/draw/${header}")
endforeach()

# and from Chapter 20, the sound part's, in src/sound
foreach(header IN LISTS SHARED_SOUND)
    list(APPEND headers "src/sound/${header}")
endforeach()

# and from Chapter 21, the screen part's list of pictures, in src/screen,
# with from Chapter 23 the device
foreach(header IN LISTS SHARED_SCREEN)
    list(APPEND headers "src/screen/${header}")
endforeach()

# and from Chapter 23, the platform's, in src/platform
foreach(header IN LISTS SHARED_PLATFORM)
    list(APPEND headers "src/platform/${header}")
endforeach()

# and from Chapter 26, the bot's, in src/bot
foreach(header IN LISTS SHARED_BOT)
    list(APPEND headers "src/bot/${header}")
endforeach()

# and from Chapter 28, the words part's, in src/words
foreach(header IN LISTS SHARED_WORDS)
    list(APPEND headers "src/words/${header}")
endforeach()

# and from Chapter 30, the game's, in src/game, and the run's screens' two
# headers that the two builders share, the settings and the expedition log
foreach(header IN LISTS SHARED_GAME)
    list(APPEND headers "src/game/${header}")
endforeach()
list(APPEND headers src/screen/run/Settings.h src/screen/run/Expeditions.h)
list(APPEND contracts ${headers} "docs/DATA.md")

# and from Chapter 22, the rules for the documents, and the docs check's own
# tests, with the tree they plant their faults in
set(docsContract docs/DOCS.md tests/DocsCheckTests.cmake
    tests/DocsCheckTree.cmake)
list(APPEND contracts ${docsContract})

# and from Chapter 23, the rules for what the browser changes, and the real
# canvas's harness's test of every picture's pixels, which the contract's
# own tests can't read, having no SDL
set(platformContract docs/PLATFORM.md
    tests/canvas/CanvasPictureFileTests.cpp)
list(APPEND contracts ${platformContract})

# and from Chapter 24, the rules for the browser's build, and the real
# canvas's harness's tests of the assets, which need SDL, as the pixel test
# of the pictures does
list(APPEND contracts docs/WEB.md tests/canvas/CanvasAssetTests.cpp)

# and from Chapter 25, the rules for the same game on Windows and in a
# browser
list(APPEND contracts docs/SAME.md)

# and from Chapter 26, the rules for the bot and the runner's batches
list(APPEND contracts docs/BOT.md)

# and from Chapter 27, the rules for balancing the game by the numbers
list(APPEND contracts docs/BALANCE.md)

# and from Chapter 28, the rules for the Field Journal, and for the words a
# player is told
list(APPEND contracts docs/JOURNAL.md docs/WORDS.md)

# and from Chapter 29, the real canvas's harness's tests of the canvas's
# tinted pictures, rounded boxes and glows, which need SDL, as the pixel
# test of the pictures does
list(APPEND contracts tests/canvas/CanvasShapeTests.cpp)

# and from Chapter 30, the rules for shipping the game
list(APPEND contracts docs/SHIP.md)
list(REMOVE_DUPLICATES contracts)
list(SORT contracts)

# A contract file that should be there and isn't
set(problems "")
foreach(contract IN LISTS contracts)
    if(NOT EXISTS "${ROOT}/${contract}")
        if(contract IN_LIST headers)
            string(CONCAT problem "${contract} is a shared header, as "
                "tests/SharedHeaders.cmake says, but it isn't there")
        else()
            set(problem "${contract} isn't there")
        endif()
        list(APPEND problems "${problem}")
    endif()
endforeach()

if(WRITE)
    if(problems)
        list(JOIN problems "\n  " report)
        message(FATAL_ERROR "The contract check can't write the list, as "
            "contract files are missing:\n  ${report}")
    endif()
    set(listed "")
    foreach(contract IN LISTS contracts)
        hash_of("${contract}" hash)
        string(APPEND listed "${hash}  ${contract}\n")
    endforeach()

    # file(WRITE) would end the lines with "\r\n" on Windows
    file(CONFIGURE OUTPUT "${ROOT}/${LIST_FILE}" CONTENT "${listed}" @ONLY
        NEWLINE_STYLE UNIX)
    list(LENGTH contracts contractCount)
    message(STATUS "Wrote ${LIST_FILE}, with the hashes of the "
        "${contractCount} contract files")
    return()
endif()

if(NOT EXISTS "${ROOT}/${LIST_FILE}")
    message(FATAL_ERROR "There's no ${LIST_FILE}, the list of the "
        "contract files' hashes that the contract check checks them against")
endif()

# The list, line by line
file(STRINGS "${ROOT}/${LIST_FILE}" lines)
set(listed "")
set(number 0)
foreach(line IN LISTS lines)
    math(EXPR number "${number} + 1")
    if(NOT line MATCHES "^([0-9a-f]+)  (.+)$")
        string(CONCAT problem "line ${number} of ${LIST_FILE} isn't a "
            "SHA-256 hash, two spaces and a contract file's path: ${line}")
        list(APPEND problems "${problem}")
        continue()
    endif()
    set(contract "${CMAKE_MATCH_2}")
    set(saved "${CMAKE_MATCH_1}")
    list(APPEND listed "${contract}")
    if(NOT contract IN_LIST contracts)
        if(EXISTS "${ROOT}/${contract}")
            string(CONCAT problem "${contract} is in ${LIST_FILE}, but it's "
                "no contract file: not in tests/contracts, a shared header, "
                "docs/DATA.md, the docs check's contract, docs/PLATFORM.md, "
                "docs/WEB.md, docs/SAME.md, docs/BOT.md, docs/BALANCE.md, "
                "docs/JOURNAL.md, docs/WORDS.md, docs/SHIP.md or the "
                "harness's pixel and asset tests")
        else()
            string(CONCAT problem "${contract} is in ${LIST_FILE}, but "
                "it's gone")
        endif()
        list(APPEND problems "${problem}")
        continue()
    endif()
    if(NOT EXISTS "${ROOT}/${contract}")
        continue()
    endif()
    hash_of("${contract}" hash)
    if(NOT hash STREQUAL saved)
        string(CONCAT problem "${contract} isn't as the owner last "
            "committed it: its text has changed since ${LIST_FILE} was "
            "written")
        list(APPEND problems "${problem}")
    endif()
endforeach()

foreach(contract IN LISTS contracts)
    if(EXISTS "${ROOT}/${contract}" AND NOT contract IN_LIST listed)
        string(CONCAT problem "${contract} is a contract file, but it isn't "
            "in ${LIST_FILE}")
        list(APPEND problems "${problem}")
    endif()
endforeach()

if(problems)
    list(LENGTH problems problemCount)
    list(JOIN problems "\n  " report)
    message(FATAL_ERROR "The contract check found ${problemCount} "
        "problem(s):\n  ${report}\nThe contract is the owner's, and no one "
        "edits it to make a test pass. If it looks wrong, stop and tell the "
        "owner, and change it, and the list, only with the owner's OK.")
endif()
list(LENGTH contracts contractCount)
list(LENGTH headers headerCount)
message(STATUS "The contract check passed: all ${contractCount} contract "
    "files, the ${testCount} in tests/contracts, the ${headerCount} shared "
    "headers, docs/DATA.md, the docs check's contract, docs/PLATFORM.md, "
    "docs/WEB.md, docs/SAME.md, docs/BOT.md, docs/BALANCE.md, "
    "docs/JOURNAL.md, docs/WORDS.md, docs/SHIP.md and the harness's pixel "
    "and asset tests, are as the owner last committed them")
