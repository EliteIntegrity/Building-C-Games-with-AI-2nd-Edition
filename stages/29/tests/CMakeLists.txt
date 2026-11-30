# The tests: a console program of doctest tests, the contracts among them; a
# second, of the book's own Chapter 6, 7, 8, 11, 12, 14, 16, 20, 23, 24, 25
# and 26 tests; a third, from Chapter 15, the real canvas's harness; the runner
# check, which replays the records; and a check of each standing order in
# AGENTS.md that a machine can check: the include check, the length check,
# the test file check, the whole numbers check, the contract check, the
# drawing check, from Chapter 21, the picture check, from Chapter 22, the
# docs check, with its own tests, and from Chapter 22's review, the views
# and saves check, and from Chapter 25, the same-order check, and from
# Part 5's review, the long job's own tests.
# Each check is a CMake script, but the long job's, a PowerShell one, and
# CTest runs them all.

# doctest is one header, which the tests include as "doctest/doctest.h".
# SYSTEM keeps the warnings in other people's code out of ours.
add_library(doctest INTERFACE)
target_include_directories(doctest SYSTEM INTERFACE
    "${PROJECT_SOURCE_DIR}/third_party")

# The contracts, in contracts/, are the owner's. Our own tests, of what the
# contracts don't reach, are in engine/, and from Chapter 15, those of the
# screens, drawn on the recording canvas, in screen/, whose folders list
# their own files
add_executable(tests
    contracts/TestMain.cpp
    contracts/TestHelpers.h
    contracts/TestHelpers.cpp
    contracts/EventCheck.cpp
    contracts/PartCheck.h
    contracts/PartCheck.cpp
    contracts/DataHelpers.h
    contracts/DataHelpers.cpp
    contracts/Chapter11Helpers.h
    contracts/Chapter11Helpers.cpp
    contracts/Chapter11Catalog.cpp
    contracts/Chapter12Helpers.h
    contracts/Chapter12Helpers.cpp
    contracts/Chapter12Catalog.cpp
    contracts/Chapter14Helpers.h
    contracts/Chapter14Helpers.cpp
    contracts/Chapter16Helpers.h
    contracts/Chapter16Helpers.cpp
    contracts/Chapter16Catalog.cpp
    contracts/Chapter16Checks.cpp
    contracts/Chapter16Streams.cpp
    contracts/Chapter16DataHelpers.h
    contracts/Chapter16DataHelpers.cpp
    contracts/Chapter16TakeBackHelpers.h
    contracts/Chapter16TakeBackHelpers.cpp
    contracts/RecordingCanvas.h
    contracts/RecordingCanvas.cpp
    contracts/RecordingWrap.cpp
    contracts/CallText.cpp
    contracts/TextCheck.h
    contracts/TextCheck.cpp
    contracts/RecordingSound.h
    contracts/RecordingSound.cpp
    contracts/SoundFiles.h
    contracts/SoundFiles.cpp
    contracts/PictureFiles.h
    contracts/PictureFiles.cpp
    contracts/Chapter23Helpers.h
    contracts/Chapter23Helpers.cpp
    contracts/Chapter24Helpers.h
    contracts/Chapter24Helpers.cpp
    contracts/Chapter25Helpers.h
    contracts/Chapter25Helpers.cpp
    contracts/Chapter26Helpers.h
    contracts/Chapter26Helpers.cpp
    contracts/Chapter27Helpers.h
    contracts/Chapter27Helpers.cpp
    contracts/Chapter27Count.cpp
    contracts/Chapter05Tests.cpp
    contracts/Chapter06Tests.cpp
    contracts/Chapter06TurnTests.cpp
    contracts/Chapter07Tests.cpp
    contracts/Chapter07EffectTests.cpp
    contracts/Chapter07EnemyTests.cpp
    contracts/Chapter07LampTests.cpp
    contracts/Chapter07RecordTests.cpp
    contracts/Chapter08Tests.cpp
    contracts/Chapter08FileTests.cpp
    contracts/Chapter08CardTests.cpp
    contracts/Chapter08EffectTests.cpp
    contracts/Chapter08EnemyTests.cpp
    contracts/Chapter08FingerprintTests.cpp
    contracts/Chapter11StatusTests.cpp
    contracts/Chapter11DamageTests.cpp
    contracts/Chapter11EffectTests.cpp
    contracts/Chapter11CardTests.cpp
    contracts/Chapter11MomentTests.cpp
    contracts/Chapter11FindTests.cpp
    contracts/Chapter11FindFileTests.cpp
    contracts/Chapter11CardFieldTests.cpp
    contracts/Chapter11EffectFieldTests.cpp
    contracts/Chapter11FingerprintTests.cpp
    contracts/Chapter12RngTests.cpp
    contracts/Chapter12PlanTests.cpp
    contracts/Chapter12ChanceTests.cpp
    contracts/Chapter12RuleTests.cpp
    contracts/Chapter12CallTests.cpp
    contracts/Chapter12EnemyTests.cpp
    contracts/Chapter12FileTests.cpp
    contracts/Chapter12EffectFieldTests.cpp
    contracts/Chapter12FingerprintTests.cpp
    contracts/Chapter14Tests.cpp
    contracts/Chapter14PartTests.cpp
    contracts/Chapter14IntentionTests.cpp
    contracts/Chapter14SourceTests.cpp
    contracts/Chapter14DevTests.cpp
    contracts/Chapter14RecordTests.cpp
    contracts/Chapter15Tests.cpp
    contracts/Chapter15WrapTests.cpp
    contracts/Chapter15SpanTests.cpp
    contracts/Chapter15PictureTests.cpp
    contracts/Chapter16MapTests.cpp
    contracts/Chapter16RunTests.cpp
    contracts/Chapter16FightTests.cpp
    contracts/Chapter16RewardTests.cpp
    contracts/Chapter16CampTests.cpp
    contracts/Chapter16TraderTests.cpp
    contracts/Chapter16DiscoveryTests.cpp
    contracts/Chapter16SightTests.cpp
    contracts/Chapter16RecordTests.cpp
    contracts/Chapter16DataTests.cpp
    contracts/Chapter16SoakTests.cpp
    contracts/Chapter16FileTests.cpp
    contracts/Chapter16MendedTests.cpp
    contracts/Chapter16TuningFileTests.cpp
    contracts/Chapter16DiscoveryFileTests.cpp
    contracts/Chapter16OutcomeFileTests.cpp
    contracts/Chapter16FingerprintTests.cpp
    contracts/Chapter16TakeBackTests.cpp
    contracts/Chapter20CueTests.cpp
    contracts/Chapter20MoodTests.cpp
    contracts/Chapter20SoundTests.cpp
    contracts/Chapter20MixerTests.cpp
    contracts/Chapter21ListTests.cpp
    contracts/Chapter21FileTests.cpp
    contracts/Chapter21FitTests.cpp
    contracts/Chapter23Tests.cpp
    contracts/Chapter24Tests.cpp
    contracts/Chapter24AssetTests.cpp
    contracts/Chapter25Tests.cpp
    contracts/Chapter25OrderTests.cpp
    contracts/Chapter26Tests.cpp
    contracts/Chapter26RunTests.cpp
    contracts/Chapter26BatchTests.cpp
    contracts/Chapter27Tests.cpp
    contracts/Chapter27JudgeTests.cpp
    contracts/Chapter28Helpers.h
    contracts/Chapter28Helpers.cpp
    contracts/Chapter28Tests.cpp
    contracts/Chapter28TellTests.cpp
    contracts/Chapter28BotTests.cpp
    contracts/Chapter29CanvasTests.cpp
    engine/StarterFightTests.cpp
    engine/SavedFightTests.cpp
    engine/DesignCardTests.cpp
    engine/EventLineTests.cpp
    engine/ProblemTextTests.cpp
    engine/RunPlaceTests.cpp
    engine/RecordVersionTests.cpp
    engine/RunnerCheckTests.cpp
    engine/BotCountTests.cpp
    engine/BatchTests.cpp
    engine/BalanceTests.cpp
    engine/BotGearTests.cpp
    engine/ColdTests.cpp
    engine/MendedTests.cpp
    engine/ShowHelpers.h
    engine/ShowHelpers.cpp
    engine/ShowTests.cpp
    engine/SameOrderCheckTests.cpp
    engine/JournalTests.cpp
    engine/ToldTests.cpp
    engine/BotRulesTests.cpp
    platform/SavesTests.cpp
    platform/PointerTests.cpp
    sound/MixerSoundTests.cpp)

