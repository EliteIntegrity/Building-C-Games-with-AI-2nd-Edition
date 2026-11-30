# Wickdown: The Web

From Chapter 24, these are the rules for Wickdown's build for the browser: how it's built, what the page carries and meets, and which changes are the web's to make. `docs/PLATFORM.md` says how the game behaves in a browser, and this file says how that's built and what it's judged by. It's part of the contract, with the shared header `src/platform/Assets.h`, the tests in `tests/contracts/Chapter24Tests.cpp`, `tests/contracts/Chapter24AssetTests.cpp` and their helpers, and the real canvas's harness's `tests/canvas/CanvasAssetTests.cpp`, so it changes only with the owner's OK. Where only a browser can show a thing, it says so, and says how it's shown.

A megabyte here is 1,048,576 bytes, as the sizes in `docs/PLATFORM.md` are counted: the pictures' 162,267,577 bytes are its "about 155 MB". So 15 MB is 15,728,640 bytes.

## Building It

The browser's build is made with Emscripten 7.0.0, installed in C:\_tools\emsdk, which turns the same C++ into WebAssembly that a browser runs, or Node. SDL3 and SDL3_ttf are Emscripten's own copies of them, its ports, SDL 3.4.2 and SDL_ttf 3.2.2, which it has already built into its cache. SDL3_mixer is ours, built from `third_party/SDL3_mixer` by Emscripten, with the same two decoders as on Windows, and it keeps its own warnings, as on Windows. nlohmann/json, doctest and the font are ours, as on Windows. Nothing new is downloaded: every port the build needs is in Emscripten's cache already, and a build that asks for one that isn't fails, rather than fetching it.

**Nothing writes into Emscripten's folders.** Every compile and link, CMake's own trial ones among them, runs with EM_FROZEN_CACHE set to 1, so the cache is only read, however the build is started: by its preset, by Ninja, or by Visual Studio. Nothing runs emsdk_env.bat, which writes a file into Emscripten's folder, or emsdk itself.

**The preset.** CMakePresets.json has a configure, build, test and workflow preset named `web`, beside the three Windows ones: Ninja, Emscripten's own toolchain file, found from where Emscripten is, a Release build, into out/build/web. It's listed only where Emscripten is set up, as its condition says, so a computer without it, and Visual Studio there, sees the Windows presets as before. The Windows presets don't change.

**The one command.** `.\check.ps1` builds every preset, the web's after the three Windows ones, and stops at the first that fails, as before. It sets Emscripten up itself, from C:\_tools\emsdk, or the folder that WICKDOWN_EMSDK names, as emsdk_env.bat would, but without running it: EMSDK, EMSDK_NODE, EMSDK_PYTHON and the PATH, with the Node and the Python that Emscripten's own settings file, .emscripten, names. A PowerShell that has Emscripten set up already keeps its own. With no Emscripten where it looks, it says plainly that the web was left out, and why, naming the folder it looked in, and still passes once the Windows presets have, as the sister game's own check does, so a reader with Windows alone gets a pass. Where Emscripten is set up, the web preset is built and checked like the others, and a check that found Emscripten but no web preset fails, so the web is never left out without a word.

**Warnings.** Every warning is an error in the web's build too, as `/WX` makes it on Windows, with the warnings Emscripten's compiler, Clang, gives by default. The Windows builds hold the shared code to `/W4`, and asking Clang for more would ask for changes to code that isn't the web's. From Chapter 25, that's every one of them, -Wswitch among them, since every switch on an enum names its cases, as `docs/SAME.md` says.

**What's built.** The game is the page, in out/build/web/Wickdown, as "The Page" says. The two test programs, `tests` and `book_tests`, the real canvas's harness, `canvas_tests`, and the runner are each a program for Node, a .js file and a .wasm file at the top of the build folder, which Emscripten's own Node runs. In Chapter 24, CTest runs the runner and `book_tests` in Node in the web preset, with every check, and the web's own checks: the runner check replays every golden record in Node to the hash it has on Windows, so a run is seen to replay the same in a browser, and the book's tests pass, or fail as marked, just as on Windows. Running `tests` and `canvas_tests` in Node under CTest, with the same results as on Windows, is Chapter 25's, which settles the two differences `docs/WEB-CHANGES.md` records of them, so in Chapter 24 they're built for Node, and run there by hand, but not by CTest. From Chapter 25, CTest runs all four in Node, as `docs/SAME.md` says. None is marked, skipped or changed for the web.

