# The check of the map. docs/MAP.md names every file of code in the game,
# folder by folder, each with the first paragraph of its first comment,
# which says what the file is for. This check makes the map afresh from the
# files, and fails when docs/MAP.md differs from it, so that the map can't
# go stale, and when a file of code has no first comment to give it. It
# also fails when a part, a folder under src, has no README.md, or its
# README doesn't name one of the part's files, and when it finds no code at
# all, since a check that passes on nothing is telling a lie.
#
# CTest runs it as
#
#     cmake -D TOP=<folder> -P tests/map.cmake
#
# Given -D WRITE=ON as well, it writes the map rather than checking it, so
# after a first comment is changed, or a file is added, moved or taken
# away, the map is made again, from the game's folder, by
#
#     cmake -D TOP=. -D WRITE=ON -P tests/map.cmake
#
# Given -D EXPECT=<file>, it passes only if the faults it finds are exactly
# the lines of that file. That's how it shows it finds them. The map may be
# named with -D MAP=<file>, and is otherwise docs/MAP.md in the folder. Each
# path may be named in full or from wherever the check is run.
#
# A first comment is the comment at the very top of a file, after only a
# batch file's "@echo off", and its first paragraph runs to its first line
# that holds the comment's mark alone. A web page's first comment runs from
# the <!-- that begins the page to its -->, and its first paragraph to its
# first blank line, or its end. Other people's code in third_party,
# what the builds and Visual Studio make, and the checks' planted faults
# are left out, as are the files that hold no code or can't hold a comment,
# such as the presets, whose JSON has none. Why is decision 25 in
# docs/DECISIONS.md.
cmake_minimum_required(VERSION 3.25)

if(NOT DEFINED TOP)
    message(FATAL_ERROR "Name the game's folder, with -D TOP=<folder>")
endif()

# What counts as code, as the check of sizes has it, but for JSON. A web
# page's template, such as page.html.in, which Emscripten fills in as it
# would a page named .html, is a web page too
set(code "\\.(h|hh|hpp|hxx|inl|c|cc|cpp|cxx|cmake|cmd|bat|ps1|sh|py")
string(APPEND code "|js|mjs|html|html\\.in|css)$|(^|/)CMakeLists\\.txt$")

# The kinds of code whose comments the map can read, by how a file's name
# ends, each with its comment's mark, and web pages, whose comments are
# HTML's. Code of another kind, such as a style sheet, fails the check
# until its kind and mark are added here
set(slashes "\\.(h|hh|hpp|hxx|inl|c|cc|cpp|cxx)$")
set(hashes "\\.(cmake|ps1)$|(^|/)CMakeLists\\.txt$")
set(rems "\\.(cmd|bat)$")
set(pages "\\.html(\\.in)?$")

# The folders left out: other people's code, what the builds and Visual
# Studio make, git's own, and the checks' planted faults
set(left_out third_party build out .vs .git tests/borders tests/sizes
    tests/test_files tests/contract tests/replay tests/map)

# Each path named in full, with forward slashes, since file(GLOB) can make
# paths relative only to a folder named in full. A path that isn't full is
# taken from wherever the check is run
cmake_path(SET TOP NORMALIZE "${TOP}")
cmake_path(ABSOLUTE_PATH TOP NORMALIZE)
string(REGEX REPLACE "([^:/])/+$" "\\1" TOP "${TOP}")
if(NOT DEFINED MAP)
    set(MAP "${TOP}/docs/MAP.md")
endif()
foreach(path IN ITEMS MAP EXPECT)
    if(DEFINED ${path})
        cmake_path(SET ${path} NORMALIZE "${${path}}")
        cmake_path(ABSOLUTE_PATH ${path} NORMALIZE)
    endif()
endforeach()
file(RELATIVE_PATH map_name "${TOP}" "${MAP}")

