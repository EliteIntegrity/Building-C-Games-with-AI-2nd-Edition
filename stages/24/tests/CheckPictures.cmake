# The picture check, from Chapter 21. It reads every file among the game's
# pictures, in assets/pictures, and fails on one that isn't as the art
# orders in the book's evidence for Chapter 21 define a picture, whatever
# src/screen/Pictures.h lists, so the list and the files can't drift from
# the orders together. CTest runs it as
#
#     cmake -DROOT=<the project folder> -P tests/CheckPictures.cmake
#
# The orders name each picture by its kind, and give each kind its size and
# its background. The game names the orders' creatures enemies, as the data
# does, and finds a picture by its path in assets/pictures:
#
#     caver.png             1024 x 1536   transparent
#     enemies/<id>.png      1024 x 1024   transparent   an enemy's id
#     cards/<id>.png        1024 x 768    painted       a card's id, never
#                                                       a mended form's
#     caves/<cave>.png      1536 x 864    painted       upper, middle,
#                                                       deep or boss
#     title.png             1536 x 864    painted
#
# So it fails on a file that isn't a PNG, one named as no order names a
# picture, or after a card, an enemy or a cave the data doesn't have, or
# after a mended card, which shows its card's picture; on a picture that
# isn't its kind's size; and on a transparent one, a figure cut out of its
# background, whose PNG can't hold a transparent pixel, having no alpha
# channel and no tRNS chunk. It also fails when a card, an enemy or a cave
# that the data and the orders name, or the caver or the title, has no
# picture. It reads only each PNG's header, since CMake can't unpack the
# pixels, so whether a transparent picture's corners are clear and its
# figure stands on its bottom edge, and whether a painted one has no
# transparent pixel, are checked in the real canvas's harness, which reads
# them with SDL, in tests/canvas/CanvasPictureFileTests.cpp.
cmake_minimum_required(VERSION 3.25)

if(NOT DEFINED ROOT)
    message(FATAL_ERROR "Say which folder to check: "
        "cmake -DROOT=<the project folder> -P ${CMAKE_SCRIPT_MODE_FILE}")
endif()

# From Chapter 23, the folder made whole, as the contract check makes it, so
# that one given by hand as ".", from the folder the check is run in, finds
# the files a whole path does
get_filename_component(ROOT "${ROOT}" ABSOLUTE)

set(PICTURES "${ROOT}/assets/pictures")
set(CAVES upper middle deep boss)

# The first eight bytes of every PNG, and the types of the chunks that
# matter here, as hexadecimal, as file(READ ... HEX) gives them
set(PNG_SIGNATURE "89504e470d0a1a0a")
set(IHDR "49484452")
set(IDAT "49444154")
set(IEND "49454e44")
set(TRNS "74524e53")

# Sets the variables named by CARDS and MENDED to the ids of the cards in
# data/cards.json: those that aren't mended forms, which have pictures of
# their own, and those that are, which show their cards' pictures
function(read_cards cards mended)
    file(READ "${ROOT}/data/cards.json" json)
    string(JSON count LENGTH "${json}")
    set(own "")
    set(forms "")
    if(count GREATER 0)
        math(EXPR last "${count} - 1")
        foreach(place RANGE ${last})
            string(JSON card GET "${json}" ${place})
            string(JSON id GET "${card}" id)
            string(JSON rarity GET "${card}" rarity)
            if(rarity STREQUAL "mended")
                list(APPEND forms "${id}")
            else()
                list(APPEND own "${id}")
            endif()
        endforeach()
    endif()
    set(${cards} "${own}" PARENT_SCOPE)
    set(${mended} "${forms}" PARENT_SCOPE)
endfunction()

# Sets the variable named by ENEMIES to the ids of the enemies in
# data/enemies.json
function(read_enemies enemies)
    file(READ "${ROOT}/data/enemies.json" json)
    string(JSON count LENGTH "${json}")
    set(ids "")
    if(count GREATER 0)
        math(EXPR last "${count} - 1")
        foreach(place RANGE ${last})
            string(JSON id GET "${json}" ${place} id)
            list(APPEND ids "${id}")
        endforeach()
    endif()
    set(${enemies} "${ids}" PARENT_SCOPE)
endfunction()

# The number in these hexadecimal digits
function(number_of hex out)
    math(EXPR number "0x${hex}")
    set(${out} "${number}" PARENT_SCOPE)
endfunction()

# Reads the header of the PNG at PATH. Sets PNG_OK to whether it's a PNG
# whose first chunk is IHDR, PNG_WIDTH and PNG_HEIGHT to its size in
# pixels, PNG_COLOR to its color type, and PNG_CAN_BE_CLEAR to whether its
# pixels can be transparent: color type 4, gray and alpha, or 6, RGB and
# alpha, or a tRNS chunk before its pixels
function(read_png path)
    set(PNG_OK FALSE PARENT_SCOPE)
    file(SIZE "${path}" size)
    if(size LESS 33)
        return()
    endif()
    file(READ "${path}" head LIMIT 33 HEX)
    string(SUBSTRING "${head}" 0 16 signature)
    string(SUBSTRING "${head}" 24 8 type)
    if(NOT signature STREQUAL PNG_SIGNATURE OR NOT type STREQUAL IHDR)
        return()
    endif()
    string(SUBSTRING "${head}" 32 8 width)
    string(SUBSTRING "${head}" 40 8 height)
    string(SUBSTRING "${head}" 50 2 color)
    number_of(${width} width)
    number_of(${height} height)
    number_of(${color} color)

    # The chunks after IHDR, up to the pixels: each one's length and type,
    # then its data and four bytes of checksum
    set(clear FALSE)
    if(color EQUAL 4 OR color EQUAL 6)
        set(clear TRUE)
    endif()
    set(offset 33)
    foreach(chunk RANGE 1 64)
        math(EXPR end "${offset} + 8")
        if(end GREATER size)
            break()
        endif()
        file(READ "${path}" piece OFFSET ${offset} LIMIT 8 HEX)
        string(SUBSTRING "${piece}" 0 8 length)
        string(SUBSTRING "${piece}" 8 8 type)
        if(type STREQUAL IDAT OR type STREQUAL IEND)
            break()
        endif()
        if(type STREQUAL TRNS)
            set(clear TRUE)
        endif()
        number_of(${length} length)
        math(EXPR offset "${offset} + 12 + ${length}")
    endforeach()

    set(PNG_OK TRUE PARENT_SCOPE)
    set(PNG_WIDTH ${width} PARENT_SCOPE)
    set(PNG_HEIGHT ${height} PARENT_SCOPE)
    set(PNG_COLOR ${color} PARENT_SCOPE)
    set(PNG_CAN_BE_CLEAR ${clear} PARENT_SCOPE)
