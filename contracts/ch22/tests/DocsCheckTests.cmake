# The docs check's own tests, part of the owner's contract, as docs/DOCS.md
# says. Each case makes a small project in a folder of its own, runs the
# check on it, and fails if the check's result isn't the case's. CTest runs
# each case as
#
#     cmake -DCASE=<case> -DCHECKER=<the check's script>
#         -DWORK=<a folder for it> -P tests/DocsCheckTests.cmake
#
# The cases:
#
#     map_made          the map of a small project, made exactly
#     map_stale         a map made before a file was added fails
#     map_no_comment    files with no first comment fail, each named
#     map_readmes       a part with no README, and a README short of a
#                       heading, fail
#     names_found       names that are all in the project pass
#     names_missing     names that aren't fail, each on a line of its own
#     names_skipped     what the names check leaves alone passes
cmake_minimum_required(VERSION 3.25)

foreach(needed IN ITEMS CASE CHECKER WORK)
    if(NOT DEFINED ${needed})
        message(FATAL_ERROR "Say ${needed}: cmake -DCASE=<case> "
            "-DCHECKER=<the check's script> -DWORK=<a folder> "
            "-P ${CMAKE_SCRIPT_MODE_FILE}")
    endif()
endforeach()

set(PROJECT "${WORK}/${CASE}")
file(REMOVE_RECURSE "${PROJECT}")
file(MAKE_DIRECTORY "${PROJECT}")

# Writes a file in the case's project, at a path from its folder
function(write path text)
    file(WRITE "${PROJECT}/${path}" "${text}")
endfunction()

# Runs the check on the case's project, and sets CODE to its exit code and
# SAID to all it printed. With UPDATE after the check's name, it makes the
# map
function(run_check check)
    set(update "")
    if("${ARGN}" STREQUAL "UPDATE")
        set(update "-DUPDATE=YES")
    endif()
    execute_process(COMMAND "${CMAKE_COMMAND}" "-DROOT=${PROJECT}"
            "-DCHECK=${check}" ${update} -P "${CHECKER}"
        RESULT_VARIABLE code OUTPUT_VARIABLE out ERROR_VARIABLE err)
    set(CODE "${code}" PARENT_SCOPE)
    set(SAID "${out}${err}" PARENT_SCOPE)
endfunction()

# Fails the case, saying why and what the check said
function(fail why)
    message(FATAL_ERROR "${CASE}: ${why}\nThe check said:\n${SAID}")
endfunction()

# Fails the case unless the check passed
function(expect_pass)
    if(NOT CODE EQUAL 0)
        fail("the check should have passed")
    endif()
endfunction()

# Fails the case unless the check failed
function(expect_fail)
    if(CODE EQUAL 0)
        fail("the check should have failed")
    endif()
endfunction()

# Fails the case unless the check said something this regex matches
function(expect_said pattern)
    if(NOT SAID MATCHES "${pattern}")
        fail("the check should have said something matching ${pattern}")
    endif()
endfunction()

# Fails the case unless the check named this many problems in documents,
# each as <file>:<line>:
function(expect_problems count)
    string(REGEX MATCHALL "[A-Za-z_/]+\\.md:[0-9]+:" found "${SAID}")
    list(LENGTH found named)
    if(NOT named EQUAL count)
        fail("the check should have named ${count} problems, not ${named}")
    endif()
endfunction()

# A part's README, with the four headings in order
set(README [=[
# A Part

## What It's For

Things.

## What Others Use

Its header.

## What It Uses

Nothing.

## How to Test It

Run the tests.
]=])

# The small project most cases start from: a part, src/demo, with a
# header that opens with its comment, one whose comment comes after its
# includes and namespace, and a .cpp file, and the tests, a part too
function(write_project)
    write("src/demo/README.md" "${README}")
    write("tests/README.md" "${README}")
    write("src/demo/Opened.h" [=[
// A header that opens with its comment
#pragma once
]=])
    write("src/demo/Thing.h" [=[
#pragma once
#include <string>    // std::string, for a thing's name

namespace demo
{

// A thing, for the tests
// of the map
struct Thing
{
    std::string name;
};

// The biggest a thing can be
constexpr int THING_SIZE = 3;

// Makes a thing
Thing makeThing();

}
]=])
    write("src/demo/Thing.cpp" [=[
// Making a thing
#include "Thing.h"

namespace demo
{

Thing makeThing()
{
    return Thing{"thing"};
}

}
]=])
    write("tests/ThingTests.cpp" [=[
//The thing's tests, with no space after the slashes
#include "demo/Thing.h"
]=])
endfunction()

# The map that write_project()'s project makes
set(MAP [=[
# The Map of the Code

Every source file in `src` and `tests`, and what it's for, from its first
comment. The docs check makes this file from the code, so it's never edited
by hand.

## src/demo

- `Opened.h`: A header that opens with its comment
- `Thing.cpp`: Making a thing
- `Thing.h`: A thing, for the tests of the map

## tests

- `ThingTests.cpp`: The thing's tests, with no space after the slashes
]=])

if(CASE STREQUAL "map_made")
    write_project()
    run_check(map UPDATE)
    expect_pass()
    file(READ "${PROJECT}/docs/MAP.md" made)
    if(NOT made STREQUAL MAP)
        fail("the map should have been exactly:\n${MAP}\nnot:\n${made}")
    endif()
    run_check(map)
    expect_pass()