# Adds a fault to the list, from the pieces of its message
function(fault)
    string(CONCAT text ${ARGN})
    set(faults ${faults} "${text}" PARENT_SCOPE)
endfunction()

# Every file of code, found folder by folder from the top, so that the
# folders left out, which can hold thousands of files, are never searched
set(files "")
file(GLOB entries LIST_DIRECTORIES true RELATIVE "${TOP}" "${TOP}/*")
foreach(entry IN LISTS entries)
    if(entry IN_LIST left_out)
        continue()
    elseif(IS_DIRECTORY "${TOP}/${entry}")
        file(GLOB_RECURSE found LIST_DIRECTORIES false RELATIVE "${TOP}"
            "${TOP}/${entry}/*")
        list(APPEND files ${found})
    else()
        list(APPEND files "${entry}")
    endif()
endforeach()
foreach(folder IN LISTS left_out)
    string(REPLACE "." "\\." folder "${folder}")
    list(FILTER files EXCLUDE REGEX "^${folder}/")
endforeach()
list(FILTER files INCLUDE REGEX "${code}")
list(SORT files)

# A check that finds no code to map would pass on nothing, so it fails
# instead, whether the folder is missing or holds no code
if(NOT files)
    set(why "isn't a folder")
    if(IS_DIRECTORY "${TOP}")
        set(why "holds no file of code")
    endif()
    message(FATAL_ERROR "There's nothing to map: ${TOP} ${why}. Name the "
        "game's folder, with -D TOP=<folder>.")
endif()

# Each file's line in the map, from the first paragraph of its first
# comment, joined into one line. A < is written \< so that Markdown can't
# take it for the start of a tag, such as <cmath>
set(faults "")
set(folders "")
set(mapped "")
foreach(file IN LISTS files)
    if(file MATCHES "${slashes}")
        set(mark "//")
    elseif(file MATCHES "${hashes}")
        set(mark "#")
    elseif(file MATCHES "${rems}")
        set(mark "rem")
    elseif(file MATCHES "${pages}")
        set(mark "<!--")
    else()
        fault("${file}: is a kind of code whose comments the map can't "
            "read yet")
        continue()
    endif()
    file(READ "${TOP}/${file}" text)
    string(REPLACE "\r" "" text "${text}")
    if(mark STREQUAL "rem")
        string(REGEX REPLACE "^@echo off\n" "" text "${text}")
    endif()
    if(mark STREQUAL "<!--")
        # A page's comment, from its <!-- to its -->, to its first blank
        # line, with its lines joined
        set(first "")
        string(FIND "${text}" "-->" end)
        if(text MATCHES "^<!--" AND end GREATER 4)
            math(EXPR length "${end} - 4")
            string(SUBSTRING "${text}" 4 ${length} first)
            string(REGEX REPLACE "\n[ \t]*\n.*$" "" first "${first}")
            string(STRIP "${first}" first)
            string(REGEX REPLACE "[ \t]*\n[ \t]*" " " first "${first}")
        endif()
    else()
        string(REGEX MATCH "^(${mark} [^\n]*\n)+" first "${text}")
        string(REGEX REPLACE "\n$" "" first "${first}")
        string(REPLACE "\n${mark} " " " first "${first}")
        string(REGEX REPLACE "^${mark} " "" first "${first}")
    endif()
    if(first STREQUAL "")
        fault("${file}: has no first comment to say what it's for")
        continue()
    endif()
    string(REPLACE "<" "\\<" first "${first}")
    string(SHA1 key "${file}")
    set(line_${key} "- `${file}`: ${first}")
    get_filename_component(folder "${file}" DIRECTORY)
    if(folder STREQUAL "")
        set(folder ".")
    endif()
    list(APPEND folders "${folder}")
    list(APPEND mapped "${file}")
endforeach()
list(REMOVE_DUPLICATES folders)
list(SORT folders)