endfunction()

# Adds a problem, made of its pieces, to the problems found
macro(add_problem)
    string(CONCAT problem ${ARGN})
    list(APPEND problems "${problem}")
endmacro()

read_cards(cardIds mendedIds)
list(JOIN CAVES ", " caveNames)
read_enemies(enemyIds)

if(NOT IS_DIRECTORY "${PICTURES}")
    message(FATAL_ERROR "The picture check found no pictures' folder, "
        "assets/pictures")
endif()
file(GLOB_RECURSE files RELATIVE "${PICTURES}" LIST_DIRECTORIES false
    "${PICTURES}/*")
list(SORT files)

set(problems "")
set(seen "")
foreach(file IN LISTS files)
    # The kind of picture the file's name says it is, and the size and the
    # background the orders give that kind
    set(kind "")
    if(file STREQUAL "caver.png")
        set(kind "the caver")
        set(size 1024 1536)
        set(transparent TRUE)
    elseif(file STREQUAL "title.png")
        set(kind "the title's picture")
        set(size 1536 864)
        set(transparent FALSE)
    elseif(file MATCHES "^caves/([^/]+)\\.png$")
        if(CMAKE_MATCH_1 IN_LIST CAVES)
            set(kind "a cave")
            set(size 1536 864)
            set(transparent FALSE)
        else()
            add_problem("assets/pictures/${file} is named after "
                "no cave: the caves are ${caveNames}")
            continue()
        endif()
    elseif(file MATCHES "^cards/([^/]+)\\.png$")
        set(id "${CMAKE_MATCH_1}")
        if(id IN_LIST cardIds)
            set(kind "a card's picture")
            set(size 1024 768)
            set(transparent FALSE)
        elseif(id IN_LIST mendedIds)
            add_problem("assets/pictures/${file} is named after "
                "${id}, a mended card, which shows its card's picture "
                "and has none of its own")
            continue()
        else()
            add_problem("assets/pictures/${file} is named after "
                "${id}, which isn't a card in data/cards.json")
            continue()
        endif()
    elseif(file MATCHES "^enemies/([^/]+)\\.png$")
        set(id "${CMAKE_MATCH_1}")
        if(id IN_LIST enemyIds)
            set(kind "an enemy")
            set(size 1024 1024)
            set(transparent TRUE)
        else()
            add_problem("assets/pictures/${file} is named after "
                "${id}, which isn't an enemy in data/enemies.json")
            continue()
        endif()
    else()
        add_problem("assets/pictures/${file} isn't named as the "
            "art orders name a picture: caver.png, title.png, "
            "caves/<cave>.png, cards/<card's id>.png or "
            "enemies/<enemy's id>.png")
        continue()
    endif()
    list(APPEND seen "${file}")

    read_png("${PICTURES}/${file}")
    if(NOT PNG_OK)
        add_problem("assets/pictures/${file} isn't a PNG")
        continue()
    endif()
    list(GET size 0 width)
    list(GET size 1 height)
    if(NOT PNG_WIDTH EQUAL width OR NOT PNG_HEIGHT EQUAL height)
        add_problem("assets/pictures/${file} is ${PNG_WIDTH} by "
            "${PNG_HEIGHT} pixels, but ${kind} is ${width} by ${height}")
    endif()
    if(transparent AND NOT PNG_CAN_BE_CLEAR)
        add_problem("assets/pictures/${file} has no alpha channel "
            "and no tRNS chunk, so it can't be cut out of its background, "
            "as ${kind} is")
    endif()
endforeach()

# Every picture the orders and the data name has its file
set(expected caver.png title.png)
foreach(cave IN LISTS CAVES)
    list(APPEND expected "caves/${cave}.png")
endforeach()
foreach(id IN LISTS cardIds)
    list(APPEND expected "cards/${id}.png")
endforeach()
foreach(id IN LISTS enemyIds)
    list(APPEND expected "enemies/${id}.png")
endforeach()
foreach(file IN LISTS expected)
    if(NOT file IN_LIST seen)
        add_problem("assets/pictures/${file} is missing")
    endif()
endforeach()

if(problems)
    list(LENGTH problems problemCount)
    list(JOIN problems "\n  " report)
    message(FATAL_ERROR "The picture check found ${problemCount} "
        "problem(s):\n  ${report}\nThe pictures' names, sizes and "
        "backgrounds are the art orders', as the top of "
        "tests/CheckPictures.cmake and src/screen/Pictures.h say.")
endif()
list(LENGTH seen pictureCount)
message(STATUS "The picture check passed: ${pictureCount} pictures, each "
    "named as the orders name it, at its size, and every one the data "
    "names among them")
