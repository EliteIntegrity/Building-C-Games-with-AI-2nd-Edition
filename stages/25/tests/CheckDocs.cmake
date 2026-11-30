# The docs check, from Chapter 22. It holds the project's documents to the
# rules in docs/DOCS.md, and the map of the code, docs/MAP.md, to the code.
# CTest runs it on the project as
#
#     cmake -DROOT=<the project folder> -P tests/CheckDocs.cmake
#
# and its own tests, in DocsCheckTests.cmake, run it on trees of their own.
# It checks that every source file opens with a comment that says what it's
# for; that the map has a line for each, with that comment's first
# sentence, and is exactly as this check writes it; that every part, a
# folder in src/ with a source file of its own, has a README with the four
# headings, the last listing every file in its folder; that every name in
# code font in a document is one the project has; and that AGENTS.md, the
# handover and the map are there, the first two within their lengths. It
# reports each problem in the words docs/DOCS.md gives. With -DWRITE=ON, it
# writes the map instead, and checks nothing else.
cmake_minimum_required(VERSION 3.25)

if(NOT DEFINED ROOT)
    message(FATAL_ERROR "Say which folder to check: "
        "cmake -DROOT=<the project folder> -P ${CMAKE_SCRIPT_MODE_FILE}")
endif()
get_filename_component(ROOT "${ROOT}" ABSOLUTE)

# The source files: each CMakeLists.txt, and every file with one of these
# endings, as the length check has them, but not CMakePresets.json, which
# can't hold a comment
set(SOURCE_ENDINGS "h|hpp|c|cc|cpp|cxx|inl|ipp|cmake|ps1")
set(SOURCE_FILE "(^|/)(CMakeLists\\.txt|[^/]+\\.(${SOURCE_ENDINGS}))$")
set(CPP_FILE "\\.(h|hpp|c|cc|cpp|cxx|inl|ipp)$")

# A README's four headings, in their order
set(HEADINGS "What It Does" "What It May Use" "Where to Start Reading"
    "Its Files")

# The documents that must be there, with the most lines each may have, or
# none for the map
set(MUST_BE_THERE "AGENTS.md" "docs/HANDOFF.md" "docs/MAP.md")
set(MOST_LINES_AGENTS.md 200)
set(MOST_LINES_docs/HANDOFF.md 100)

# What the map holds before its lines
string(CONCAT MAP_START "# The Map of the Code\n\n"
    "Each source file, with the first sentence of the comment it opens "
    "with.\nThe docs check writes this file, so it's never edited by "
    "hand.\n\n")

# Stand-ins for the four characters a CMake list can't hold as they are, so
# that any line of text can be one item of a list
string(ASCII 1 SEMICOLON_STAND_IN)
string(ASCII 2 OPEN_STAND_IN)
string(ASCII 3 CLOSE_STAND_IN)
string(ASCII 4 BACKSLASH_STAND_IN)

# Records a problem the check found, its words given in pieces that are put
# together, whatever scope it's found in
function(report)
    set(problem "")
    math(EXPR last "${ARGC} - 1")
    foreach(piece RANGE ${last})
        string(APPEND problem "${ARGV${piece}}")
    endforeach()
    set_property(GLOBAL APPEND_STRING PROPERTY DOCS_PROBLEMS "${problem}\n")
endfunction()

# Sets the variable named by OUT to the text of the file at PATH, from the
# project folder, with Unix line endings
function(read_text path out)
    file(READ "${ROOT}/${path}" text)
    string(REPLACE "\r\n" "\n" text "${text}")
    set(${out} "${text}" PARENT_SCOPE)
endfunction()