# The map, as the files make it: what it is, then a heading for each folder,
# with its README if it has one, and a line for each of its files
set(made "# Wickstand: The Map of the Code\n\n")
string(APPEND made "Every file of code in the game, folder by folder, "
    "each with the first paragraph of its first comment, which says what "
    "the file is for. It's made from the files themselves by "
    "`tests/map.cmake`, never by hand, and CTest's check `map` fails when "
    "this file and the files disagree. So to change what it says of a "
    "file, change the file's first comment, and after a first comment is "
    "changed, or a file is added, moved or taken away, make it again by "
    "running this from the game's folder, with Visual Studio's tools set "
    "up as `AGENTS.md` says:\n\n"
    "    cmake -D TOP=. -D WRITE=ON -P tests/map.cmake\n\n"
    "It leaves out other people's code, in `third_party`, what the builds "
    "make, the checks' planted faults, and the files that hold no code or "
    "can't hold a comment: the presets, the stored records, the lists and "
    "the documents. Each part's README, in its folder, says what the part "
    "does and where to start reading it.\n")
foreach(folder IN LISTS folders)
    if(folder STREQUAL ".")
        string(APPEND made "\n## The Game's Folder\n\n")
    else()
        string(APPEND made "\n## `${folder}`\n\n")
        if(EXISTS "${TOP}/${folder}/README.md")
            string(APPEND made "Start with its README, "
                "`${folder}/README.md`.\n\n")
        endif()
    endif()
    foreach(file IN LISTS mapped)
        get_filename_component(home "${file}" DIRECTORY)
        if(home STREQUAL folder OR (home STREQUAL "" AND folder STREQUAL "."))
            string(SHA1 key "${file}")
            string(APPEND made "${line_${key}}\n")
        endif()
    endforeach()
endforeach()

# Splits a text into a list of its lines, with backslashes, semicolons and
# square brackets, which CMake's lists treat specially, held as marks of
# their own until the lines are given back with unmark_line
string(ASCII 1 semicolon_mark)
string(ASCII 2 open_mark)
string(ASCII 3 close_mark)
string(ASCII 4 backslash_mark)
function(lines_of text out)
    string(REPLACE "\\" "${backslash_mark}" text "${text}")
    string(REPLACE ";" "${semicolon_mark}" text "${text}")
    string(REPLACE "[" "${open_mark}" text "${text}")
    string(REPLACE "]" "${close_mark}" text "${text}")
    string(REPLACE "\n" ";" text "${text}")
    set(${out} "${text}" PARENT_SCOPE)
endfunction()

# Gives back a line that lines_of split off, as it was
function(unmark_line line out)
    string(REPLACE "${backslash_mark}" "\\" line "${line}")
    string(REPLACE "${semicolon_mark}" ";" line "${line}")
    string(REPLACE "${open_mark}" "[" line "${line}")
    string(REPLACE "${close_mark}" "]" line "${line}")
    set(${out} "${line}" PARENT_SCOPE)
endfunction()

# Writing the map, which is done only once every file has a first comment
# to give it
list(LENGTH mapped count)
if(WRITE AND NOT faults)
    file(WRITE "${MAP}" "${made}")
    message(STATUS "Wrote ${MAP}, which maps ${count} files of code")
endif()

# Each part, a folder directly under src, has a README that names every
# one of its files of code, alone or with its folder, between backquotes
set(parts "${files}")
list(FILTER parts INCLUDE REGEX "^src/[^/]+/")
list(TRANSFORM parts REPLACE "^(src/[^/]+)/.*$" "\\1")
list(REMOVE_DUPLICATES parts)
foreach(part IN LISTS parts)
    if(NOT EXISTS "${TOP}/${part}/README.md")
        fault("${part}: is a part with no README.md")
        continue()
    endif()
    file(READ "${TOP}/${part}/README.md" readme)
    foreach(file IN LISTS files)
        string(FIND "${file}" "${part}/" at)
        if(NOT at EQUAL 0)
            continue()
        endif()
        string(LENGTH "${part}/" skip)
        string(SUBSTRING "${file}" ${skip} -1 name)
        string(FIND "${readme}" "`${name}`" alone)
        string(FIND "${readme}" "/${name}`" within)
        if(alone EQUAL -1 AND within EQUAL -1)
            fault("${part}/README.md: doesn't name ${name}, one of its "
                "part's files")
        endif()
    endforeach()
