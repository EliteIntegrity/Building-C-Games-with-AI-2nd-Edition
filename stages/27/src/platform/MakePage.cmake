# Makes the browser's page folder around the program, as Page.cmake says,
# from Chapter 24. The browser's build runs it at every build as
#
#     cmake -DPAGE=<the page's folder> -DPROGRAM=Wickdown -DHTML=<Page.html>
#         -DSCRIPT=<Page.js> -DDATA=<data> -DFONT=<the font's folder>
#         -DASSETS=<assets>
#         -DCOPIES=<assets/web/pictures> -DFILES=/wickdown
#         -DTITLE_PICTURES=title -DSOON=music/title -P MakePage.cmake
#
# It copies each file the game opens into the page's folder, only where
# it's changed: the data's .json files to data, the font's .ttf files to
# font, and the pictures' copies, the title's to pictures, and the rest,
# with the sounds and the music, to later; and from Part 4's review, the
# font's licenses, its .txt files, to later/licenses, which the page lists
# nowhere, since it never fetches them. It writes index.html from
# Page.html, with the list of those files in it, where Page.html says
# @WICKDOWN_FILES@, and from Part 4's review, the page's script, Page.js,
# where it says @WICKDOWN_SCRIPT@, and takes out anything else in the
# folder but the program, so the folder holds only what a server sends.
cmake_minimum_required(VERSION 3.25)

foreach(needed PAGE PROGRAM HTML SCRIPT DATA FONT ASSETS COPIES FILES)
    if(NOT DEFINED ${needed})
        message(FATAL_ERROR "MakePage.cmake needs -D${needed}, as its "
            "first comment says")
    endif()
endforeach()
foreach(program_file "${PROGRAM}.js" "${PROGRAM}.wasm")
    if(NOT EXISTS "${PAGE}/${program_file}")
        message(FATAL_ERROR "There's no ${PAGE}/${program_file} to make "
            "the page around")
    endif()
endforeach()

# The page's files, by their paths in the page's folder, and the list of
# them for the page's script, as JSON: what the title needs, and what comes
# later, by the path the game opens each at
set(kept "index.html" "${PROGRAM}.js" "${PROGRAM}.wasm")
set(title "")
set(later "")
set(soon "")

# Copies this file to this path in the page's folder, if it's changed, and
# sets size to its size in bytes
macro(take from to)
    get_filename_component(folder "${PAGE}/${to}" DIRECTORY)
    file(MAKE_DIRECTORY "${folder}")
    file(COPY_FILE "${from}" "${PAGE}/${to}" ONLY_IF_DIFFERENT)
    list(APPEND kept "${to}")
    file(SIZE "${from}" size)
endmacro()

# What the title needs, which the page's script writes into the program's
# own files at their paths before it starts, as a path, or for its
# pictures, decodes, as a picture, by its PNG's path
macro(take_for_title from to kind path)
    take("${from}" "${to}")
    string(APPEND title "\n{\"url\":\"${to}\",\"size\":${size},"
        "\"${kind}\":\"${path}\"},")
endmacro()

# What comes later, by the path the game opens it at
macro(take_later from to path what)
    take("${from}" "later/${to}")
    string(APPEND later "\n\"${path}\":"
        "{\"url\":\"later/${to}\",\"size\":${size},\"kind\":\"${what}\"},")
endmacro()

# The data and the font, which the game opens before it shows anything
file(GLOB data RELATIVE "${DATA}" "${DATA}/*.json")
list(SORT data)
foreach(name IN LISTS data)
    take_for_title("${DATA}/${name}" "data/${name}" path
        "${FILES}/data/${name}")
endforeach()
file(GLOB fonts RELATIVE "${FONT}" "${FONT}/*.ttf")
list(SORT fonts)
foreach(name IN LISTS fonts)
    take_for_title("${FONT}/${name}" "font/${name}" path
        "${FILES}/font/${name}")
endforeach()

# From Part 4's review, the font's licenses, the .txt files beside it, which
# ask that their text goes with it: in later/licenses, so they count toward
# nothing the title needs, and in no list, so the page never fetches them
file(GLOB licenses RELATIVE "${FONT}" "${FONT}/*.txt")
list(SORT licenses)
foreach(name IN LISTS licenses)
    take("${FONT}/${name}" "later/licenses/${name}")
endforeach()

# The pictures' copies, each named as its picture is, with its form's
# ending, and found by the game at its PNG's path, as platform/Assets.h says
file(GLOB_RECURSE copies RELATIVE "${COPIES}" LIST_DIRECTORIES false
    "${COPIES}/*")
list(SORT copies)
foreach(copy IN LISTS copies)
    string(REGEX REPLACE "\\.[^./]*$" "" name "${copy}")
    set(png "${FILES}/assets/pictures/${name}.png")
    if(name IN_LIST TITLE_PICTURES)
        take_for_title("${COPIES}/${copy}" "pictures/${copy}" picture
            "${png}")
    else()
        take_later("${COPIES}/${copy}" "pictures/${copy}" "${png}" picture)
    endif()
endforeach()

# The sounds and the music, by their paths in the assets folder, and the
# music the page fetches as soon as the title has shown
foreach(kind sounds music)
    file(GLOB_RECURSE files RELATIVE "${ASSETS}" LIST_DIRECTORIES false
        "${ASSETS}/${kind}/*")
    list(SORT files)
    foreach(file IN LISTS files)
        set(path "${FILES}/assets/${file}")
        take_later("${ASSETS}/${file}" "${file}" "${path}" sound)
        foreach(early IN LISTS SOON)
            if(file MATCHES "^${early}/")
                string(APPEND soon "\n\"${path}\",")
            endif()
        endforeach()
    endforeach()
endforeach()

# The program, which the page fetches itself, to show how far it's got
file(SIZE "${PAGE}/${PROGRAM}.js" script_size)
file(SIZE "${PAGE}/${PROGRAM}.wasm" wasm_size)
set(program "{\"script\":{\"url\":\"${PROGRAM}.js\",\"size\":${script_size}}")
string(APPEND program
    ",\"wasm\":{\"url\":\"${PROGRAM}.wasm\",\"size\":${wasm_size}}}")

# The list, as JSON, without the commas after each list's last item
foreach(list title later soon)
    string(REGEX REPLACE ",$" "" ${list} "${${list}}")
endforeach()
set(json "{\n\"program\":${program},\n\"title\":[${title}],")
string(APPEND json "\n\"later\":{${later}},\n\"soon\":[${soon}]\n}")

# index.html, written only if it's changed
file(READ "${HTML}" html)
file(READ "${SCRIPT}" script)
string(REGEX REPLACE "\n$" "" script "${script}")
string(REPLACE "@WICKDOWN_SCRIPT@" "${script}" html "${html}")
string(REPLACE "@WICKDOWN_FILES@" "${json}" html "${html}")
set(index "${PAGE}/index.html")
set(old "")
if(EXISTS "${index}")
    file(READ "${index}" old)
endif()
if(NOT old STREQUAL html)
    file(WRITE "${index}" "${html}")
endif()

# Nothing else stays in the page's folder
file(GLOB_RECURSE present RELATIVE "${PAGE}" LIST_DIRECTORIES false
    "${PAGE}/*")
foreach(file IN LISTS present)
    if(NOT file IN_LIST kept)
        file(REMOVE "${PAGE}/${file}")
        message(STATUS "Took ${file} out of the page, which doesn't need it")
    endif()
endforeach()
list(LENGTH kept count)
message(STATUS "The page in ${PAGE} has ${count} files")