# From Chapter 15, the tests include the drawing layer's canvas too,
# src/screen/draw/Canvas.h, which is one header with nothing from SDL in
# it, found from src/ as every part's headers are, so they link no library
# for it: the recording canvas in contracts/ stands in for the real one.
# They draw the screens on it, so they link the screen part, but nothing
# else of the drawing layer. From Chapter 20, they include the sound part's
# shared headers, which hold nothing from SDL either, and link the sound
# part, to play its real sound into memory, with no speakers: the
# recording sound in contracts/ stands in for it everywhere else
# From Chapter 22's review, they include the platform's saves, Saves.h, and
# link the platform, to save and read back files, each test in a folder of
# its own under the system's temporary folder
# From Chapter 26, they link the bot, to try its rules and play runs with it,
# and from Chapter 28 the words part, to try its words and the Field Journal
target_link_libraries(tests PRIVATE
    rules content bot words screen sound platform doctest)
add_subdirectory(screen)

# The real sound plays through SDL3_mixer, which is built into the sound
# part, and through SDL, so SDL3.dll goes next to the tests too. From
# Chapter 24, in the browser's build, the tests are built for Node, and
# from Chapter 25 CTest runs them there, as on Windows, as docs/SAME.md says
add_dependencies(tests runtime_dlls)
add_test(NAME tests COMMAND tests)

