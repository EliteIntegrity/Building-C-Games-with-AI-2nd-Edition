# The Docs

The game's documents, and the two checks that keep them true to the code. It's the owner's contract.

## The Documents

| Document | What it's for | Who keeps it |
|---|---|---|
| `AGENTS.md` | The standing orders: the rules, the commands and the table of includes, and where to read more | the owner, from what builders report |
| `CLAUDE.md` | Points Claude at `AGENTS.md` | the owner |
| `docs/HANDOFF.md` | A fresh instance's first read: where the game stands, what's under way and what to watch for | every session, as it ends |
| `docs/MAP.md` | Every source file and what it's for | the docs check, never by hand |
| `docs/ARCHITECTURE.md` | The parts, what each may use and where they meet | the owner |
| `docs/DECISIONS.md` | What was decided and why, in the order it was | the owner |
| `docs/DESIGN.md`, `docs/DATA.md`, `docs/ART.md` and `docs/DOCS.md` | The game's design, its data files, its pictures and its documents | the owner |
| A `README.md` in each part | How to work in that part | the builders who work there |

## A Part's README

Each folder directly in `src` is a part, and so is `tests`. Each part has a `README.md` with these four headings, in this order:

- `## What It's For`
- `## What Others Use`, for its headers that other parts may include
- `## What It Uses`, for the parts and libraries it may include
- `## How to Test It`

## The Map

The map, `docs/MAP.md`, lists every `.cpp` and `.h` file in `src` and `tests`, and what each is for. The docs check makes it from the code.

Each source file says what it's for in its first comment. That's the comment the file opens with. A header that doesn't open with one uses the first comment after its `#pragma once` and `#include` lines, on lines of its own. An `#include` line's own comment may go on to the lines under it, indented, and those lines are still that comment. A `.cpp` file must open with one. The map takes the comment's lines without their `//` and the one space after it, joined by single spaces.

The map has a section for each folder that holds source files, in the byte order of the folders' paths. Each section has a line for each of its files, in the byte order of their names. It's exactly this, with one empty line after each heading and between sections, and one line ending at its end:

```
# The Map of the Code

Every source file in `src` and `tests`, and what it's for, from its first
comment. The docs check makes this file from the code, so it's never edited
by hand.

## src/content

- `Effects.cpp`: what the first comment of src/content/Effects.cpp says
```

## The Docs Check

The docs check is `tests/CheckDocs.cmake`. It's run as

```
cmake -DROOT=<the project folder> -DCHECK=<map or names> -P tests/CheckDocs.cmake
```

with `-DUPDATE=YES` to make the map. It prints each problem once, on a line of its own that starts with the file it's in. A problem on a line of a document is `<file>:<line>: <what's wrong>`, and one with a whole file or folder is `<file or folder>: <what's wrong>`. It fails if there's any problem.

- **The map check** fails when a source file has no first comment, or a part has no `README.md`, or a README lacks any of the four headings in order. It also fails when `docs/MAP.md` isn't exactly the map the code makes, and says how to make it again. With `-DUPDATE=YES`, it writes the map first.
- **The names check** reads `AGENTS.md`, `docs/HANDOFF.md`, `docs/ARCHITECTURE.md` and the parts' READMEs. In each, it looks at every piece of code font, written `like this`, outside blocks of code. It checks three kinds of name:
  - **A file or a folder** is a name with a `/` in it, or one ending in `.cpp`, `.h`, `.md`, `.cmake`, `.json`, `.txt`, `.ps1` or `.png`. It must be in the project, as a path from the project's folder, from `src` or from the document's own folder. Its capitals must match the file's, since only Windows ignores them. A name with no `/` may also be a file anywhere in `src`, `tests`, `data`, `docs` or `assets`. A name with a `<` or a `*` in it is a pattern, and isn't checked. Nor is one with a `\` in it, which is a path on the player's computer, or one that starts with `/`, which is an option for another program.
  - **An option** is a name that starts with `--`. It must be somewhere in `src`.
  - **A name in the code** starts with a letter or an `_`, and is made of letters, digits and `_`, perhaps joined by `::` and perhaps ending in `()`. It's checked only if it has a capital letter, an `_`, a `::` or a `()` in it, so a plain word such as `kind` isn't. Its last part must be in the code exactly as it's written, as a whole word. The code here is every text file in `src`, `tests`, `data` and `third_party` apart from Markdown files, so a README can't vouch for its own names. It's also the CMake files and the PowerShell scripts in the project's folder.

  A name from outside the project that the docs need, such as a Windows function, is listed under Names From Outside the Project. The names check takes those as found. The decisions aren't read, since a dated log names what was there when it was written. The design, the data's format and the pictures are about the game, not its code, so they aren't read either.

## Names From Outside the Project

The docs may name these, though they aren't in the project's code. The names check reads the first column of this table, and only the owner adds to it.

| Name | Where it's from |
|---|---|
| `PrintWindow` | Windows, for taking a picture of the game's window |
| `CreateCompatibleBitmap` | Windows, for the bitmap that picture is printed into |
| `CopyFromScreen` | .NET's System.Drawing, which loses a color, so it isn't used |

## The Check's Own Tests

The contract tests the check with `tests/DocsCheckTests.cmake`. For each case, it makes a small project in a folder of its own, runs the check on it, and fails if the check's result isn't the case's. It's run for each case listed at its top, as `docs_check_<case>` in CTest:

```
cmake -DCASE=<case> -DCHECKER=<the check's script> -DWORK=<a folder for it> -P tests/DocsCheckTests.cmake
```

The checks of the game itself are `docs_map` and `docs_names` in CTest, run on the project's folder.