## The Page

out/build/web/Wickdown is the page's folder: everything a web server sends, and nothing else, so it can be copied to a server as it is. Its page, index.html, is the game's own, made from the project's own source for it rather than Emscripten's: titled Wickdown, which the browser's tab shows, with no banner, logo, console or link of Emscripten's, and nothing on it but the game and, until the title shows, how far the download has got.

- **It fills the browser's window**, with no margin, no scroll bar and no white about it, and goes on filling it as the window changes size or a phone turns, and the platform hears of each new size, as "The Window's Size" says. The page doesn't scroll, and its own zoom by a pinch or a double tap is off, as `docs/PLATFORM.md` says.
- **It shows how far the download has got**, as a bar or a number that grows, from the page's first moments until the title shows, of what the title needs, so a slow connection never looks like a page that has stopped.
- **It carries the font's licenses**, from Part 4's review: each license file beside the font in `third_party/RobotoMono`, byte for byte, in later/licenses, since the font's licenses ask that their text goes with it. In later, they count toward nothing the title needs, and the page lists them nowhere, so it never fetches them. A check in CTest, `page_licenses`, in the web preset, finds them so.
- **Shown in a browser:** the page served from its folder by a web server on this computer, in Chrome or Edge, at a few sizes of window, and in the browser's own device mode at a phone's size, with the network slowed in its tools so the download's progress can be seen.

## What It Carries

**The title within 15 MB.** What the title needs is every file in the page's folder, at any depth, but those in the folder named later at its top, and the title shows once those have arrived. The page fetches nothing from later before the title's first frame. Each file counts as a web server sends it: compressed with gzip, or as it is, if that's smaller, since a server doesn't compress what wouldn't shrink. Counted so, what the title needs comes to no more than 15 MB.

- **The measuring script**, `tests/CheckDownload.cmake`, measures it, so the figure is never a guess. Run as `cmake -DPAGE=<the page's folder> -P tests/CheckDownload.cmake`, with `-DMOST=<bytes>` for another limit than 15 MB, it measures what the page's folder holds outside its later folder, and says so on a line of its own, with the numbers in bytes: `The title's download is N bytes, of at most M`, exiting with 0, where N is no more than M; or `The title's download is N bytes, more than M`, exiting with anything else, where N is more. A folder with no index.html, or none at all, is no page, so the script says that `<folder> has no index.html to measure`, with the folder as it was given, and exits with anything else. Nothing else it says is the contract's.
- **CTest runs it** in the web preset, as a check named `download`, on the page's folder, with the 15 MB limit.
- **Its own cases** are in `tests/contracts/Chapter24Tests.cpp`, which run it on small pages of their own, each planted to catch a mistake the script could make.
- **Shown in a browser:** the browser's network log, from a fresh load with its cache off, lists nothing from later before the title's first frame.

**The pictures' copies.** The paintings come to about 155 MB as delivered, so the browser gets smaller copies of them, in the folder assets/web/pictures, beside the full ones in `assets/pictures`, committed with them. A script in the project makes every copy from its full picture, using only what's on this computer or in `third_party` already, such as Python with Pillow, and adding no library without the owner's OK, as `AGENTS.md` says. Run again, it makes the same copies, byte for byte, and a check in CTest, in the web preset, makes them again in the build folder and finds them so, which shows the committed copies are the script's, from the pictures as they are now.

- **A form the browser decodes itself:** each copy is a PNG, a WebP or a JPEG, which every browser decodes itself, named as its picture is, by `screen::PICTURES`, with its form's ending, .png, .webp or .jpg, so the copy of `enemies/pale_crawler` is enemies/pale_crawler.webp, say. Each picture has one copy, and the folder holds nothing else.
- **Its size** keeps its picture's shape: half its width and half its height, but for the title's picture and the caves', which fill the screen, at the game's own size, 1280 by 720.

