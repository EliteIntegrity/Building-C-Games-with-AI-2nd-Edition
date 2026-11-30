# The docs check's own tests, from Chapter 22: cases that each make a small
# tree, with every rule in docs/DOCS.md kept or with faults planted in it,
# run the docs check on it, and say what the check must report. CTest runs
# them as
#
#     cmake -DCHECK=<tests/CheckDocs.cmake> -DWORK=<a folder for the trees>
#         -P tests/DocsCheckTests.cmake
#
# CHECK is the check under test, so a check can be tried on these cases
# before it takes the real one's place. Each case's tree is made afresh in
# WORK, from the tree with every rule kept, in DocsCheckTree.cmake. A tree
# the check must pass must make it exit with 0 and say "The docs check
# passed". A tree with faults must make it exit with anything else, say
# "The docs check found N problem(s)", with N the number the case expects,
# and report each of them on a line of its own, in the words the case
# gives, with nothing else on that line but spaces.
cmake_minimum_required(VERSION 3.25)

foreach(needed CHECK WORK)
    if(NOT DEFINED ${needed})
        message(FATAL_ERROR "Say which check to test, and where it may make "
            "its trees: cmake -DCHECK=<tests/CheckDocs.cmake> "
            "-DWORK=<a folder> -P ${CMAKE_SCRIPT_MODE_FILE}")
    endif()
endforeach()
get_filename_component(CHECK "${CHECK}" ABSOLUTE)
get_filename_component(WORK "${WORK}" ABSOLUTE)

# The tree with every rule kept, made by good_tree(), and its map, GOOD_MAP
include("${CMAKE_CURRENT_LIST_DIR}/DocsCheckTree.cmake")

set(failures "")
set(caseCount 0)

# Starts the case NAME: makes the tree with every rule kept afresh, in
# WORK/NAME, and sets TREE to its folder
macro(start_case name)
    set(CASE "${name}")
    set(TREE "${WORK}/${name}")
    file(REMOVE_RECURSE "${TREE}")
    good_tree("${TREE}")
    math(EXPR caseCount "${caseCount} + 1")
endmacro()

# Writes TEXT as the file at PATH in the case's tree, in place of any that's
# there
function(put path text)
    file(WRITE "${TREE}/${path}" "${text}")
endfunction()

# Takes the file at PATH out of the case's tree
function(drop path)
    file(REMOVE "${TREE}/${path}")
endfunction()

# Sets the variable named by OUT to the text of the file at PATH in the
# case's tree, with Unix line endings
function(tree_text path out)
    file(READ "${TREE}/${path}" text)
    string(REPLACE "\r\n" "\n" text "${text}")
    set(${out} "${text}" PARENT_SCOPE)
endfunction()

# Records that the case failed, and why
function(fail why)
    set(failures "${failures}\n  ${CASE}: ${why}" PARENT_SCOPE)
endfunction()

# Runs the check on the case's tree, with any more words given, and sets
# code to the code it exits with and lines to what it prints, on stdout and
# stderr together, with "\n" before every line and after the last, and no
# spaces at a line's start or end
macro(run_check)
    execute_process(COMMAND "${CMAKE_COMMAND}" "-DROOT=${TREE}" ${ARGN}
        -P "${CHECK}"
        RESULT_VARIABLE code OUTPUT_VARIABLE lines ERROR_VARIABLE lines)
    string(REPLACE "\r\n" "\n" lines "\n${lines}\n")
    string(REGEX REPLACE "\n[ \t]+" "\n" lines "${lines}")
    string(REGEX REPLACE "[ \t]+\n" "\n" lines "${lines}")
endmacro()

# Runs the check on the case's tree, which it must pass
macro(expect_pass)
    run_check()
    if(NOT code EQUAL 0)
        fail("the check failed a tree that keeps every rule, exiting with \
${code}:${lines}")
    elseif(NOT lines MATCHES "The docs check passed")
        fail("the check passed, but didn't say \"The docs check passed\"")
    endif()
endmacro()

# Runs the check on the case's tree, which it must fail, reporting exactly
# the problems given, each on a line of its own
function(expect_problems)
    run_check()
    list(LENGTH ARGN count)
    if(code EQUAL 0)
        fail("the check passed a tree with ${count} problem(s) planted")
        set(failures "${failures}" PARENT_SCOPE)
        return()
    endif()
    string(FIND "${lines}" "The docs check found ${count} problem(s)" at)
    if(at EQUAL -1)
        fail("the check didn't say \"The docs check found ${count} \
problem(s)\":${lines}")
    endif()
    foreach(problem IN LISTS ARGN)
        string(FIND "${lines}" "\n${problem}\n" at)
        if(at EQUAL -1)
            fail("the check didn't report, on a line of its own: \
${problem}\nIt said:${lines}")
        endif()
    endforeach()
    set(failures "${failures}" PARENT_SCOPE)
endfunction()

# The tree with every rule kept, which the check must pass: what it reports
# from it is a mistake in the check, never in the tree
start_case(every_rule_kept)
expect_pass()

