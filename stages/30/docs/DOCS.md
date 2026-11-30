# Wickdown: The Documents

These are the rules for the game's documents, from Chapter 22. They're there so that a fresh instance can start a job without reading everything first, and so that what the documents say about the code is still true when it reads them. The docs check, `tests/CheckDocs.cmake`, holds the project to them, and CTest runs it with the other checks. Its own tests, `tests/DocsCheckTests.cmake`, plant faults in small trees made from the one in `tests/DocsCheckTree.cmake`, and say what the check must report of each. This file and those two are part of the contract, held to their hashes in `tests/contracts.sha256` as the rest of it is.

## What a Fresh Instance Reads

1. `AGENTS.md`, the standing orders: the rules for every job, and how to build and check the game. It's at most 200 lines, so whatever else it would say goes in the documents below, and it points to them.
2. `docs/HANDOFF.md`, the handover: where things stand now. It's at most 100 lines.
3. The `README.md` of each part the job touches, which says what the part does, what it may use, where to start reading it, and what each of its files is for.
4. `docs/MAP.md`, the map of the code, to find any other file: one line for each source file, saying what it's for.

`docs/DESIGN.md`, `docs/ARCHITECTURE.md`, `docs/DECISIONS.md`, `docs/DATA.md`, from Chapter 23, `docs/PLATFORM.md`, from Chapter 24, `docs/WEB.md` and `docs/WEB-CHANGES.md`, from Chapter 25, `docs/SAME.md`, from Chapter 26, `docs/BOT.md`, from Chapter 27, `docs/BALANCE.md`, and from Chapter 28, `docs/JOURNAL.md` and `docs/WORDS.md` are read as a job needs them, not before every one.

## The Source Files

The source files are every C++ file, CMake file and PowerShell script in `src/`, in `tests/` at any depth, and in the project folder itself, as the length check has them: each `CMakeLists.txt`, and every file ending in .h, .hpp, .c, .cc, .cpp, .cxx, .inl, .ipp, .cmake or .ps1. `CMakePresets.json`, which the length check counts as code, isn't one, since JSON has no comments. Nothing in `out/`, `third_party/` or anywhere else is a source file.

Every source file opens with a comment that says what it's for:

- Its first line is a comment. A C++ file's comments start with two slashes and a CMake file's or a PowerShell script's with a hash, each at the very start of the line. Nothing comes before it, not a blank line, and not a header's `#pragma once`, which comes after the comment.
- Its first comment is that line and every line after it that's a comment too, up to the first line that isn't, a blank line among them.
- The comment's text is its lines, each without its two slashes or its hash and without the spaces before and after its words, joined with one space between them, leaving out the lines with nothing on them. A comment with no text, only its marks, counts as none.
- Its first sentence is its text up to and including the first full stop that's followed by a space, or the whole text if no full stop is. So a full stop inside a name, as in Canvas.h, ends nothing, and a comment of one sentence needn't end with a full stop. The first sentence is what the map says of the file, so it says what the file is for, on its own.

## The Parts and Their READMEs

A part, for these rules, is any folder in `src/`, at any depth, that holds a source file of its own, not only in its folders. So `src/screen` is a part, and so are `src/screen/draw`, `src/screen/debug`, `src/screen/run` and `src/screen/table`, each with a README of its own. The folders in `tests/` aren't parts, and the map covers their files.

Every part has a `README.md` in its folder. Its level-two headings are these four, each once, in this order, and no others:

1. "What It Does": what the part is for, and what it holds.
2. "What It May Use": the parts and libraries it may use, as the include check allows, and what it mustn't.
3. "Where to Start Reading": which file to read first, and the order to read the rest in, the part's own folders among them.
4. "Its Files": every file in the part's folder but the README itself, each in a list item that starts with its name in code font, as in "- `Hash.h`: ...", with what it's for. It names no file the folder doesn't have, and none in the part's own folders, which have READMEs of their own.

A heading is a line that starts with two hashes and a space, and its words are the rest of the line. A README may have a title, at level one, before them, and headings at level three inside them. Under "Its Files", only the list items that start with code font name files, so a line there may say more.

## The Map

`docs/MAP.md` is made by the docs check, from the first comments, and never by hand. Run in the project folder, this writes it:

```powershell
cmake -DROOT=. -DWRITE=ON -P tests/CheckDocs.cmake
```

With WRITE on, the check writes the map and checks nothing else. It writes no map while any source file has no first comment, and says which, as the check does, leaving the map as it was.

The map is exactly these lines, each ending with a line break, the last one too:

```text
# The Map of the Code

Each source file, with the first sentence of the comment it opens with.
The docs check writes this file, so it's never edited by hand.

```

and then a line for each source file with a first comment, in the order of their paths, compared byte by byte, as CMake's `list(SORT)` and sha256sum order them, so capitals come before small letters:

```text
- `src/rules/Hash.h`: <its first sentence>
```

The path is the file's from the project folder, with forward slashes. Without WRITE, the check reads the map, with any line endings, and reports each line for a file that's gone, or that isn't a source file, each line that no longer says its file's first sentence, and each source file with a first comment that has no line. If it finds none of those, and every source file has its first comment, it reports a map that still isn't exactly what it would write, such as one with its lines out of order, a line twice or a word of its own added.

