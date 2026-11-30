# Wickdown: The Same Game

From Chapter 25, these are the rules for the same game on Windows and in a browser: the same seed and the same choices give the same game in every build, and the one command proves it every time, without anyone having to remember. `docs/PLATFORM.md` says how the game behaves in a browser, and `docs/WEB.md` how that's built; this file says what must be the same, and how each build shows it. It's part of the contract, with the tests in `tests/contracts/Chapter25Tests.cpp`, `tests/contracts/Chapter25OrderTests.cpp` and their helpers, so it changes only with the owner's OK.

## What's the Same

A fight is its setup, its seed and its choices, and a run is its seed, the data and its choices, as `docs/ARCHITECTURE.md` says under "Keeping Replays Exact". The same of each gives the same events, the same View and the same hash, by Hash.h's FNV-1a, on Windows, in Node and in a browser. The rules, the content and the runner, and from Chapter 26 the bot, are the same code in every build, and only the platform knows where it runs, as `docs/PLATFORM.md` says.

What may differ is only what decides nothing in a game: how long anything takes, which the rules never read; what the platform does to run in a browser; and the sound's own random waits between the lamp's flickers, which a Sound can't change a game with, since it answers nothing.

## Every Test in Node

In the web preset, CTest runs all four programs in Node, as Windows' presets run them: `tests`, `book_tests`, the real canvas's harness, `canvas_tests`, and the runner, in the runner check, with every check. Every case passes in Node that passes on Windows, and none is marked, skipped or changed for one build, so each program has the same cases in both, and passes them all. So the counts in Node and on Windows don't differ at all: nothing here says they may.

Run by hand in Chapter 24, `tests` passed 665 of its 668 cases in Node and `canvas_tests` 19 of its 28. Each that failed becomes this:

| What failed in Node | Why | What it becomes |
|---|---|---|
| Chapter 20's two cases that every cue's and every layer's file is there, and nothing else | `std::filesystem::relative()` asks the file system to resolve a path, and Emscripten's own C library takes a Windows path, which starts with its drive, for one from the folder it runs in | The contract's cases take each file's path from the assets folder as text, with `lexically_relative()`, as `tests/contracts/Chapter20CueTests.cpp` now does |
| Our own saves test, "A save that fails leaves the one before it byte for byte, and a retry replaces it whole" | Node on Windows won't remove a folder as a file is removed, which `std::filesystem::remove()` asks of it, and says "Operation not permitted" | `tests/platform/SavesTests.cpp`, the builder's, takes the folder in the way out with `std::filesystem::remove_all()`, which Node does, and checks what it checks now |
| `canvas_tests`'s "The real canvas measures Roboto Mono as the recording canvas does" | Emscripten's SDL_ttf measures some lines 1 to 3 units off Windows', as entry 4 of `docs/WEB-CHANGES.md` says | The real canvas measures every line in Node exactly as on Windows, so the case passes in both as it is, as "The Text" says |
| Seven of `canvas_tests`'s cases with pictures, which stop at `SDL_CreateDirectory()` | Emscripten's SDL makes a missing folder's parents from the path's first piece, and a Windows path's first piece is its drive, which Node won't make | The harness makes its folders with `std::filesystem::create_directories()`, which makes only those missing, as `tests/canvas/CanvasAssetTests.cpp`, the contract's, now does, and as the builder's own `CanvasDrawTests.cpp`, `CanvasKeptTests.cpp` and `CanvasScaleTests.cpp` must |
| The pictures, which in Node the platform gives none of | A page decodes the browser's copies, and Node has no page | The programs that run in Node are given the platform's files side of the assets, as "The Pictures in Node" says |

**What a case does, to pass in both.** In Node, the programs reach the computer's own files by the same paths as on Windows, as `docs/WEB.md` says, but Emscripten's C library reads a path as a POSIX system would, and Node on Windows answers as Windows does. So a test, ours or the contract's, and a helper of the tests:

- takes one path from another as text, as `lexically_relative()` does, and never asks the file system to resolve one, as std::filesystem::canonical(), weakly_canonical(), relative() and absolute() do, since each takes a Windows path for one from the folder it runs in;
- makes a folder with `std::filesystem::create_directories()`, and never with SDL's `SDL_CreateDirectory()` where any folder above it may be missing;
- takes a folder away with `std::filesystem::remove_all()`, and never with `std::filesystem::remove()` or SDL's `SDL_RemovePath()`, which Node on Windows won't do to a folder, though either may remove a file;
- and reads the code that `std::system()` gives only as 0 or not 0, since in Node it's the program's code times 256.