endforeach()

# Checking the map, unless it was to be written: each file's line, then
# each line the map holds for a file that isn't there, then the headings and
# the words around them
if(NOT WRITE AND NOT EXISTS "${MAP}")
    fault("${map_name}: is missing")
elseif(NOT WRITE)
    file(READ "${MAP}" held)
    string(REPLACE "\r" "" held "${held}")
    if(NOT held STREQUAL made)
        foreach(file IN LISTS mapped)
            string(SHA1 key "${file}")
            string(FIND "${held}" "\n${line_${key}}\n" at)
            if(NOT at EQUAL -1)
                continue()
            endif()
            string(FIND "${held}" "\n- `${file}`: " named)
            if(named EQUAL -1)
                fault("${file}: isn't in the map")
            else()
                fault("${file}: its line in the map isn't its first comment")
            endif()
        endforeach()
        string(REGEX MATCHALL "\n- `[^`\n]+`: " held_files "${held}")
        list(TRANSFORM held_files REPLACE "^\n- `(.*)`: $" "\\1")
        foreach(file IN LISTS held_files)
            if(NOT file IN_LIST files)
                fault("${file}: is in the map, but there's no such file")
            endif()
        endforeach()
        lines_of("${held}" held_lines)
        lines_of("${made}" made_lines)
        list(FILTER held_lines EXCLUDE REGEX "^(- `|$)")
        list(FILTER made_lines EXCLUDE REGEX "^(- `|$)")
        foreach(line IN LISTS held_lines)
            if(NOT line IN_LIST made_lines)
                unmark_line("${line}" line)
                fault("${map_name}: holds a line the files don't make: "
                    "${line}")
            endif()
        endforeach()
        foreach(line IN LISTS made_lines)
            if(NOT line IN_LIST held_lines)
                unmark_line("${line}" line)
                fault("${map_name}: lacks a line the files make: ${line}")
            endif()
        endforeach()
        if(NOT faults)
            fault("${map_name}: differs from the map the files make, only "
                "in the order or the spacing of its lines")
        endif()
    endif()
endif()

if(DEFINED EXPECT)
    file(STRINGS "${EXPECT}" expected)
    list(TRANSFORM expected REPLACE "\r$" "")
    list(SORT faults)
    list(SORT expected)
    if(NOT faults STREQUAL expected)
        list(JOIN faults "\n  " found)
        list(JOIN expected "\n  " wanted)
        message(FATAL_ERROR "The check found:\n  ${found}\n"
            "but it should have found:\n  ${wanted}")
    endif()
    list(LENGTH expected expected_count)
    message(STATUS "The check found all ${expected_count} faults it should, "
        "and no others, in ${count} files mapped")
elseif(faults)
    list(LENGTH faults fault_count)
    list(JOIN faults "\n  " found)
    set(noun "faults")
    if(fault_count EQUAL 1)
        set(noun "fault")
    endif()
    message(FATAL_ERROR "${fault_count} ${noun} in the map of the code:\n"
        "  ${found}\n"
        "Every file of code begins with a comment that says what it's for, "
        "and its part's README names it. The map, ${map_name}, is made from "
        "those first comments, never by hand, so give each file its first "
        "comment, then make the map again, from the game's folder, with\n"
        "  cmake -D TOP=. -D WRITE=ON -P tests/map.cmake")
else()
    message(STATUS "The map, ${map_name}, names all ${count} files of code, "
        "each by its first comment, and each part's README names its files")
endif()