# Sets the variable named by OUT to the lines of the file at PATH, as a
# list with one item for each line, blank ones too, and with each character
# a list can't hold in place by its stand-in
function(lines_of path out)
    read_text("${path}" text)
    string(REPLACE ";" "${SEMICOLON_STAND_IN}" text "${text}")
    string(REPLACE "[" "${OPEN_STAND_IN}" text "${text}")
    string(REPLACE "]" "${CLOSE_STAND_IN}" text "${text}")
    string(REPLACE "\\" "${BACKSLASH_STAND_IN}" text "${text}")
    string(REGEX REPLACE "\n$" "" text "${text}")
    string(REPLACE "\n" ";" text "${text}")
    set(${out} "${text}" PARENT_SCOPE)
endfunction()

# Sets the variable named by OUT to TEXT, a line from lines_of(), with its
# characters back in place of their stand-ins
function(restore text out)
    string(REPLACE "${SEMICOLON_STAND_IN}" ";" text "${text}")
    string(REPLACE "${OPEN_STAND_IN}" "[" text "${text}")
    string(REPLACE "${CLOSE_STAND_IN}" "]" text "${text}")
    string(REPLACE "${BACKSLASH_STAND_IN}" "\\" text "${text}")
    set(${out} "${text}" PARENT_SCOPE)
endfunction()

# Sets the variable named by OUT to the first sentence of the comment that
# the source file at PATH opens with, or to nothing if it opens with none
function(first_sentence path out)
    read_text("${path}" text)
    if(path MATCHES "${CPP_FILE}")
        set(mark "//")
    else()
        set(mark "#")
    endif()

    # The comment is its lines, each without its mark and the spaces
    # around its words, joined with a space, leaving out the empty ones
    string(REGEX MATCH "^(${mark}[^\n]*\n)+" comment "${text}\n")
    string(REPLACE "\n${mark}" "\n" comment "\n${comment}")
    string(REGEX REPLACE "[ \t\r]*\n[ \t\r]*" "\n" comment "${comment}")
    string(REGEX REPLACE "\n+" " " comment "${comment}")
    string(STRIP "${comment}" comment)

    # The first sentence ends at the first full stop followed by a space
    string(FIND "${comment}" ". " stop)
    if(NOT stop EQUAL -1)
        math(EXPR stop "${stop} + 1")
        string(SUBSTRING "${comment}" 0 ${stop} comment)
    endif()
    set(${out} "${comment}" PARENT_SCOPE)
endfunction()

# Reports the problems the check found, if it found any, and fails, or else
# says what it did, in words given in pieces that are put together
function(finish)
    set(said "")
    math(EXPR last "${ARGC} - 1")
    foreach(piece RANGE ${last})
        string(APPEND said "${ARGV${piece}}")
    endforeach()
    get_property(found GLOBAL PROPERTY DOCS_PROBLEMS)
    if(found)
        string(REGEX MATCHALL "\n" each "${found}")
        list(LENGTH each count)
        string(REGEX REPLACE "\n$" "" found "${found}")
        string(REPLACE "\n" "\n  " found "${found}")
        message(FATAL_ERROR "The docs check found ${count} problem(s):\n"
            "  ${found}")
    endif()
    message(STATUS "${said}")
endfunction()

# The source files, in the order of their paths, byte by byte, and the
# first sentence of each one's first comment, in first_<its path's MD5>
file(GLOB top RELATIVE "${ROOT}" LIST_DIRECTORIES false "${ROOT}/*")
file(GLOB_RECURSE below RELATIVE "${ROOT}" LIST_DIRECTORIES false
    "${ROOT}/src/*" "${ROOT}/tests/*")
set(sources ${top} ${below})
list(FILTER sources INCLUDE REGEX "${SOURCE_FILE}")
list(SORT sources)

set(uncommented "")
set(map "${MAP_START}")
foreach(file IN LISTS sources)
    first_sentence("${file}" sentence)
    string(MD5 key "${file}")
    set(first_${key} "${sentence}")
    if(sentence STREQUAL "")
        list(APPEND uncommented "${file}")
        report("${file} doesn't open with a comment")
    else()
        string(APPEND map "- `${file}`: ${sentence}\n")
    endif()
endforeach()
list(LENGTH sources sourceCount)