| Picture | As delivered | Its copy |
|---|---|---|
| The caver | 1024 x 1536 | 512 x 768 |
| An enemy | 1024 x 1024 | 512 x 512 |
| A card's | 1024 x 768 | 512 x 384 |
| A cave | 1536 x 864 | 1280 x 720 |
| The title's | 1536 x 864 | 1280 x 720 |

- **Its background** is its picture's: a copy of a picture cut out of its background can be transparent, so it's a PNG or a WebP with an alpha channel, and a copy of a picture painted to its edges can't be, with no alpha channel, nor PNG's tRNS, at all.
- **In the browser,** the game draws each copy where it draws its picture on Windows, by the same name: the canvas asks `platform::loadPicture()` for the picture, and in a browser the platform gives it the copy, which the browser decoded, as "The Assets" says, so the game needs no decoder of its own for the copies' forms.

**What comes later.** Everything the title doesn't need comes as it's needed, by the same names as on Windows, so no screen changes for it, as `docs/PLATFORM.md` says:

- **The music** comes place by place: the title's first, once the title shows, since the first click needs it, and each other place's as the hero comes to it, no sooner than the place before it, so the page never fetches every place's music at once.
- **The pictures** come as they're first drawn, or just before, and pictures not shown are let go, since a phone can't spare the memory.
- How the drawing layer and the sound do this, the same on Windows and in a browser, is "The Assets", below.
- **Shown in a browser:** the network log, through a run from the title to the boss, shows each place's music fetched as this says; and the browser's own record of the page's memory, in its task manager or its tools, shows the memory falling back as screens of pictures are left, in a phone-sized window, through the same run.

## The Assets

`src/platform/Assets.h`, a shared header, is the one way the rest of the game reaches its pictures, sounds and music, by their paths in the assets folder, as the header says: `platform::assetReady()`, whether one is ready; `platform::wantAsset()`, asking for one; and `platform::loadPicture()`, a picture decoded, or nullptr if it isn't ready, having asked for it, or can't be read, which the caller frees. On Windows every asset is ready, and a picture is read from its PNG. In a browser an asset is ready once it has arrived, and a picture comes from its smaller copy, which the browser decoded, so the game needs no decoder of its own. The platform gives both sides, the browser's being the web's. From Chapter 25, Node has no page, so the programs that run there and reach the assets are given Windows' side, the runner reaches none and is given neither, and the page alone is given the browser's, as "The Pictures in Node" in `docs/SAME.md` says. The drawing layer and the sound use it as follows, made by a builder of their own before the web's build, as the owner decided, in `docs/WEB-CHANGES.md`:

- **The drawing layer reads every picture through `platform::loadPicture()`,** and opens no picture's file itself. A picture it couldn't load, because it wasn't ready or couldn't be read, is drawn as missing, as `Canvas.h` draws one, and tried again the next time it's drawn, so one that arrives later, or a file put in its place, is drawn from then on.
- **A picture not drawn for a while is let go:** one the canvas hasn't drawn in any of the 600 frames before this one, a frame being what its `startFrame()` starts, about ten seconds at 60 frames a second, is let go, with everything the canvas made from it, and read again through `platform::loadPicture()` the next time it's drawn.
- **The sound reaches every file through the assets:** it asks for every cue's file as it's made, and opens each once it's ready, a cue not yet open being silent. It asks for a place's music ahead, as soon as the mood names the place before it, the title's as the sound is made, so it's there when the hero arrives. It opens a place's four layers together, once all four are ready, and until then that place's music is silent, while its ambience and the lamp play on; once open, they start together, fading in, as a new place's music does. It looks for what has become ready as the mood is set and as cues are played, so nothing waits.
- **On Windows,** every asset is ready, so the sound opens every file as it's made, and `MixerSound::missing()` says which won't play at once, as before; and the canvas draws every picture as before. Windows plays exactly as it did.
- **The screens** draw and play by name, through the Canvas and the Sound, and never reach the assets themselves: the include check holds them to that.
- **Shown:** on Windows, by the contract's tests, as "The Tests" says; in a browser, as "What comes later" says, and by a picture drawn as missing, then as itself, when the network is slowed so it comes late.

## The Saves