# Every source file opens with a comment, in src/ and tests/ and the top
# folder alike: a comment after a header's #pragma once doesn't count, and
# nor does one after a CMake script's first line. Files outside them, in
# out/ and third_party/, are never source files, as the tree with every
# rule kept shows
start_case(no_first_comment)
tree_text("src/alpha/Alpha.h" text)
string(REPLACE "#pragma once\n" "" text "${text}")
put("src/alpha/Alpha.h" "#pragma once\n${text}")
put("tests/CheckThing.cmake"
    "cmake_minimum_required(VERSION 3.25)\n# Checks a thing.\n")
expect_problems(
    "src/alpha/Alpha.h doesn't open with a comment"
    "tests/CheckThing.cmake doesn't open with a comment")

# A comment that's only its marker says nothing, so it's no first comment
start_case(empty_first_comment)
tree_text("tests/unit/UnitTests.cpp" text)
put("tests/unit/UnitTests.cpp" "//\n\n${text}")
expect_problems("tests/unit/UnitTests.cpp doesn't open with a comment")

# The map's line for a file must say the first sentence its comment says now
start_case(stale_map_line)
tree_text("src/beta/Beta.cpp" text)
string(REPLACE "The beta part's" "The second part's" text "${text}")
put("src/beta/Beta.cpp" "${text}")
expect_problems("docs/MAP.md's line for src/beta/Beta.cpp is stale")

# Every source file has its line in the map, the tests' among them
start_case(missing_map_line)
put("tests/unit/MoreTests.cpp" "// More of the unit tests.\nint more = 1;\n")
expect_problems("docs/MAP.md has no line for tests/unit/MoreTests.cpp")

# A line for a file that's gone
start_case(gone_map_line)
drop("tests/unit/UnitTests.cpp")
expect_problems("docs/MAP.md has a line for tests/unit/UnitTests.cpp, \
which is gone")

# A line for a file that's there, but isn't a source file
start_case(map_line_not_a_source)
tree_text("docs/MAP.md" text)
put("docs/MAP.md" "${text}- `data/enemies.json`: The enemies.\n")
expect_problems("docs/MAP.md has a line for data/enemies.json, which \
isn't a source file")

# Every line right, but not as the check writes the map: two lines swapped
start_case(map_not_as_written)
tree_text("docs/MAP.md" text)
string(REGEX MATCH "- `check\\.ps1`: [^\n]*\n" ps1 "${text}")
string(REPLACE "${ps1}" "" text "${text}")
put("docs/MAP.md" "${text}${ps1}")
expect_problems("docs/MAP.md isn't as the docs check writes it")

# The documents a fresh instance reads first must be there
start_case(missing_documents)
drop("docs/HANDOFF.md")
drop("docs/MAP.md")
expect_problems("docs/HANDOFF.md isn't there" "docs/MAP.md isn't there")

# AGENTS.md may have 200 lines and the handover 100, and no more
start_case(longest_documents)
tree_text("AGENTS.md" agents)
tree_text("docs/HANDOFF.md" handoff)
string(REGEX MATCHALL "\n" breaks "${agents}")
list(LENGTH breaks have)
foreach(n RANGE ${have} 199)
    string(APPEND agents "More of the standing orders.\n")
endforeach()
string(REGEX MATCHALL "\n" breaks "${handoff}")
list(LENGTH breaks have)
foreach(n RANGE ${have} 99)
    string(APPEND handoff "More of where things stand.\n")
endforeach()
put("AGENTS.md" "${agents}")
put("docs/HANDOFF.md" "${handoff}")
expect_pass()
put("AGENTS.md" "${agents}One line too many.\n")
put("docs/HANDOFF.md" "${handoff}One line too many.")
expect_problems("AGENTS.md has 201 lines, more than 200"
    "docs/HANDOFF.md has 101 lines, more than 100")

# Every part has its README, a part nested in another one too
start_case(missing_readme)
drop("src/beta/gamma/README.md")
expect_problems("src/beta/gamma has no README.md")

# A README has the four headings: here one is missing
start_case(readme_missing_heading)
tree_text("src/alpha/README.md" text)
string(REPLACE "## Where to Start Reading\n" "" text "${text}")
put("src/alpha/README.md" "${text}")
expect_problems("src/alpha/README.md has no heading \"Where to Start \
Reading\"")

# and no others, in their order
start_case(readme_other_heading)
tree_text("src/alpha/README.md" text)
string(REPLACE "## Its Files" "## Notes\n\nNone.\n\n## Its Files" text
    "${text}")
put("src/alpha/README.md" "${text}")
expect_problems("src/alpha/README.md has a heading \"Notes\", which isn't \
one of the four")

start_case(readme_headings_out_of_order)
tree_text("src/beta/README.md" text)
string(REPLACE "## What It Does" "## What It Was" text "${text}")
string(REPLACE "## What It May Use" "## What It Does" text "${text}")
string(REPLACE "## What It Was" "## What It May Use" text "${text}")
put("src/beta/README.md" "${text}")
expect_problems("src/beta/README.md's headings aren't in the order \
docs/DOCS.md gives")