elseif(CASE STREQUAL "map_stale")
    write_project()
    run_check(map UPDATE)
    expect_pass()
    write("src/demo/Later.cpp" "// Added after the map\n")
    run_check(map)
    expect_fail()
    expect_said("docs/MAP\\.md")

elseif(CASE STREQUAL "map_no_comment")
    write_project()
    write("src/demo/Bare.cpp" [=[
#include "Thing.h"

// Not the comment it opens with, so not its first comment
int bare = 0;
]=])
    write("src/demo/Bare.h" [=[
#pragma once

struct Bare
{
};
]=])
    run_check(map UPDATE)
    expect_fail()
    expect_said("src/demo/Bare\\.cpp")
    expect_said("src/demo/Bare\\.h")
    if(SAID MATCHES "src/demo/(Opened|Thing)")
        fail("the check named a file that has its first comment")
    endif()

elseif(CASE STREQUAL "map_readmes")
    write_project()
    file(REMOVE "${PROJECT}/tests/README.md")
    write("src/other/Other.cpp" "// Another part, with no README\n")
    string(REPLACE "## How to Test It" "## Testing" short "${README}")
    write("src/demo/README.md" "${short}")
    run_check(map UPDATE)
    expect_fail()
    expect_said("(^|\n)[ ]*src/other: ")
    expect_said("(^|\n)[ ]*tests: ")
    expect_said("src/demo/README\\.md: [^\n]*How to Test It")

elseif(CASE STREQUAL "names_found")
    write_project()
    write("src/demo/Args.cpp" [=[
// Reading the command line
#include <string>

const std::string DEMO_OPTION = "--demo";
]=])
    write("data/things.json" "{\"when\": {\"light_is\": 3}}\n")
    write("third_party/lib/include/lib.h" "int LIB_Init(void);\n")
    write("CMakeLists.txt" "add_executable(demo_game src/demo/Thing.cpp)\n")
    write("CheckAll.ps1" "Write-Host \"PASSED\"\n")
    write("docs/DOCS.md" [=[
# The Docs

## Names From Outside the Project

| Name | Where it's from |
|---|---|
| `PrintWindow` | Windows |
]=])
    write("docs/ARCHITECTURE.md" [=[
# Architecture

The demo part is `src/demo`, with its notes in `src/demo/README.md`.
]=])
    write("docs/HANDOFF.md" [=[
# Handoff

Start with `makeThing()`, in `Thing.h`.
]=])
    write("src/demo/README.md" "${README}
The thing is in `Thing.h`, and the handover is `../../docs/HANDOFF.md`.
")
    write("AGENTS.md" [=[
# Standing Orders

The thing is `demo::Thing`, made by `makeThing()`, no bigger than
`THING_SIZE`, in `src/demo/Thing.h` and `Thing.cpp`, with tests in
`tests/ThingTests.cpp` and the folder `src/demo/`. The data says
`light_is`, the game takes `--demo`, the library starts with
`LIB_Init()`, and the program is `demo_game`. The handover is
`docs/HANDOFF.md`, and each part's own notes are its `README.md`.
The part is also `demo/Thing.h`, from `src`. The one command ends in
`PASSED`, and a picture of the window is printed with `PrintWindow`.
]=])
    run_check(names)
    expect_pass()

elseif(CASE STREQUAL "names_missing")
    write_project()
    write("src/demo/Spots.h" [=[
// Where things are, by their kind
#pragma once

namespace demo
{

// The kinds of spot there are
enum class SpotKind
{
    Here,
};

}
]=])
    write("AGENTS.md" [=[
# Standing Orders

`Gone.h` was here.
So was `src/demo/Missing.cpp`.
The game took `--nothing`.
It called `vanished()`.
Each place was a `Spot`.
But `demo::Thing` is still here.
]=])
    write("docs/HANDOFF.md" [=[
# Handoff

Look for `demo::Absent` first.
]=])
    run_check(names)
    expect_fail()
    expect_said("AGENTS\\.md:3: [^\n]*`Gone\\.h`")
    expect_said("AGENTS\\.md:4: [^\n]*`src/demo/Missing\\.cpp`")
    expect_said("AGENTS\\.md:5: [^\n]*`--nothing`")
    expect_said("AGENTS\\.md:6: [^\n]*`vanished\\(\\)`")
    expect_said("AGENTS\\.md:7: [^\n]*`Spot`")
    expect_said("docs/HANDOFF\\.md:3: [^\n]*`demo::Absent`")
    expect_problems(6)

elseif(CASE STREQUAL "names_skipped")
    write_project()
    write("docs/DECISIONS.md" [=[
# Decisions

`Gone.h` was decided against, and `vanished()` went with it.
]=])
    write("AGENTS.md" [=[
# Standing Orders

Saves go in `saves/<seed>.txt`, and pictures in `art/*.png`.
Each has a `kind` and a `light`, and `Ctrl+Z` takes one back.
The program is `Wickdown.exe`, and a seed is `0x2545F491u`.
Build with `cmake --preset windows-debug`.
The settings are in `saves\settings.txt`, and the compiler takes `/W4`.

```
`Gone.h` and `vanished()`
```
]=])
    run_check(names)
    expect_pass()

else()
    message(FATAL_ERROR "There's no case called ${CASE}")
endif()