# With WRITE on, it writes the map, unless a source file has no first
# comment, and checks nothing else
if(WRITE)
    if(NOT uncommented)
        file(WRITE "${ROOT}/docs/MAP.md" "${map}")
    endif()
    finish("The docs check wrote docs/MAP.md, with a line for each of the "
        "${sourceCount} source files")
    return()
endif()

# The map: a line for each source file with a first comment, saying its
# first sentence, and no line for anything else. A map that isn't there is
# reported with the other documents that must be, at the end
if(EXISTS "${ROOT}/docs/MAP.md")
    set(mapProblems FALSE)
    set(mapped "")
    lines_of("docs/MAP.md" lines)
    foreach(line IN LISTS lines)
        restore("${line}" line)
        if(NOT line MATCHES "^- `([^`]+)`: (.*)$")
            continue()
        endif()
        set(file "${CMAKE_MATCH_1}")
        set(said "${CMAKE_MATCH_2}")
        string(MD5 key "${file}")
        list(APPEND mapped "${file}")
        if(NOT EXISTS "${ROOT}/${file}")
            report("docs/MAP.md has a line for ${file}, which is gone")
            set(mapProblems TRUE)
        elseif(NOT file IN_LIST sources)
            report("docs/MAP.md has a line for ${file}, which isn't a "
                "source file")
            set(mapProblems TRUE)
        elseif(NOT first_${key} STREQUAL ""
                AND NOT said STREQUAL "${first_${key}}")
            report("docs/MAP.md's line for ${file} is stale")
            set(mapProblems TRUE)
        endif()
    endforeach()
    foreach(file IN LISTS sources)
        string(MD5 key "${file}")
        if(NOT first_${key} STREQUAL "" AND NOT file IN_LIST mapped)
            report("docs/MAP.md has no line for ${file}")
            set(mapProblems TRUE)
        endif()
    endforeach()
    read_text("docs/MAP.md" written)
    if(NOT mapProblems AND NOT uncommented
            AND NOT written STREQUAL map)
        report("docs/MAP.md isn't as the docs check writes it")
    endif()
endif()

# Checks the README of the part in the folder PART: that it has the four
# headings, each once, in order, and no others, and that the last lists
# every file in the part's folder and nothing else
function(check_readme part)
    set(readme "${part}/README.md")
    set(headings "")
    set(listed "")
    set(under "")
    lines_of("${readme}" lines)
    foreach(line IN LISTS lines)
        if(line MATCHES "^## (.*)$")
            string(STRIP "${CMAKE_MATCH_1}" under)
            list(APPEND headings "${under}")
        elseif(under STREQUAL "Its Files"
                AND line MATCHES "^[-*+] +`([^`]+)`")
            list(APPEND listed "${CMAKE_MATCH_1}")
        endif()
    endforeach()

    set(fourOnly TRUE)
    foreach(heading IN LISTS HEADINGS)
        if(NOT heading IN_LIST headings)
            report("${readme} has no heading \"${heading}\"")
            set(fourOnly FALSE)
        endif()
    endforeach()
    foreach(heading IN LISTS headings)
        if(NOT heading IN_LIST HEADINGS)
            restore("${heading}" heading)
            report("${readme} has a heading \"${heading}\", which isn't "
                "one of the four")
            set(fourOnly FALSE)
        endif()
    endforeach()
    if(fourOnly AND NOT "${headings}" STREQUAL "${HEADINGS}")
        report("${readme}'s headings aren't in the order docs/DOCS.md "
            "gives")
    endif()

    if(NOT "Its Files" IN_LIST headings)
        return()
    endif()
    file(GLOB present RELATIVE "${ROOT}/${part}" LIST_DIRECTORIES false
        "${ROOT}/${part}/*")
    list(REMOVE_ITEM present "README.md")
    foreach(name IN LISTS present)
        if(NOT name IN_LIST listed)
            report("${readme} doesn't list ${name} under \"Its Files\"")
        endif()
    endforeach()
    foreach(name IN LISTS listed)
        if(NOT name IN_LIST present)
            restore("${name}" name)
            report("${readme} lists ${name} under \"Its Files\", which "
                "isn't in ${part}")
        endif()
    endforeach()
