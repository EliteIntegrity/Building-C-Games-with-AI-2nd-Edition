# Wickstand: The Map of the Code

Every file of code in the game, folder by folder, each with the first paragraph of its first comment, which says what the file is for. It's made from the files themselves by `tests/map.cmake`, never by hand, and CTest's check `map` fails when this file and the files disagree. So to change what it says of a file, change the file's first comment, and after a first comment is changed, or a file is added, moved or taken away, make it again by running this from the game's folder, with Visual Studio's tools set up as `AGENTS.md` says:

    cmake -D TOP=. -D WRITE=ON -P tests/map.cmake

It leaves out other people's code, in `third_party`, what the builds make, the checks' planted faults, and the files that hold no code or can't hold a comment: the presets, the stored records, the lists and the documents. Each part's README, in its folder, says what the part does and where to start reading it.

## The Game's Folder

- `CMakeLists.txt`: A planted file of CMake, whose first comment runs on over two lines and then has a second paragraph, which the map leaves out.
- `check.cmd`: A planted batch file, whose first comment comes after its "@echo off" and has Windows line endings, as every batch file here does.

## `src/kept`

Start with its README, `src/kept/README.md`.

- `src/kept/changed.cpp`: A planted file, as its first comment was when the map was made.
- `src/kept/gone.cpp`: A planted file that was taken away after the map was made.
- `src/kept/fine.h`: A planted header whose first paragraph holds what CMake's lists treat specially; a semicolon, [square brackets] and a \ backslash, and a \<cmath> that Markdown would take for a tag.
- `src/kept/page.html`: A planted web page, whose first comment begins the page and runs on over two lines, and then has a second paragraph, which the map leaves out.
- `src/kept/unnamed.cmake`: A planted file of CMake that its part's README doesn't name.

## `src/old`

- `src/loose/stray.h`: A planted header in a part with no README.