# The golden records, and the real data files, which the tests read from the
# source folder, so every build replays the same records with the same data
target_compile_definitions(tests PRIVATE
    RECORDS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/records"
    DATA_DIR="${PROJECT_SOURCE_DIR}/data")

# From Chapter 20, the game's assets folder, whose sounds and music the
# tests check, and play into memory, and a folder in the build folder where
# they make assets folders of their own, with some of the files missing
target_compile_definitions(tests PRIVATE
    ASSETS_DIR="${PROJECT_SOURCE_DIR}/assets"
    SOUND_WORK_DIR="${CMAKE_CURRENT_BINARY_DIR}/sound_check")

# From Chapter 21, the game's pictures, in assets/pictures, whose files the
# tests check against the list in src/screen/Pictures.h
target_compile_definitions(tests PRIVATE PICTURES_DIR="${PICTURES_DIR}")

# From Chapter 24, the browser's build, as docs/WEB.md says: the pictures'
# copies for the browser, in assets/web/pictures, which the tests check
# against the same list; and the download check, CheckDownload.cmake, the
# measuring script, whose own cases run it with this CMake on small pages
# they make in the build folder. CTest runs the check itself, as download,
# on the page, in the web preset. The tests of the assets, platform/Assets.h,
# make a folder of their own in the build folder too
target_compile_definitions(tests PRIVATE
    WEB_PICTURES_DIR="${PROJECT_SOURCE_DIR}/assets/web/pictures"
    CMAKE_PROGRAM="${CMAKE_COMMAND}"
    DOWNLOAD_CHECK="${CMAKE_CURRENT_SOURCE_DIR}/CheckDownload.cmake"
    DOWNLOAD_WORK_DIR="${CMAKE_CURRENT_BINARY_DIR}/download_check"
    ASSETS_WORK_DIR="${CMAKE_CURRENT_BINARY_DIR}/assets_check")