endfunction()

# The parts: every folder in src/, at any depth, with a source file of its
# own, each of which has its README
set(parts "")
foreach(file IN LISTS sources)
    get_filename_component(folder "${file}" DIRECTORY)
    if(folder MATCHES "^src/")
        list(APPEND parts "${folder}")
    endif()
endforeach()
list(REMOVE_DUPLICATES parts)
foreach(part IN LISTS parts)
    if(EXISTS "${ROOT}/${part}/README.md")
        check_readme("${part}")
    else()
        report("${part} has no README.md")
    endif()
endforeach()
list(LENGTH parts partCount)

# Every path in the project, each file and folder but out/ and .git, from
# the project folder, each on a line of its own, with one before the first
file(GLOB entries RELATIVE "${ROOT}" LIST_DIRECTORIES true "${ROOT}/*")
list(FILTER entries EXCLUDE REGEX "^(out|\\.git)$")
set(paths "\n")
foreach(entry IN LISTS entries)
    string(APPEND paths "${entry}\n")
    if(IS_DIRECTORY "${ROOT}/${entry}")
        file(GLOB_RECURSE inside RELATIVE "${ROOT}" LIST_DIRECTORIES true
            "${ROOT}/${entry}/*")
        list(JOIN inside "\n" inside)
        if(NOT inside STREQUAL "")
            string(APPEND paths "${inside}\n")
        endif()
    endif()
endforeach()

# The code: the text of every source file and data file, and every word it
# has, each on a line of its own, with one before the first
file(GLOB_RECURSE data RELATIVE "${ROOT}" LIST_DIRECTORIES false
    "${ROOT}/data/*.json")
set(code "")
set(words "")
foreach(file IN LISTS sources data ITEMS "CMakePresets.json")
    if(EXISTS "${ROOT}/${file}")
        file(READ "${ROOT}/${file}" text)
        string(APPEND code "${text}\n")
        string(REGEX MATCHALL "[A-Za-z0-9_]+" found "${text}")
        list(REMOVE_DUPLICATES found)
        list(APPEND words ${found})
    endif()
endforeach()
list(REMOVE_DUPLICATES words)
list(JOIN words "\n" words)
set(words "\n${words}\n")

# Sets the variable named by OUT to whether the project has NAME, a name in
# code font with any () left out, as docs/DOCS.md says, or to TRUE if it's
# in the build folder, out/, which a build makes and isn't checked
function(project_has name out)
    string(REPLACE "\\" "/" path "${name}")
    if(path MATCHES "/")
        string(REGEX REPLACE "^\\./" "" path "${path}")
        string(REGEX REPLACE "/$" "" path "${path}")
        if(path STREQUAL "out" OR path MATCHES "^out/")
            set(${out} TRUE PARENT_SCOPE)
            return()
        endif()
    endif()

    # A path, or a file's or folder's name, that the project has, or the
    # end of one at a slash
    string(FIND "${paths}" "\n${path}\n" whole)
    string(FIND "${paths}" "/${path}\n" end)
    if(NOT whole EQUAL -1 OR NOT end EQUAL -1)
        set(${out} TRUE PARENT_SCOPE)
        return()
    endif()

    # A word the code has, or a qualified name whose pieces all are
    if(name MATCHES "^[A-Za-z0-9_:]+$" AND NOT name MATCHES "^:|:$")
        string(REPLACE ":" ";" pieces "${name}")
        list(REMOVE_ITEM pieces "")
        set(${out} TRUE PARENT_SCOPE)
        foreach(piece IN LISTS pieces)
            string(FIND "${words}" "\n${piece}\n" at)
            if(at EQUAL -1)
                set(${out} FALSE PARENT_SCOPE)
            endif()
        endforeach()
        return()
    endif()

    # Anything else the code holds as written, standing on its own
    set(${out} FALSE PARENT_SCOPE)
    string(FIND "${code}" "${name}" at)
    if(NOT at EQUAL -1)
        string(REPLACE "\\" "\\\\" pattern "${name}")
        string(REPLACE "." "\\." pattern "${pattern}")
        string(REPLACE "+" "\\+" pattern "${pattern}")
        set(alone "[^A-Za-z0-9_]")
        if(code MATCHES "(^|${alone})${pattern}(${alone}|$)")
            set(${out} TRUE PARENT_SCOPE)
        endif()
    endif()
