# The tree with every rule in docs/DOCS.md kept, from Chapter 22, which the
# docs check's own tests, in DocsCheckTests.cmake, make afresh for each case
# and plant their faults in. It has source files in src/, tests/ and the
# top folder; three parts, one inside another, each with its README; data;
# the documents; and files the rules don't reach, in out/, third_party/ and
# docs/reviews/. Its documents name, in code font, every kind of name the
# project has, and things that aren't names at all, which the check mustn't
# report. GOOD_MAP is its map, as the check must write it.

# Writes TEXT as the file at PATH in the tree at ROOT
function(tree_file root path text)
    file(WRITE "${root}/${path}" "${text}")
endfunction()

# Makes the tree with every rule kept in the folder ROOT
function(good_tree root)
    tree_file("${root}" "CMakeLists.txt" [=[
# Builds the tree that the docs check's tests check. Nothing builds it.
cmake_minimum_required(VERSION 3.25)
add_compile_options(/W4)
]=])
    tree_file("${root}" "check.ps1" [=[
# Runs every check: here, it only says so.
Write-Host "check.ps1 passed"
]=])
    tree_file("${root}" "src/alpha/Alpha.h" [=[
// The alpha part's front, which Alpha.cpp carries out. It holds the lamp.
#pragma once

namespace alpha
{
// A lamp, and how much Light it gives
struct Lamp
{
    int light = 10;
};

// Makes a lamp at full Light
Lamp makeLamp();
}
]=])
    tree_file("${root}" "src/alpha/Alpha.cpp" [=[
// What the alpha part's front
// says it does
#include "Alpha.h"

namespace alpha
{
// Makes a lamp at full Light
Lamp makeLamp()
{
    return Lamp{};
}
}
]=])
    tree_file("${root}" "src/alpha/CMakeLists.txt" [=[
# The alpha part: a library of its own.
#
# It's the lamp, and no more.
add_library(alpha Alpha.cpp)
]=])
    tree_file("${root}" "src/alpha/README.md" [=[
# src/alpha

## What It Does

It makes the lamp, `alpha::Lamp`, with `alpha::makeLamp()`, at the full
`light` of 10.

## What It May Use

Nothing but the standard library. It's built with `/W4`, as every part is.

## Where to Start Reading

Start with `Alpha.h`, then `src/alpha/Alpha.cpp`. The beta part, in
`src/beta/`, is in `beta/Beta.cpp`, and the check is `.\check.ps1`.

## Its Files

- `Alpha.cpp`: the lamp, made.
- `Alpha.h`: the alpha part's front.
- `CMakeLists.txt`: the alpha part's library.
]=])
    tree_file("${root}" "src/beta/Beta.cpp" [=[
// The beta part's file, with its cue. It reads no files.
#include <string>

namespace beta
{
// The cue it plays, and the cave it shows
const std::string CUE = "ui.click";
const std::string CAVE = "caves/upper";
}
]=])
    tree_file("${root}" "src/beta/README.md" [=[
# src/beta

## What It Does

It plays `ui.click`, as `beta::CUE`, and shows the cave `caves/upper`,
names its code holds as written, though no file has them.

## What It May Use

`alpha`, and the enemies in `data/enemies.json`, such as `pale_crawler`.

## Where to Start Reading

`Beta.cpp`, then the part inside it, `gamma`, whose files are in its own
README. Commands, such as `cmake --preset windows-debug`, and patterns, such
as `enemies/<id>` and `tests/*.cmake`, aren't names. Nor are numbers, such
as `0.5`, or anything a build makes in `out/build/windows-debug/`.

## Its Files

- `Beta.cpp`: the beta part's file.
]=])
    tree_file("${root}" "src/beta/gamma/Gamma.cpp" [=[
// The gamma part, inside the beta part.
namespace beta::gamma
{
// How deep it is, in steps
const int DEPTH = 2;
}
]=])
    tree_file("${root}" "src/beta/gamma/README.md" [=[
# src/beta/gamma

## What It Does

It says how deep it is, `beta::gamma::DEPTH`, in `steps`, a word only a
comment has.

## What It May Use

Nothing.

## Where to Start Reading

`Gamma.cpp`.

## Its Files

- `Gamma.cpp`: how deep it is.
]=])
    tree_file("${root}" "tests/CMakeLists.txt" [=[
# The tests of the tree, which nothing runs.
add_test(NAME unit COMMAND unit)
]=])
    tree_file("${root}" "tests/CheckThing.cmake" [=[
# Checks a thing, as the tests of the tree do.
cmake_minimum_required(VERSION 3.25)
]=])
    tree_file("${root}" "tests/unit/UnitTests.cpp" [=[
// The unit tests of the alpha part.
int unit = 1;
]=])
    tree_file("${root}" "data/enemies.json" [=[
[{ "id": "pale_crawler", "name": "Pale Crawler" }]
]=])
    tree_file("${root}" "AGENTS.md" [=[
# Standing Orders

These are the rules for the tree. Read the handover first, then the part
you're working on, starting with its README, such as `src/alpha/README.md`.

- Every source file opens with a comment, as `Alpha.h` does.
- Run `.\check.ps1` before you say a job is done.

```text
NoSuchThing, `NoSuchThing`, and a fenced block's words aren't checked.
```
]=])
    tree_file("${root}" "docs/HANDOFF.md" [=[
# Handover

## Where Things Stand

The lamp is made, in `src/alpha`, and `beta::CUE` plays `ui.click`.

## What's Next

Nothing.
]=])
    tree_file("${root}" "docs/reviews/old.md" [=[
# An Old Review

It names `rules::enemyName()`, as it was then, and isn't checked.
]=])
    tree_file("${root}" "out/build/Stray.cpp" "int stray = 1;\n")
    tree_file("${root}" "third_party/lib/lib.h" "#pragma once\n")
    tree_file("${root}" "docs/MAP.md" "${GOOD_MAP}")
endfunction()

set(GOOD_MAP [=[
# The Map of the Code

Each source file, with the first sentence of the comment it opens with.
The docs check writes this file, so it's never edited by hand.

- `CMakeLists.txt`: Builds the tree that the docs check's tests check.
- `check.ps1`: Runs every check: here, it only says so.
- `src/alpha/Alpha.cpp`: What the alpha part's front says it does
- `src/alpha/Alpha.h`: The alpha part's front, which Alpha.cpp carries out.
- `src/alpha/CMakeLists.txt`: The alpha part: a library of its own.
- `src/beta/Beta.cpp`: The beta part's file, with its cue.
- `src/beta/gamma/Gamma.cpp`: The gamma part, inside the beta part.
- `tests/CMakeLists.txt`: The tests of the tree, which nothing runs.
- `tests/CheckThing.cmake`: Checks a thing, as the tests of the tree do.
- `tests/unit/UnitTests.cpp`: The unit tests of the alpha part.
]=])