## Names in Code Font

A name in code font in a document is one the project really has, so a name that's gone, or was never there, can't stay in a document unnoticed.

The documents are every Markdown file in the project folder itself, such as `AGENTS.md`, and directly in `docs/`, but the map, and every `README.md` in `src/`. The map's names come from the code's own comments, and its paths are checked as its lines are. The files in `docs/reviews/` keep the reviews as they were written, so they're history, and aren't checked.

Code font is the text between two backticks on one line. A code span opens and closes on the same line, so a backtick left open at a line's end is a problem of its own. Fenced code blocks, between lines of three backticks, hold commands and examples, so nothing in them is checked.

What's between the backticks is a name if it's made only of letters, digits, underscores, full stops, colons, slashes, backslashes, plus signs and hyphens, perhaps followed by `()`, which is left out. Anything else in code font isn't a name, and isn't checked: a command or a line of a record, with a space in it, such as `play 3 0`; a pattern, with a placeholder or a wildcard, such as `enemies/<id>` or `tests/*.cmake`; a number, which starts with a digit, such as `0.5`; and anything in the build folder, `out/`, which a build makes and the project doesn't keep.

The project has a name if it's one of these:

- A path, with a slash or a backslash in it, such as `src/screen/draw/Canvas.h` or `.\check.ps1`, with backslashes read as slashes, and a leading `./` and a trailing slash left out: if it's the path of a file or a folder in the project from the project folder, or the end of one, at a slash, as `screen/draw/Canvas.h` and `rules/Hash.h` are; or else if the code holds it as written, as it does a picture's name, such as `caves/upper`. Everything in the project folder counts but `out/` and git's own .git, so `third_party/SDL3` and `assets/pictures` do.
- A command's option, which starts with a slash or a hyphen, such as `/W4`: if the code holds it as written.
- A file's or folder's name, such as `Canvas.h` or `contracts`: if a file or folder in the project has it.
- A qualified name, such as `screen::draw::Canvas` or `rules::eventLine()`: if each of its pieces, between the colons, is a word the code has.
- Any other name, such as `fittedBox()`, `MOST_ENEMIES` or `heavy_hammer`: if it's a word the code has, or the code holds it as written, as it does `ui.click`.

The code, for this, is the text of every source file and every data file, the JSON files in `data/` and `CMakePresets.json`, with their comments and strings, but not the documents, or any name could pass by being in one. A word is a run of letters, digits and underscores, and a name is held as written only where it stands on its own, with no letter, digit or underscore just before or after it, so `Canvas` isn't held by `CanvasApp`. Case counts.

So a name that's gone is written in plain text, without code font, as a decision about something since removed should write it. Code font says the name is there now.

## The Handover

`docs/HANDOFF.md` is a fresh instance's first read after the standing orders, so it says where things stand: what was done last, what's under way or half done, what's next, and anything the next session must know that isn't true for long enough to belong in the other documents. Whoever ends a session brings it up to date before they stop, so it's always about now: what's no longer true comes out, rather than being added to. What's true for good goes in a part's README, `docs/ARCHITECTURE.md` or `docs/DECISIONS.md` instead.

## The Lengths

`AGENTS.md` has at most 200 lines, and `docs/HANDOFF.md` at most 100. A line is any line of the file, blank or not, and the last one needn't end with a line break. These two, and the map, must be there.

## What the Check Reports

The check exits with 0 only when it finds no problem, and then says "The docs check passed". Otherwise it says "The docs check found N problem(s)", with N the number it found, and reports each one on a line of its own, in these words, with nothing else on that line but spaces, and exits with anything else:

- `<file> doesn't open with a comment`, for a source file with no first comment.
- `docs/MAP.md's line for <file> is stale`
- `docs/MAP.md has no line for <file>`
- `docs/MAP.md has a line for <file>, which is gone`
- `docs/MAP.md has a line for <file>, which isn't a source file`
- `docs/MAP.md isn't as the docs check writes it`
- `<folder> has no README.md`, for a part.
- `<folder>/README.md has no heading "<heading>"`
- `<folder>/README.md has a heading "<heading>", which isn't one of the four`
- `<folder>/README.md's headings aren't in the order docs/DOCS.md gives`, when it has the four and no others, but not each once, in order.
- `<folder>/README.md doesn't list <file> under "Its Files"`
- `<folder>/README.md lists <name> under "Its Files", which isn't in <folder>`
- ``<document>, line <n>: `<name>` is in code font, but the project has no such name``, with the name as it's written, `()` and all.
- `<document>, line <n>: a code span isn't closed on its line`
- `<document> isn't there`, for `AGENTS.md`, the handover or the map.
- `<document> has <n> lines, more than <most>`

Each path is from the project folder, with forward slashes, and a README's files are named as they are in its folder. A README with no "Its Files" heading has its files left unchecked, as well as that heading reported. A source file with no first comment has no line in the map, so a line for it is neither stale nor reported. The check's own tests say what it must report of each fault they plant; the words of anything else it says are its own.
