# The views and saves check, from Chapter 22's review. The screens and the
# game see a fight and a run only through their Views, as AGENTS.md and
# docs/ARCHITECTURE.md say, so this fails on any call of state() in
# src/screen or src/game, which reads the whole state behind a View. And
# only the platform reads and writes the saves, so the browser's storage
# changes nothing else, so it fails on any of SDL's file and folder
# functions, or the standard library's file streams, in src/game, in
# src/screen outside the drawing layer, which reads the fonts, and in
# src/sound. From Chapter 24, only the platform reads a picture, through
# platform/Assets.h, as docs/WEB.md says, so the browser's copies change
# nothing else, so it fails on any of SDL's functions that read a picture
# in all of those, the drawing layer among them. From Part 5's review, the
# runner sees a fight and a run only through their Views and events too,
# as the bot does, and with no exception, so it fails on a call of state()
# in src/runner as well. The runner is a console program that reads and
# writes its own files, so its files aren't held to the platform. CTest
# runs it as
#
#     cmake -DROOT=<the project folder> -P tests/CheckViews.cmake
#
# It reads each C++ file with its comments and strings taken out, as the
# drawing check does, so a comment may name what it never calls.
cmake_minimum_required(VERSION 3.25)

if(NOT DEFINED ROOT)
    message(FATAL_ERROR "Say which folder to check: "
        "cmake -DROOT=<the project folder> -P ${CMAKE_SCRIPT_MODE_FILE}")
endif()

# From Chapter 23, the folder made whole, as the contract check makes it, so
# that one given by hand as ".", from the folder the check is run in, finds
# the files a whole path does
get_filename_component(ROOT "${ROOT}" ABSOLUTE)

# The comment stripper, code_only(), and WORDY, a letter, digit or
# underscore, which a word or a number is made of
include("${CMAKE_CURRENT_LIST_DIR}/CodeOnly.cmake")

# A call of state(), on an object or through a pointer
set(STATE_READ "(\\.|->)[ \t]*state[ \t]*\\(")

# SDL's functions that read, write, rename or remove a file or a folder, or
# find the program's folder, and the standard library's file streams and C
# files, each whole, with nothing just before it that could be part of
# another name
set(FILES "SDL_(LoadFile|SaveFile|IOFromFile|GetBasePath|GetPrefPath")
string(APPEND FILES "|RenamePath|RemovePath|CreateDirectory|CopyFile")
string(APPEND FILES "|EnumerateDirectory|GlobDirectory|GetPathInfo)")
string(APPEND FILES "|[io]?fstream|fopen")
set(FILE_USE "(^|[^${WORDY}])((${FILES})[${WORDY}]*)")

# From Chapter 24, SDL's functions that read a picture from a file or a
# stream, and SDL_image's, each whole, as a file function is
set(PICTURES "SDL_Load(PNG|BMP|Surface)|IMG_Load")
set(PICTURE_USE "(^|[^${WORDY}])((${PICTURES})[${WORDY}]*)")

file(GLOB_RECURSE files RELATIVE "${ROOT}" LIST_DIRECTORIES false
    "${ROOT}/src/screen/*" "${ROOT}/src/game/*" "${ROOT}/src/sound/*"
    "${ROOT}/src/runner/*")
list(FILTER files INCLUDE REGEX "\\.(h|hpp|c|cc|cpp|cxx|inl|ipp)$")
list(SORT files)

set(problems "")
set(fileCount 0)
foreach(file IN LISTS files)
    math(EXPR fileCount "${fileCount} + 1")
    file(READ "${ROOT}/${file}" text)
    string(REPLACE "\r\n" "\n" text "${text}")
    code_only("${text}" code)
    set(drawing FALSE)
    if(file MATCHES "^src/screen/draw/")
        set(drawing TRUE)
    endif()
    set(reads FALSE)
    if(file MATCHES "^src/(screen|game|runner)/")
        set(reads TRUE)
    endif()

    # Whether only the platform may read and write its files, as it may for
    # every one but the drawing layer's, which reads the fonts, and the
    # runner's, a console program with its own files
    set(saves TRUE)
    if(drawing OR file MATCHES "^src/runner/")
        set(saves FALSE)
    endif()

    # Its lines, as a list, as the length check makes them
    string(REGEX REPLACE "[];[\\]" " " lines "${code}")
    string(REPLACE "\n" ";" lines "${lines}")
    set(number 0)
    foreach(line IN LISTS lines)
        math(EXPR number "${number} + 1")
        if(reads AND line MATCHES "${STATE_READ}")
            string(CONCAT problem "${file}:${number} calls state(), which "
                "reads past the View")
            list(APPEND problems "${problem}")
        endif()
        if(saves AND line MATCHES "${FILE_USE}")
            string(CONCAT problem "${file}:${number} uses "
                "${CMAKE_MATCH_2}, but only the platform reads and writes "
                "files")
            list(APPEND problems "${problem}")
        endif()
        if(line MATCHES "${PICTURE_USE}")
            string(CONCAT problem "${file}:${number} uses "
                "${CMAKE_MATCH_2}, but only the platform reads a picture, "
                "through platform/Assets.h")
            list(APPEND problems "${problem}")
        endif()
    endforeach()
endforeach()

if(fileCount EQUAL 0)
    list(APPEND problems
        "${ROOT}/src has no screens, game or runner to check")
endif()

if(problems)
    list(LENGTH problems problemCount)
    list(JOIN problems "\n  " report)
    message(FATAL_ERROR "The views and saves check found ${problemCount} "
        "problem(s):\n  ${report}\nA screen, the game and the runner see "
        "a run or a fight through its view(), the screens and the game save "
        "through src/platform/Saves.h, and the drawing layer reads its "
        "pictures through src/platform/Assets.h.")
endif()
message(STATUS "The views and saves check passed: none of the "
    "${fileCount} files in src/screen, src/game, src/sound or src/runner "
    "reads past a View, or reads a picture, but through the platform, and "
    "none but the runner's reads or writes a file")