In a browser, the game's two saves, `run.txt` and `settings.txt`, and from Chapter 30 a third, `expeditions.txt`, the expedition log, are entries in the page's local storage, as `docs/PLATFORM.md` says, behind `src/platform/Saves.cpp`, through the same functions as on Windows, each written as it's asked for, as `docs/SHIP.md` says.

- **Kept apart:** each entry's key is the saves folder and the save's name, joined by a slash, and `savesFolder()` gives wickdown in a browser, so the run is kept under wickdown/run.txt, the volumes under wickdown/settings.txt, and from Chapter 30 the expedition log under wickdown/expeditions.txt. Another page from the same site, which shares the page's storage, the sister game among them, never reads or writes these, and the game reads, writes and clears no other entry.
- **The text** is kept exactly: what's saved is read back byte for byte, line breaks among them.
- **Whole or not at all:** an entry that can't be written, as when the browser's storage is full or turned off, leaves the one before it as it was, and `saveText()` says what went wrong, which the title and the run's screens show, as on Windows. Storage that can't be read at all gives no save, and the game starts as it does the first time.
- **Shown in a browser:** a run played for a few choices, the page reloaded, and the run carried on from the title, at the same place, with the same health and silver; and the browser's tools, which list the page's storage, show the two entries, and from Chapter 30 the expedition log's once an expedition has ended, and no others.

## The First Click and the Full Screen

A browser lets a page start its sound, and go full screen, only while it handles a person's click or key. SDL hands the game each event later, as the next frame comes, and that's outside the browser's handling of it.

- **Sound from the first click:** the first click or key on the title, which lights the lamp, starts the sound, and the title's music comes in from it, as `docs/PLATFORM.md` says. It's never silent until a second click.
- **Full screen from the button:** a click on the title's Full Screen button fills the screen at that click, and the next click on it leaves full screen. The browser's own ways of leaving it, such as Escape, do what they do there, and the button switches back to filling the screen at the next click after.
- How the platform and the page meet a browser's rule is the builder's, inside what's the web's.
- **Shown in a browser:** heard, from the first click; the page's audio running, as the browser's tools report, after the first click and not before; and the page filling the screen at the first click on Full Screen, and leaving it at the next.

## The Window's Size

The page fills the window, so its size in pixels changes with the window's, and with a phone turned. Each time it does, the platform tells the app, with `App::resize()`, before the next frame is drawn at it, as it does on Windows when SDL sends `SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED`, so the note to turn the phone appears and goes as `docs/PLATFORM.md` says. The sizes are the window's own pixels, as SDL gives them, so a phone's sharp screen is drawn at its own pixels.

- **Shown in a browser:** in the browser's device mode, a window of 390 by 844 shows only the note, and turned to 844 by 390 shows the title again, with nothing lit; and a computer's window made narrow, then wide again, does the same.

## Closing

A page can't quit, as `docs/PLATFORM.md` says, so in a browser the main callbacks never end the program, not even when SDL says the window is closing, with `SDL_EVENT_QUIT`. The page goes when its tab is closed or it's reloaded, and every save was written whole as it was made, so nothing waits for the end. On Windows the close button closes the game, as before.

## What's the Web's

The web's build takes the shared code as it is. It changes only what's the web's:

- **The platform's browser side,** in `src/platform`: the browser's answer to `platform::inBrowser()`, which is true in every build made with Emscripten, and how the platform does in a browser what its headers say. The browser's side of the assets, in `Assets.h`, is the web's too, as "The Assets" says. The platform's headers, `App.h`, `Window.h`, `Saves.h` and `Pointer.h`, and the shared `Browser.h` and `Assets.h`, are what the rest of the game uses, so the web adds to what they say, if it must, and never changes it. Only the platform may test what the program is built for, as with Emscripten's own name for itself, and only for its browser side, since that needs Emscripten's own functions, which no Windows build has: outside `src/platform`, no file of code does, as `docs/PLATFORM.md` says, and every part but the platform is the same code in both builds.
- **The web's presets and build settings:** the `web` presets, the web's own branches of the CMakeLists.txt files, which no Windows build reads, and the web's steps in `.\check.ps1`. Where the include check needs to allow Emscripten's own headers, it allows them in the platform only.
- **The page:** its source, and how it shows the download and fills the window.
- **The scripts and the copies of the assets:** the measuring script, the pictures' script and their checks; the copies in assets/web/pictures; and a script to serve the page on this computer, if the builder wants one.
- **The documents of these:** the platform's README, the commands in `AGENTS.md`, the handover, the decisions and the map.

