# The no-decoder check, from Chapter 25. The page carries no reader of a
# picture's file of its own, since the browser decodes the pictures' copies
# itself, as "The Pictures in Node" in docs/SAME.md says, so this fails on a
# page's code, its .wasm, that holds SDL's reader of a PNG, SDL_LoadPNG(),
# or of a BMP, SDL_LoadBMP(). CTest runs it in the web preset, on the page's
# .wasm, as no_decoder:
#
#     cmake -DWASM=<the page's .wasm> -P tests/CheckNoDecoder.cmake
#
# Each of SDL's readers says, when it's given a file that isn't its kind,
# words no other part of SDL has, so a file that holds them holds the
# reader. The check reads the file's text, the runs of letters and the like
# among its bytes, as a .wasm keeps its words, and looks for those words in
# them, saying "<the file> holds SDL's reader of <the kind>" on a line of
# its own for each it finds. stb_image's own words, which the page holds
# through SDL's conversion of a camera's frames, are no reader of a file,
# so it lets them be. Its own cases are in tests/contracts/Chapter25Tests.cpp
cmake_minimum_required(VERSION 3.25)

if(NOT DEFINED WASM)
    message(FATAL_ERROR "Say which page's code to look in: "
        "cmake -DWASM=<the page's .wasm> -P ${CMAKE_SCRIPT_MODE_FILE}")
endif()

# A file that isn't there holds nothing, which is no pass
if(NOT EXISTS "${WASM}" OR IS_DIRECTORY "${WASM}")
    message(FATAL_ERROR "The no-decoder check can't look:\n"
        "  ${WASM} isn't there to look in")
endif()

# Each reader's kind, and the words it says when it's given another kind of
# file, as SDL 3.4.2 says them
set(KINDS PNG BMP)
set(WORDS_PNG "File is not a PNG file")
set(WORDS_BMP "File is not a Windows BMP file")

# The file's text, every run of its bytes that could be words, which holds
# either reader's words, if it holds them at all
file(STRINGS "${WASM}" texts REGEX "File is not a ")

set(problems "")
foreach(kind IN LISTS KINDS)
    set(found OFF)
    foreach(text IN LISTS texts)
        string(FIND "${text}" "${WORDS_${kind}}" at)
        if(NOT at EQUAL -1)
            set(found ON)
        endif()
    endforeach()
    if(found)
        list(APPEND problems "${WASM} holds SDL's reader of ${kind}")
    endif()
endforeach()

if(problems)
    list(LENGTH problems problemCount)
    list(JOIN problems "\n  " report)
    message(FATAL_ERROR "The no-decoder check found ${problemCount} "
        "problem(s):\n  ${report}\nThe page carries no reader of a "
        "picture's file, as docs/SAME.md says: it's given the browser's side "
        "of the assets, src/platform/BrowserAssets.cpp, and only the "
        "programs that run in Node are given Windows' side, which reads PNG.")
endif()
message(STATUS "The no-decoder check passed: ${WASM} holds neither of "
    "SDL's readers of a picture's file")
