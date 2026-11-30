# The download check, the measuring script of docs/WEB.md, from Chapter 24:
# how much of the browser's page a web server sends before the title shows,
# held to 15 MB. Run as
#
#     cmake -DPAGE=<the page's folder> -P tests/CheckDownload.cmake
#
# with -DMOST=<bytes> for another limit than 15 MB, of 1,048,576 bytes each,
# which is 15,728,640 bytes. What the title needs is every file in the
# page's folder, at any depth, but those in the folder named later at its
# top, and each counts as a web server sends it: compressed with gzip, at
# gzip's own level, 6, or as it is, if that's smaller, since a server
# doesn't compress what wouldn't shrink. It says, on a line of its own,
# "The title's download is N bytes, of at most M", and exits with 0, where
# N is no more than M, or "The title's download is N bytes, more than M",
# and fails, where N is more. A folder with no index.html, or none at all,
# is no page, so it says "<folder> has no index.html to measure", with the
# folder as it was given, and fails. CTest runs it in the web preset as the
# check named download, on the page, with the 15 MB limit, and the
# contract's own cases in tests/contracts/Chapter24Tests.cpp run it on
# small pages of their own.
cmake_minimum_required(VERSION 3.25)

if(NOT DEFINED PAGE)
    message(FATAL_ERROR "Say which page to measure: cmake -DPAGE=<the "
        "page's folder> -P ${CMAKE_SCRIPT_MODE_FILE}")
endif()
if(NOT DEFINED MOST)
    math(EXPR MOST "15 * 1024 * 1024")
endif()
if(NOT MOST MATCHES "^[0-9]+$")
    message(FATAL_ERROR "The limit, MOST, must be a number of bytes, not "
        "\"${MOST}\"")
endif()

# The page is a folder with its index.html in it. Its path is made whole,
# without a slash at its end, for what's written beside it
get_filename_component(folder "${PAGE}" ABSOLUTE)
string(REGEX REPLACE "/+$" "" folder "${folder}")
if(NOT IS_DIRECTORY "${folder}" OR NOT EXISTS "${folder}/index.html" OR
   IS_DIRECTORY "${folder}/index.html")
    message(NOTICE "${PAGE} has no index.html to measure")
    message(FATAL_ERROR "There's no page to measure")
endif()

# Every file in the page's folder, at any depth, but in later at its top
file(GLOB_RECURSE files RELATIVE "${folder}" LIST_DIRECTORIES false
    "${folder}/*")
list(FILTER files EXCLUDE REGEX "^later/")
list(SORT files)

# Each file as a server sends it: gzip's, or its own, whichever is smaller.
# The gzip is written beside the page, never in it, and taken away after
set(squeezed "${folder}.gzip-measured")
set(bytes 0)
foreach(file IN LISTS files)
    file(SIZE "${folder}/${file}" size)
    file(ARCHIVE_CREATE OUTPUT "${squeezed}" PATHS "${folder}/${file}"
        FORMAT raw COMPRESSION GZip COMPRESSION_LEVEL 6)
    file(SIZE "${squeezed}" gzipped)
    if(gzipped LESS size)
        set(size ${gzipped})
    endif()
    math(EXPR bytes "${bytes} + ${size}")
endforeach()
file(REMOVE "${squeezed}")

if(bytes GREATER MOST)
    message(NOTICE "The title's download is ${bytes} bytes, more than ${MOST}")
    message(FATAL_ERROR "What the title needs is over its limit")
endif()
message(NOTICE "The title's download is ${bytes} bytes, of at most ${MOST}")