endfunction()

# Checks every name in code font in the document at PATH, outside its
# fenced code blocks, and that each code span closes on its line
function(check_names path)
    set(number 0)
    set(fenced FALSE)
    lines_of("${path}" lines)
    foreach(line IN LISTS lines)
        math(EXPR number "${number} + 1")
        if(line MATCHES "^[ \t]*```")
            if(fenced)
                set(fenced FALSE)
            else()
                set(fenced TRUE)
            endif()
            continue()
        elseif(fenced)
            continue()
        endif()

        string(REGEX MATCHALL "`" ticks "${line}")
        list(LENGTH ticks tickCount)
        math(EXPR open "${tickCount} % 2")
        if(open)
            report("${path}, line ${number}: a code span isn't closed on "
                "its line")
        endif()

        # A name is made only of letters, digits, _ . : / \ + and -, and
        # perhaps (), but never starts with a digit, as a number does
        string(REGEX MATCHALL "`[^`]*`" spans "${line}")
        foreach(span IN LISTS spans)
            string(REGEX REPLACE "^`|`$" "" span "${span}")
            restore("${span}" written)
            string(REGEX REPLACE "\\(\\)$" "" name "${written}")
            string(REPLACE "\\" "/" plain "${name}")
            if(NOT plain MATCHES "^[A-Za-z_.:/+-][A-Za-z0-9_.:/+-]*$")
                continue()
            endif()
            project_has("${name}" has)
            if(NOT has)
                report("${path}, line ${number}: `${written}` is in code "
                    "font, but the project has no such name")
            endif()
        endforeach()
    endforeach()
endfunction()

# The documents: every Markdown file in the project folder and directly in
# docs/, but the map, and every README in src/
file(GLOB documents RELATIVE "${ROOT}" LIST_DIRECTORIES false
    "${ROOT}/*.md" "${ROOT}/docs/*.md")
list(REMOVE_ITEM documents "docs/MAP.md")
file(GLOB_RECURSE readmes RELATIVE "${ROOT}" LIST_DIRECTORIES false
    "${ROOT}/src/*.md")
list(FILTER readmes INCLUDE REGEX "(^|/)README\\.md$")
list(APPEND documents ${readmes})
list(SORT documents)
foreach(document IN LISTS documents)
    check_names("${document}")
endforeach()
list(LENGTH documents documentCount)

# The documents a fresh instance reads first are there, within their lengths
foreach(document IN LISTS MUST_BE_THERE)
    if(NOT EXISTS "${ROOT}/${document}")
        report("${document} isn't there")
    elseif(DEFINED MOST_LINES_${document})
        read_text("${document}" text)
        string(REGEX MATCHALL "\n" breaks "${text}")
        list(LENGTH breaks count)
        if(NOT text STREQUAL "" AND NOT text MATCHES "\n$")
            math(EXPR count "${count} + 1")
        endif()
        if(count GREATER MOST_LINES_${document})
            report("${document} has ${count} lines, more than "
                "${MOST_LINES_${document}}")
        endif()
    endif()
endforeach()

finish("The docs check passed: ${sourceCount} source files, each with "
    "its first comment and its line in docs/MAP.md; ${partCount} parts, "
    "each with its README; and ${documentCount} documents, every name in "
    "code font in them one the project has")