# The book's own Chapter 6, 7, 8, 11, 12, 14, 16, 20, 23, 24, 25 and 26
# tests, from its repository, as a second check on the game. Our contract was
# written apart from the book's, so the copies in book/ are changed only
# where the two name things differently or chose different conventions.
# They use the helpers in contracts/, and book/ has the ones of the book's
# they lack, and from Chapter 16, the ones that put the book's front of a
# run, of the sound, from Chapter 23 of the title and the card table, and
# from Chapter 25 of the dev screen, into our words. From Chapter 16, they
# read the expedition log from the run's end screen, so they link the
# screen part, and from Chapter 20, they ask the sound part's moods, so they
# link the sound part. From Chapter 23, they draw the title and the card
# table, and from Chapter 25 the dev screen, on the recording canvas, with
# the recording sound, as ours do. From Chapter 26, they play runs with the
# bot, so they link the bot part. Nothing plays, but SDL3.dll goes next to
# them too, as it does next to tests.exe
add_executable(book_tests
    contracts/TestMain.cpp
    contracts/TestHelpers.h
    contracts/TestHelpers.cpp
    contracts/EventCheck.cpp
    contracts/PartCheck.h
    contracts/PartCheck.cpp
    contracts/DataHelpers.h
    contracts/DataHelpers.cpp
    contracts/RecordingCanvas.h
    contracts/RecordingCanvas.cpp
    contracts/RecordingWrap.cpp
    contracts/CallText.cpp
    contracts/RecordingSound.h
    contracts/RecordingSound.cpp
    book/TestHelpers.h
    book/TestHelpers.cpp
    book/SoundHelpers.h
    book/SoundHelpers.cpp
    book/ScreenHelpers.h
    book/ScreenHelpers.cpp
    book/Chapter06Tests.cpp
    book/Chapter07Tests.cpp
    book/Chapter08Tests.cpp
    book/Chapter11Tests.cpp
    book/Chapter11DataTests.cpp
    book/Chapter12Tests.cpp
    book/Chapter12DataTests.cpp
    book/Chapter12UndoTests.cpp
    book/Chapter14Tests.cpp
    book/Chapter16DataTests.cpp
    book/Chapter16MapTests.cpp
    book/Chapter16PlaceTests.cpp
    book/Chapter16RunTests.cpp
    book/Chapter20SoundTests.cpp
    book/Chapter23Tests.cpp
    book/Chapter24Tests.cpp
    book/Chapter25Tests.cpp
    book/Chapter26Tests.cpp)
target_link_libraries(book_tests PRIVATE
    rules content bot screen sound doctest)
add_dependencies(book_tests runtime_dlls)
add_test(NAME book_tests COMMAND book_tests)

# The book's golden record, which its Chapter 7 test makes the first time it
# runs, and replays every time after. It's kept in book/records, apart from
# ours. Its starting catalog and deck come from the real data files, as ours
# do
target_compile_definitions(book_tests PRIVATE
    RECORDS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/book/records"
    DATA_DIR="${PROJECT_SOURCE_DIR}/data")

# From Chapter 15, the real canvas's harness, which checks the canvas the
# game draws with, with no window: it runs the contract's checks of
# measuring and wrapping, in contracts/TextCheck.h, on the real canvas, since
# its wrapping is its own, and reads back what it draws on a surface with
# SDL's software renderer. Its own files are in canvas/, and it uses the
# recording canvas's helpers, which TextCheck.cpp does too. It writes a
# picture of its own in the build folder, for the canvas to draw. From
# Chapter 21, it also reads every picture in src/screen/Pictures.h's list
# from the game's pictures, with SDL, to check its pixels, and from
# playtest 4, draws text in a window twice the game's size, to check it's
# drawn from the font at that size. From Chapter 24, it reads pictures
# through the platform's assets, platform/Assets.h, as the canvas does, and
# checks when the canvas tries a missing picture again and lets one go. From
# Chapter 29, it checks the canvas's tinted pictures, rounded boxes and
# glows too, as the contract says them, and how well it draws them
add_executable(canvas_tests
    contracts/TestMain.cpp
    contracts/RecordingCanvas.h
    contracts/RecordingCanvas.cpp
    contracts/RecordingWrap.cpp
    contracts/CallText.cpp
    contracts/TextCheck.h
    contracts/TextCheck.cpp
    canvas/CanvasHelpers.h
    canvas/CanvasHelpers.cpp
    canvas/CanvasTextTests.cpp
    canvas/CanvasDrawTests.cpp
    canvas/CanvasPictureFileTests.cpp
    canvas/CanvasScaleTests.cpp
    canvas/CanvasAssetTests.cpp
    canvas/CanvasKeptTests.cpp
    canvas/CanvasTurnTests.cpp
    canvas/CanvasShapeTests.cpp
    canvas/CanvasLookTests.cpp)