**What the web reaches the rest of the game through.** The web reaches the game, and the game reaches the web, only through these:

- `platform::inBrowser()`, which the game and the platform already ask;
- the assets, `src/platform/Assets.h`, through which alone the drawing layer and the sound reach the pictures, sounds and music;
- the platform's headers, whose browser side the web gives, behind the same declarations, among them the App that SDL's main callbacks run, with its `App::resize()`;
- the folders the game reads its files from, as the game's CMakeLists.txt names them: `DATA_DIR`, `FONT_DIR`, `PICTURES_DIR` and `ASSETS_DIR`, which in the web's build are folders in the page's own files, where the page puts what it has fetched, by the names that `screen::PICTURES`, `sound::CUES` and the music's files have on Windows;
- and SDL, Emscripten's, which every part uses as it does on Windows.

**A change anywhere else isn't the web's to make.** When the web needs one, in the rules, the content, the screens, the drawing layer, the sound, the game, the runner, the tests, the data, the assets as delivered or the contract, the builder doesn't make it. It writes it up in `docs/WEB-CHANGES.md`, with what the change is, file by file; why it's needed, by which rule of this file or of `docs/PLATFORM.md`; how it showed the need, with what was run or seen and the words or numbers it gave, so the owner can see it again; and what the web does meanwhile. The owner decides, and their answer goes under it. A rule of this file that can't be met without a change the owner hasn't decided is left unmet, saying so, rather than met by a change that isn't the web's.

## What It's Judged By

The builder is judged by what the build does, not by how it's made:

1. **The title within the limit, measured:** the download check passes in the web preset, and the browser's network log shows nothing from later before the title's first frame.
2. **A run played from the title to the boss,** in a browser: a new expedition, down the map, through its fights and places, to the boss's fight.
3. **A run saved, the page reloaded, and the run carried on,** in a browser, as "The Saves" says.
4. **Sound from the first click, and full screen from the button,** in a browser, as "The First Click and the Full Screen" says.
5. **The note to turn in a tall window,** in a browser, as "The Window's Size" says.
6. **The Windows build exactly as it was, with the one command passing:** `.\check.ps1` passes, every preset, the web's among them; the Windows builds compile the same files with the same settings as before the web's work, which the builder shows by comparing their compile commands from before and after; and the game on Windows plays as before.

The builder's report says, for each of these, and for each rule above that only a browser can show, what was done to show it and what it showed, and lists what's written up in `docs/WEB-CHANGES.md`.

## The Tests

The contract's tests are in `tests/contracts/Chapter24Tests.cpp`, with their helpers. They check the pictures' copies against the list in `src/screen/Pictures.h`: a copy for each picture, in a form the browser decodes itself, at its size, with its background, and nothing else in their folder. And they run the measuring script on small pages of their own, made in the build folder, each planted to catch a mistake: a page at its limit, and one a byte over; a file that shrinks as a server sends it; files in later, and files that only look as though they are; files at any depth; the 15 MB limit, unless another is given; and folders that are no page.

The assets' tests are what can be reached of "The Assets" on Windows. In `tests/contracts/Chapter24AssetTests.cpp`: every asset the game opens, and one that isn't there, is ready, and asking for one changes nothing; and no picture is given for a name with no PNG, or for a file that isn't one. In the real canvas's harness, `tests/canvas/CanvasAssetTests.cpp`, which can free what it's given with SDL: a picture of each kind comes decoded, at its file's size, with its pixels as saved; a picture the canvas couldn't load is drawn once its file is there, the next frame; and a picture not drawn in 600 frames is let go and read again, which a file taken away after its first drawing shows, still drawn after 599 frames without it, and missing after 600. Until the shared builder writes the assets, stand-ins in the platform answer for them, so these fail, as they should, and the stand-ins go once the real ones are written.

What only a browser can show, the builder shows, as each rule above says, and then the owner, by hand, on a computer and a phone.
