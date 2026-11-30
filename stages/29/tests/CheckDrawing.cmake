# The drawing check, from Chapter 15. Every screen draws through the canvas
# in src/screen/draw/Canvas.h, never with SDL itself, as AGENTS.md says, so
# a test can hand it the recording canvas and see what it drew. This fails
# on any screen outside the drawing layer that calls SDL's drawing or text
# functions, or uses what they draw with, and on the game program or the
# sound doing so: only the drawing layer draws, and the platform's window,
# which clears each frame. CTest runs it as
#
#     cmake -DROOT=<the project folder> -P tests/CheckDrawing.cmake
#
# It reads every C++ file in src/screen but src/screen/draw, in src/game
# and in src/sound, with its comments and strings taken out, as the whole
# numbers check does, so a comment may name what it never calls. What draws
# is every name of SDL's with Render, Texture, Surface or GPU in it, such as
# SDL_RenderFillRect, SDL_SetRenderDrawColor, SDL_Renderer and
# SDL_CreateTextureFromSurface; SDL's blits, SDL_BlitSurface among them;
# the loading and saving of pictures, as SDL_LoadPNG does; SDL's debug text,
# SDL_RenderDebugText and SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE; and all of
# SDL_ttf, whose names start with TTF_.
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

# The start of a name of SDL's or SDL_ttf's that draws, and such a name
# whole, with nothing just before it that could be part of another name
set(DRAWS "SDL_[${WORDY}]*(Render|Texture|Surface|GPU)|SDL_Blit")
string(APPEND DRAWS "|SDL_(Load|Save)(PNG|BMP)|SDL_DEBUG_TEXT|TTF_")
set(DRAWING "(^|[^${WORDY}])((${DRAWS})[${WORDY}]*)")

file(GLOB_RECURSE files RELATIVE "${ROOT}" LIST_DIRECTORIES false
    "${ROOT}/src/screen/*" "${ROOT}/src/game/*" "${ROOT}/src/sound/*")
list(FILTER files INCLUDE REGEX "\\.(h|hpp|c|cc|cpp|cxx|inl|ipp)$")
list(FILTER files EXCLUDE REGEX "^src/screen/draw/")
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
        if(line MATCHES "${DRAWING}")
            string(CONCAT problem "${file}:${number} uses "
                "${CMAKE_MATCH_2}, which draws with SDL itself")
            list(APPEND problems "${problem}")
        endif()
    endforeach()
endforeach()

if(fileCount EQUAL 0)
    list(APPEND problems "${ROOT}/src/screen has no screens to check")
endif()

if(problems)
    list(LENGTH problems problemCount)
    list(JOIN problems "\n  " report)
    message(FATAL_ERROR "The drawing check found ${problemCount} "
        "problem(s):\n  ${report}\nOnly the drawing layer, src/screen/draw, "
        "draws with SDL. A screen draws through the Canvas in "
        "src/screen/draw/Canvas.h, as AGENTS.md says, and the game hands it "
        "the real one.")
endif()
message(STATUS "The drawing check passed: none of the ${fileCount} files in "
    "src/screen outside src/screen/draw, in src/game or in src/sound draws "
    "with SDL itself")