target_link_libraries(canvas_tests PRIVATE screen_draw doctest SDL3::SDL3)
target_compile_definitions(canvas_tests PRIVATE
    FONT_DIR="${FONT_DIR}"
    PICTURES_DIR="${PICTURES_DIR}"
    WORK_DIR="${CMAKE_CURRENT_BINARY_DIR}/canvas_check")
add_dependencies(canvas_tests runtime_dlls)
add_test(NAME canvas_tests COMMAND canvas_tests)

# Checks every #include in src/ and tests/ against the table in AGENTS.md.
add_test(NAME includes
    COMMAND "${CMAKE_COMMAND}" "-DROOT=${PROJECT_SOURCE_DIR}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/CheckIncludes.cmake")

# Replays every record in records/ with the runner, to its hash, and
# checks the code the runner exits with and what it prints. It writes
# records of its own in the build folder. From Chapter 24, in the browser's
# build, the runner is run in Node, by the launcher beside it, below, so
# every golden record replays in Node to the hash it has on Windows
if(EMSCRIPTEN)
    if(CMAKE_HOST_WIN32)
        set(runner_program "${CMAKE_BINARY_DIR}/runner.cmd")
    else()
        set(runner_program "${CMAKE_BINARY_DIR}/runner.sh")
    endif()
else()
    set(runner_program "$<TARGET_FILE:runner>")