These were found in a throwaway program built with the web preset's settings and run in Node on 27 November 2026. Nothing in `src/` needs them, since in Node the programs' files are reached only by the tests and the runner, and in a browser through the page's own files.

## The Text

The real canvas measures every line of text in Node exactly as it does on Windows, at every size and in both weights, so the harness's case that it measures Roboto Mono as the recording canvas does passes in both, unchanged, and text wraps into the same lines in every build. How is the builder's, in the drawing layer's own files, such as how `src/screen/draw/Fonts.cpp` asks SDL_ttf to measure, or in the web's build settings: never by a change to the recording canvas's rules, to `Canvas.h`, or to the harness's case. One way was found in a throwaway build on 27 November 2026: with the font the canvas measures with unhinted, TTF_HINTING_NONE, as the font it draws with is only lightly hinted, every case of the harness passed in Node and on Windows alike. If it can't be met, the builder writes it up in `docs/WEB-CHANGES.md`, as `docs/WEB.md` says of a change the owner hasn't decided, and leaves the case failing in Node, saying so.

## The Pictures in Node

In Node there's no page, so nothing decodes the browser's copies. So the programs built for Node that reach the assets, `tests`, `book_tests` and `canvas_tests`, are given the platform's files side of the assets, `src/platform/Assets.cpp`, as Windows has it, and the runner, which reaches none, is given neither side: every asset is ready, and a picture is read from its PNG, with SDL's own reader. The page alone is given the browser's side, which reads no picture file itself, as "The Assets" in `docs/WEB.md` says. Which side a program is given is chosen as it's built, by the web's CMakeLists.txt files, and never by testing in the code what it's built for, so nothing outside the platform changes. A picture's cases in Node then read the same files, and draw the same pixels, as on Windows: in a throwaway build of 27 November 2026, so given, with its folders made as "Every Test in Node" says, the harness passed every one of its picture cases in Node.

**The page still carries no picture reader of its own.** SDL's readers of a picture's file, `SDL_LoadPNG()` and `SDL_LoadBMP()`, are only in the programs that run in Node, which no browser downloads, and never in the page's own code, the WebAssembly in out/build/web/Wickdown. Each says, when it's given a file that isn't its kind, a message no other part of SDL has, so a page's code that holds either message holds that reader:

- **The no-decoder check**, `tests/CheckNoDecoder.cmake`, run as `cmake -DWASM=<the page's .wasm> -P tests/CheckNoDecoder.cmake`, reads the file, and fails if it holds `File is not a PNG file`, SDL_LoadPNG's, or `File is not a Windows BMP file`, SDL_LoadBMP's, saying, on a line of its own, `<the file> holds SDL's reader of <the kind>`, with the file as it was given, and PNG or BMP for the kind, for each it holds, and exiting with anything else. A file that isn't there fails too, saying `<the file> isn't there to look in`, on a line of its own. Holding neither, it says `The no-decoder check passed` and exits with 0. Nothing else it says is the contract's.
- **CTest runs it** in the web preset, as a check named `no_decoder`, on the page's .wasm, out/build/web/Wickdown/Wickdown.wasm.
- **Its own cases** are in `tests/contracts/Chapter25Tests.cpp`, which run it on small files of their own.

The page's code holds SDL's copy of stb_image all the same, as it did in Chapter 24: SDL converts a camera's JPEG frames with it, inside SDL_ConvertPixels(), which the canvas's conversions of its pictures need. It reads no file, and the page never asks it to, so the rule is met; taking it out would mean changing Emscripten's SDL, which isn't ours. In the same throwaway build, with the files side linked into the page as well, the no-decoder check found SDL's reader of PNG in the page's code, as it should.

## The Same Records

**Every golden record replays to the same hash on Windows and in Node.** The runner check, `tests/CheckRunner.cmake`, replays every record in `tests/records` in every preset, Windows' three with `runner.exe` and the web's in Node, and each must replay to the one hash in its .hash file. That file is the same for every build, so a record that replays to another hash in Node than on Windows fails the web preset, naming it, or every Windows preset, if Windows has changed.

**A run saved in a browser replays with the Windows runner to the hash the browser had.**

- **The hash, in a browser:** each time the game saves the run, as `game::RUN_SAVE`, it says the run's hash in its log, with SDL's `SDL_Log()`, which a browser shows in its console and Windows in its debugger, on a line of its own: `Saved the run, with the hash <h>`, where h is `rules::Run::hash()` of the run as saved, as 16 hexadecimal digits in lower case, as `runner run` prints a run's hash. A save that fails says nothing of a hash.
- **The record:** the builder plays a new expedition in a browser, the page served on this computer, through its first fight and at least two places after it, and takes the run's save from the page's storage, wickdown/run.txt, exactly as it's kept, into `tests/records` as browser-<seed>.txt, named by its seed, and the hash the console said as that save was made, as browser-<seed>.hash, as the other records' are kept. Its first line is "run", so the runner check replays it with `runner run`.
- **The runner check holds it** like every other record, so the one command shows on every build that the Windows runner, in each Windows preset, and the web's, in Node, which runs the same code as the page, give the hash the browser had. The check must find at least one run saved in a browser, a record whose name starts with browser- and whose first line is "run", and with none it fails, saying `<the records folder> has no run saved in a browser`, as it fails now with no run's record.
- **When the rules change on purpose,** and the rules version goes up, the browser's record is made again in a browser, as the others are recorded again.

**The case that shows it catching a difference** is in `tests/contracts/Chapter25Tests.cpp`. It runs the runner check, with this build's runner, on a copy of `tests/records` in the build folder, with a run as saved in a browser in it: with its hash as it is, the check passes; with one digit of its hash changed, as a browser or a build that played the run differently would have it, the check fails, naming the record; and with no run saved in a browser, it fails, saying so. In the web preset the same case runs in Node, with the web's runner, so both builds show it.

## The Traps

From Chapter 7, nothing that decides a game uses what two standard libraries may order differently, or `std::shuffle`, as `docs/ARCHITECTURE.md` says under "Keeping Replays Exact". **The same-order check**, `tests/CheckSameOrder.cmake`, proves it stays so:

- **What it reads:** every C++ file in `src/rules`, `src/content` and `src/runner`, and in `src/bot` from Chapter 26, once there is one, at any depth, with their comments, strings and characters taken out, as the whole numbers check reads them, with `tests/CodeOnly.cmake`. These decide a game, and the screens, the drawing layer, the sound, the platform and the game program, which meet a fight or a run only through its View and its Choices, don't.
- **What it fails on,** in what it reads, each written with its std::, as the code writes every name from the standard library, and in std::ranges too where the library has it there:
  - the unordered containers, std::unordered_map, std::unordered_set, std::unordered_multimap and std::unordered_multiset, and the headers that hold them, `<unordered_map>` and `<unordered_set>`, which visit their entries in an order each library makes its own;
  - std::shuffle, std::random_shuffle and std::sample, whose picks each library makes its own way;
  - the library's number distributions, every name ending in _distribution, such as std::uniform_int_distribution, and std::generate_canonical, which turn a generator's numbers into others each library's own way;
  - std::rand, std::srand and std::random_device, which give different numbers on every computer;
  - the sorts that aren't stable, std::sort, std::partial_sort, std::partial_sort_copy and std::nth_element, and std::partition, which leave equal things in an order each library makes its own;
  - a heap, std::priority_queue, std::make_heap, std::push_heap, std::pop_heap and std::sort_heap, whose equal things come out in an order each library makes its own;
  - std::hash, whose numbers each library makes its own;
  - an ordered container keyed by a pointer, a std::map, std::set, std::multimap or std::multiset whose key is a pointer, which visits its entries in the order of where they are in memory, which differs from run to run;
  - and `using namespace std`, and a using-declaration of any of these, such as using std::sort, so that none can be written without its std::.
- **What it allows:** std::map, std::set, std::multimap and std::multiset keyed by a value, which visit their entries in their keys' order everywhere; std::stable_sort, std::stable_partition and every other algorithm the standard fixes the order of; `<random>`'s generators, whose numbers the standard fixes exactly, such as std::mt19937, which `rules::Rng`, in `src/rules/Rng.h`, uses, with its own shuffle and its own picks; and anything in a comment or a string.
- **What it says:** for each name it finds, on a line of its own, `<file>:<line> has <name>`, the file's path from the project folder, with forward slashes, and the name as the code writes it, such as `src/rules/Map.cpp:113 has std::sort`, a header as it's included, as in `<unordered_map>`, a container keyed by a pointer as its name and then keyed by a pointer, as in std::set keyed by a pointer, and a using as using namespace std or using std::sort, each with its reason after it, if it likes, and it exits with anything else. Two names on one line are two findings. With none found, it says `The same-order check passed` and exits with 0. A tree with no C++ file in `src/rules` is no project to pass, so it fails, saying so. Run as `cmake -DROOT=<the project folder> -P tests/CheckSameOrder.cmake`, it reads that folder's files. Nothing else it says is the contract's.
- **A line of its own:** CMake wraps a message of one line at its spaces, so each check gives these lines in a message of more than one, as the other checks give their problems, and a path with a space in it, such as this project's, stays whole on its line.
- **CTest runs it** in every preset, as a check named `same_order`.
- **Its own cases** are in `tests/contracts/Chapter25OrderTests.cpp`, which run it on small trees of their own in the build folder, each planted with one name it must find, or one it must let be.
- **Today one line breaks it:** `src/rules/Map.cpp` sorts the places a place leads to with std::sort, and those are whole numbers, so std::stable_sort sorts them the same, and no record's hash changes. The builder makes that change with the check.

## Exceptions

A browser's build may turn exceptions off, and the page's does: it's built as Emscripten builds by default, without catching, so anything thrown stops the page dead. So nothing the page runs throws on bad data: the content part reports every problem with the data files without letting nlohmann/json throw, as `src/content/Load.h` says it never throws: it reads each file with the library's SAX parser, which tells it of a mistake in the JSON rather than throwing, checks each value's kind before it reads it, and writes a value back as text with the library's way of replacing bytes that aren't UTF-8, so nothing it asks of the library throws, and it catches nothing. So bad data is reported in a browser as on Windows, by the list of the data's problems, whether a build has exceptions or not.

- **Shown on every build,** by the contract's cases in `tests/contracts/Chapter25Tests.cpp`, in `tests` on Windows and in Node: the real data with one file planted with each kind of mistake that nlohmann/json throws for when it's asked carelessly, which `content::loadText()` must report as a problem in that file, throwing nothing: a file that isn't JSON at all; one cut short; one with bytes that aren't UTF-8; a number too big for any whole number; a word where a number belongs, and a number where a word does; a list where the file's object or list of objects belongs; and lists nested 10,000 deep. Every other case of bad data in the contract, from Chapter 8 on, shows the same in both builds.
- **Shown in a browser,** by the builder: a copy of the page's folder with one data file planted with a mistake, served on this computer, shows the list of the data's problems, naming the file, as Windows does, and the page goes on answering, as `docs/PLATFORM.md` says it does in a browser, where its Escape closes nothing.

The tests themselves are built with Emscripten's exceptions, as `docs/WEB.md` says, since doctest throws to end a case, and catches what a case throws.

## The Web's Last Two Needs

The owner's answers to entries 6 and 7 of `docs/WEB-CHANGES.md`:

**Every switch names its cases.** Clang's -Wswitch, which it gives by default, says of a switch on an enum with no default label that leaves any of its values out. So every such switch in `src/` names every value of its enum, each in a case of its own, the ones it does nothing with among them, as Visual C++'s `/W4` doesn't ask. The four that Clang found, in `src/rules/Fight.cpp`'s `Fight::canApply()` and `Fight::apply()`, `src/screen/EventText.cpp` and `src/screen/table/Timings.h`, name every value, rather than being given a default label, and do what they do now with each, so nothing plays differently. So the web's build makes -Wswitch an error, as it makes every other warning, and the top CMakeLists.txt no longer turns it back into a warning, so the switch -Wno-error=switch comes out of it.

**Escape doesn't light the lamp.** A browser doesn't count Escape as a person's input, so a page can't start its sound at it. So on the title in the Dark, Escape isn't one of the keys that light the lamp: it asks what Escape asks on the title, `Quit` on a device that can quit and nothing on one that can't, as in a browser, and the title stays in the Dark, waiting for a click or another key, as `docs/PLATFORM.md` now says under "What the Device Allows". On Windows, whose title never waits in the Dark, nothing changes. Our Chapter 23 contract case of the first key, in `tests/contracts/Chapter23Tests.cpp`, says so now, and the first build's Chapter 24 test, in `tests/book/Chapter24Tests.cpp`, which asks the same, is no longer marked to fail, as "The Book's Tests" in `docs/ARCHITECTURE.md` says, so it fails until the title does as it says, and then passes.

## The One Command

`.\check.ps1` builds and tests both platforms whenever Emscripten is installed: the three Windows presets, then the web's, each configured, built and tested by its workflow, with every check, stopping at the first that fails, as `docs/WEB.md` says. Where Emscripten isn't, it says plainly that the web was left out, and why, naming the folder it looked in, and still passes once the Windows presets have, so a reader with Windows alone gets a pass.

So, on every build, with nothing to remember:

- every case of the four programs passes on Windows and in Node, with the same counts;
- every golden record, and the run saved in a browser, replays to its one hash in every preset;
- the same-order check passes in every preset;
- the no-decoder check and the download check pass on the page;
- the web's build makes every warning Clang gives by default an error, -Wswitch among them.

## What It's Judged By

The builder is judged by what each build does:

1. **Every test in Node:** CTest in the web preset runs `tests`, `book_tests`, `canvas_tests` and the runner check in Node, and they pass, with the same cases as on Windows, none marked, skipped or changed for one build. The builder's report gives each program's count of cases in both.
2. **The same records:** every golden record, the run saved in a browser among them, replays to its hash in all four presets, and the browser's record was taken from a run played in a browser, with the hash its console said.
3. **The traps:** the same-order check passes in every preset, with `src/rules/Map.cpp`'s sort stable, and every golden record's hash as it was.
4. **The page's own code:** the no-decoder check passes on the page, and the download check still does.
5. **Exceptions:** the contract's cases of bad data pass in both builds, and a copy of the page with a data file planted with a mistake shows the list of the data's problems, in a browser.
6. **The switches:** the web's build has no -Wswitch left as a warning, the four switches name every value, and Windows plays as before.
7. **Escape:** in a browser, Escape as the first key leaves the title in the Dark and its sound unstarted, and the click after it lights the lamp and starts the sound; and the book's Chapter 24 test passes, with no mark.
8. **The one command:** `.\check.ps1` passes, every preset, the web's among them; and with WICKDOWN_EMSDK naming a folder with no Emscripten in it, in a PowerShell without Emscripten set up, it says the web was left out, and why, and passes.

The builder's report says, for each of these, what was done to show it and what it showed, and lists anything written up in `docs/WEB-CHANGES.md`.

## The Tests

The contract's tests are in `tests/contracts/Chapter25Tests.cpp` and `tests/contracts/Chapter25OrderTests.cpp`, with their helpers, and run in `tests`, on Windows and in Node alike:

- **The same-order check's own cases** run it on small trees of their own, made in the build folder, each with a file in `src/rules`, `src/content`, `src/runner` or `src/bot`: one for each name it must find, written as code writes it, and found on its line; a tree with none, which passes; the same names in a comment or a string, and in the screens, the drawing layer, the sound and the platform, which it lets be; the names it allows, such as std::stable_sort, std::map keyed by a string and std::mt19937; and a tree with no C++ files where it looks, which is no tree to pass.
- **The no-decoder check's own cases** run it on small files of their own: one holding SDL_LoadPNG's message, one holding SDL_LoadBMP's, one holding both, one holding neither but the words of stb_image, which it lets be, and one that isn't there.
- **The same records:** the runner check, with this build's runner, on copies of `tests/records`, as "The Same Records" says.
- **Exceptions:** the real data with a file planted with each kind of mistake, as "Exceptions" says.

Until the builder writes them, `tests/CheckSameOrder.cmake` and `tests/CheckNoDecoder.cmake` are stand-ins that only say they're Chapter 25's to write, so their cases fail, as they should, and the runner check's case of a records folder with no run saved in a browser fails, since the check doesn't yet look for one. What only a browser can show, the builder shows, as each rule above says, and then the owner, by hand.