# Its Files names every file in its part's folder, but the README itself
start_case(readme_missing_file)
tree_text("src/alpha/README.md" text)
string(REGEX REPLACE "\n- `Alpha\\.h`[^\n]*" "" text "${text}")
put("src/alpha/README.md" "${text}")
expect_problems("src/alpha/README.md doesn't list Alpha.h under \"Its \
Files\"")

# and nothing that isn't in it, though the project has it elsewhere
start_case(readme_lists_another_file)
tree_text("src/alpha/README.md" text)
put("src/alpha/README.md" "${text}- `Beta.cpp`: the beta part's.\n")
expect_problems("src/alpha/README.md lists Beta.cpp under \"Its Files\", \
which isn't in src/alpha")

# A name in code font must be one the project has. The tree with every rule
# kept shows what counts as one, and what isn't a name at all. Here, a word
# that's only in the documents, part of a longer name, a qualified name with
# a piece the code hasn't got, and a path that isn't there, which a README
# names as well
start_case(names_the_project_lacks)
tree_text("docs/HANDOFF.md" text)
string(REGEX MATCHALL "\n" breaks "${text}")
list(LENGTH breaks at)
math(EXPR at "${at} + 1")
math(EXPR next "${at} + 1")
string(APPEND text "Light the `Lantern`, a word only the documents have.\n"
    "Then `Alph`, `alpha::breakLamp()` and `src/alpha/Gone.h`.\n")
put("docs/HANDOFF.md" "${text}")
tree_text("src/beta/gamma/README.md" text)
string(REGEX MATCHALL "\n" breaks "${text}")
list(LENGTH breaks readmeAt)
math(EXPR readmeAt "${readmeAt} + 1")
put("src/beta/gamma/README.md" "${text}It once used `beta::Ghost`.\n")
set(lacks "is in code font, but the project has no such name")
expect_problems(
    "docs/HANDOFF.md, line ${at}: `Lantern` ${lacks}"
    "docs/HANDOFF.md, line ${next}: `Alph` ${lacks}"
    "docs/HANDOFF.md, line ${next}: `alpha::breakLamp()` ${lacks}"
    "docs/HANDOFF.md, line ${next}: `src/alpha/Gone.h` ${lacks}"
    "src/beta/gamma/README.md, line ${readmeAt}: `beta::Ghost` ${lacks}")

# A code span opens and closes on one line
start_case(code_span_not_closed)
tree_text("AGENTS.md" text)
string(REGEX MATCHALL "\n" breaks "${text}")
list(LENGTH breaks at)
math(EXPR at "${at} + 1")
put("AGENTS.md" "${text}Run `cmake --preset\nwindows-debug` first.\n")
math(EXPR next "${at} + 1")
expect_problems("AGENTS.md, line ${at}: a code span isn't closed on its \
line" "AGENTS.md, line ${next}: a code span isn't closed on its line")

# With WRITE on, the check writes the map from the first comments as they
# are now, which it then passes, and says nothing else of the tree
start_case(write_the_map)
tree_text("src/beta/Beta.cpp" text)
string(REPLACE "The beta part's" "The second part's" text "${text}")
put("src/beta/Beta.cpp" "${text}")
drop("tests/unit/UnitTests.cpp")
put("tests/unit/MoreTests.cpp" "// More of the unit tests.\nint more = 1;\n")
run_check(-DWRITE=ON)
string(REPLACE "The beta part's" "The second part's" map "${GOOD_MAP}")
string(REGEX REPLACE "- `tests/unit/UnitTests\\.cpp`: [^\n]*\n"
    "- `tests/unit/MoreTests.cpp`: More of the unit tests.\n" map "${map}")
if(NOT code EQUAL 0)
    fail("the check didn't write the map, exiting with ${code}:${lines}")
else()
    tree_text("docs/MAP.md" written)
    if(NOT written STREQUAL map)
        fail("the check wrote the map as\n${written}\nwhich should be\n\
${map}")
    endif()
    expect_pass()
endif()

# and it writes no map while a source file has no first comment, saying
# which, and leaves the map as it was
start_case(write_refused)
put("src/alpha/Alpha.cpp" "#include \"Alpha.h\"\n")
run_check(-DWRITE=ON)
tree_text("docs/MAP.md" written)
string(FIND "${lines}" "\nsrc/alpha/Alpha.cpp doesn't open with a comment\n"
    said)
if(code EQUAL 0)
    fail("the check wrote a map, though Alpha.cpp has no first comment")
elseif(said EQUAL -1)
    fail("the check didn't say which file has no first comment:${lines}")
elseif(NOT written STREQUAL GOOD_MAP)
    fail("the check changed the map, though it refused to write it")
endif()

if(failures)
    message(FATAL_ERROR "The docs check failed its own tests, in "
        "${CHECK}:${failures}")
endif()
message(STATUS "The docs check passed all ${caseCount} of its own tests")