endif()
add_test(NAME runner
    COMMAND "${CMAKE_COMMAND}" "-DRUNNER=${runner_program}"
        "-DRECORDS=${CMAKE_CURRENT_SOURCE_DIR}/records"
        "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/runner_check"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/CheckRunner.cmake")

# From Chapter 25, the same game on Windows and in Node, as docs/SAME.md
# says. The contract's cases run the same-order check, CheckSameOrder.cmake,
# and the no-decoder check, CheckNoDecoder.cmake, on small trees and files
# they make in the build folder, and the runner check, with this build's
# runner, on copies of the records, so the tests are built after the
# runner. CTest runs the same-order check itself, as same_order, in every
# preset, and the no-decoder check, as no_decoder, on the page, in the
# web's, below
target_compile_definitions(tests PRIVATE
    SAME_ORDER_CHECK="${CMAKE_CURRENT_SOURCE_DIR}/CheckSameOrder.cmake"
    NO_DECODER_CHECK="${CMAKE_CURRENT_SOURCE_DIR}/CheckNoDecoder.cmake"
    RUNNER_CHECK="${CMAKE_CURRENT_SOURCE_DIR}/CheckRunner.cmake"
    RUNNER_PROGRAM="${runner_program}"
    SAME_WORK_DIR="${CMAKE_CURRENT_BINARY_DIR}/same_check")
add_dependencies(tests runner)

# From Chapter 26, the bot and the runner's batches, as docs/BOT.md says.
# The contract's cases run the include check on small trees of the bot's,
# and the runner's batch command, with this build's runner, as above, in
# folders of their own in the build folder, and hold the batch of the first
# ten seeds to the golden batch in batches/
target_compile_definitions(tests PRIVATE
    INCLUDE_CHECK="${CMAKE_CURRENT_SOURCE_DIR}/CheckIncludes.cmake"
    BATCHES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/batches")

# From Chapter 25, checks that nothing that decides a game, in src/rules,
# src/content, src/runner and src/bot, uses what two standard libraries may
# order differently, or std::shuffle, as "The Traps" in docs/SAME.md says.
add_test(NAME same_order
    COMMAND "${CMAKE_COMMAND}" "-DROOT=${PROJECT_SOURCE_DIR}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/CheckSameOrder.cmake")

# Checks that no line of code is over 80 characters, and no file of code is
# over 500 lines.
add_test(NAME lengths
    COMMAND "${CMAKE_COMMAND}" "-DROOT=${PROJECT_SOURCE_DIR}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/CheckLengths.cmake")

# Checks that every C++ file in tests/ is in its test program. It reads
# what each is built from in test_files.cmake, which is written as the
# build files are, once every program's files are known
set(builtFrom "set(BUILT_FROM \"${CMAKE_CURRENT_SOURCE_DIR}\")\n")
string(APPEND builtFrom
    "set(BUILT_tests \"$<TARGET_PROPERTY:tests,SOURCES>\")\n"
    "set(BUILT_book_tests \"$<TARGET_PROPERTY:book_tests,SOURCES>\")\n"
    "set(BUILT_canvas_tests \"$<TARGET_PROPERTY:canvas_tests,SOURCES>\")\n")
file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/test_files.cmake"
    CONTENT "${builtFrom}")
add_test(NAME test_files
    COMMAND "${CMAKE_COMMAND}" "-DROOT=${PROJECT_SOURCE_DIR}"
        "-DBUILT=${CMAKE_CURRENT_BINARY_DIR}/test_files.cmake"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/CheckTestFiles.cmake")

# Checks that there's no float or double in the rules.
add_test(NAME whole_numbers
    COMMAND "${CMAKE_COMMAND}" "-DROOT=${PROJECT_SOURCE_DIR}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/CheckWholeNumbers.cmake")

# Checks every contract file, the tests in contracts/, the shared headers
# and docs/DATA.md, against contracts.sha256, the list of their hashes as
# the owner last committed them.
add_test(NAME contracts
    COMMAND "${CMAKE_COMMAND}" "-DROOT=${PROJECT_SOURCE_DIR}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/CheckContracts.cmake")

# From Chapter 15, checks that only the drawing layer draws: that no screen
# outside it, and nothing in the game program or the sound, calls SDL's
# drawing or text functions.
add_test(NAME drawing
    COMMAND "${CMAKE_COMMAND}" "-DROOT=${PROJECT_SOURCE_DIR}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/CheckDrawing.cmake")

# From Chapter 22's review, checks that the screens and the game see a run
# and a fight only through their Views, calling no state(), and that only
# the platform reads and writes files, with none of SDL's file functions or
# the standard library's file streams in the game, the screens outside the
# drawing layer, or the sound. From Chapter 24, it checks too that only the
# platform reads a picture, with none of SDL's picture functions in any of
# them, the drawing layer among them.
add_test(NAME views
    COMMAND "${CMAKE_COMMAND}" "-DROOT=${PROJECT_SOURCE_DIR}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/CheckViews.cmake")

# From Chapter 21, checks every file among the game's pictures, in
# assets/pictures, against the art orders: that each is a PNG named as the
# orders name a picture, after a card, an enemy or a cave the data has, at
# its kind's size, and that a figure cut out of its background can be
# transparent; and that every card, enemy and cave has its picture.
add_test(NAME pictures
    COMMAND "${CMAKE_COMMAND}" "-DROOT=${PROJECT_SOURCE_DIR}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/CheckPictures.cmake")

# From Chapter 22, the docs check's own tests, in DocsCheckTests.cmake:
# cases that plant faults in small trees of their own, which they make in
# the build folder, and say what the check must report of each.
add_test(NAME docs_check
    COMMAND "${CMAKE_COMMAND}"
        "-DCHECK=${CMAKE_CURRENT_SOURCE_DIR}/CheckDocs.cmake"
        "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/docs_check"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/DocsCheckTests.cmake")

# and the docs check itself, which holds the project's documents to the
# rules in docs/DOCS.md, and its map, docs/MAP.md, to the code.
add_test(NAME docs
    COMMAND "${CMAKE_COMMAND}" "-DROOT=${PROJECT_SOURCE_DIR}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/CheckDocs.cmake")

# From Part 5's review, the long job's own tests, in LongJobTests.ps1, which
# play a few of tools/longjob.ps1's batches with this build's runner, in a
# folder of their own in the build folder, and plant what the job must
# catch, as docs/LONGJOB.md says. Only on Windows, since the job copies and
# plays runner.exe, where the browser's build has a runner for Node
if(NOT EMSCRIPTEN)
    add_test(NAME longjob
        COMMAND powershell -NoProfile -ExecutionPolicy Bypass
            -File "${CMAKE_CURRENT_SOURCE_DIR}/LongJobTests.ps1"
            -Runner "$<TARGET_FILE:runner>"
            -Work "${CMAKE_CURRENT_BINARY_DIR}/longjob_check")
endif()

# From Chapter 24, the browser's build's own settings and checks, which
# from Part 4's review are in WebChecks.cmake, as this file grew too long
include(WebChecks.cmake)
