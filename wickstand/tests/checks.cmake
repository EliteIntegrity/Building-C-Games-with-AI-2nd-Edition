# What CTest runs: the tests, the checks of the code itself, the check of
# the replay tool and of the same run on Windows and in Node, the check of
# the batch tool against a frozen run, the long job's check tried, and
# base's guard against fast math tried. CMakeLists.txt includes it once
# every program is made, so it shares that file's folders, settings and
# programs.
#
# CTest runs the tests, and five checks of the code itself, each a CMake
# script in tests: the check of borders and habits, which reads every file
# under src and in the bot's folder, tools/bot; the check of sizes, which
# reads every file of code; the check
# that every test file is built into the tests; the check that the
# contract's files are as tests/contract.txt lists them; and the check that
# docs/MAP.md is the map the files' first comments make. A sixth script
# checks the replay tool against the golden runs, a seventh, in the
# browser's build, that the golden runs replay the same on Windows and in
# Node, and an eighth that the batch tool plays a frozen run of the bot's
# as it was frozen, in every build. In the browser's build, a ninth runs
# the game's page's own script in Node, to see what its note says when
# the game starts and when it stops. Each check is also run on a few files
# with planted faults, to show that it finds every one of them, and on
# nothing, to show that it fails rather than pass on nothing. Last, base's
# guard against fast math is tried on a file built with each setting it
# must refuse.
# Some name their paths from the game's folder, as a person running a
# check by hand would, to show that that works too
enable_testing()
add_test(NAME tests COMMAND tests)

# The check of borders and habits, on src and the bot's folder, on its
# planted faults named in full and from the game's folder, and on docs,
# which holds no source, given as the parts and as the bot
add_test(NAME borders COMMAND "${CMAKE_COMMAND}"
    -D "SRC=${CMAKE_CURRENT_SOURCE_DIR}/src"
    -D "BOT=${CMAKE_CURRENT_SOURCE_DIR}/tools/bot"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/borders.cmake")
add_test(NAME borders-finds-faults COMMAND "${CMAKE_COMMAND}"
    -D "SRC=${CMAKE_CURRENT_SOURCE_DIR}/tests/borders/src"
    -D "BOT=${CMAKE_CURRENT_SOURCE_DIR}/tests/borders/bot"
    -D "EXPECT=${CMAKE_CURRENT_SOURCE_DIR}/tests/borders/expected.txt"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/borders.cmake")
add_test(NAME borders-from-a-relative-path COMMAND "${CMAKE_COMMAND}"
    -D SRC=tests/borders/src -D BOT=tests/borders/bot
    -D EXPECT=tests/borders/expected.txt -P tests/borders.cmake
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME borders-fails-on-nothing COMMAND "${CMAKE_COMMAND}"
    -D SRC=docs -P tests/borders.cmake
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME borders-fails-on-no-bot COMMAND "${CMAKE_COMMAND}"
    -D SRC=src -D BOT=docs -P tests/borders.cmake
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")

# The check of sizes, on every file of code, on its planted faults with a
# limit of 10 lines, so that a file too long can still be short, and on
# docs, which holds no code
add_test(NAME sizes COMMAND "${CMAKE_COMMAND}"
    -D "TOP=${CMAKE_CURRENT_SOURCE_DIR}"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/sizes.cmake")
add_test(NAME sizes-finds-faults COMMAND "${CMAKE_COMMAND}"
    -D TOP=tests/sizes -D MOST_LINES=10 -D EXPECT=tests/sizes/expected.txt
    -P tests/sizes.cmake
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME sizes-fails-on-nothing COMMAND "${CMAKE_COMMAND}"
    -D TOP=docs -P tests/sizes.cmake
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")

# The check that every test file is built into the tests, against the test
# program's own list of its test cases, on its planted faults against a
# planted list, and on docs, which holds no test file
add_test(NAME test-files COMMAND "${CMAKE_COMMAND}"
    -D "TESTS=${CMAKE_CURRENT_SOURCE_DIR}/tests"
    -D "PROGRAM=${tests_program}"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_files.cmake")
add_test(NAME test-files-finds-faults COMMAND "${CMAKE_COMMAND}"
    -D TESTS=tests/test_files -D LISTING=tests/test_files/listing.xml
    -D EXPECT=tests/test_files/expected.txt -P tests/test_files.cmake
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME test-files-fails-on-nothing COMMAND "${CMAKE_COMMAND}"
    -D TESTS=docs -D "PROGRAM=${tests_program}"
    -P tests/test_files.cmake
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")

# The check of the contract, against tests/contract.txt, on its planted
# faults, and against a planted list that names no file
add_test(NAME contract COMMAND "${CMAKE_COMMAND}"
    -D "TOP=${CMAKE_CURRENT_SOURCE_DIR}"
    -D "LIST=${CMAKE_CURRENT_SOURCE_DIR}/tests/contract.txt"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/contract.cmake")
add_test(NAME contract-finds-faults COMMAND "${CMAKE_COMMAND}"
    -D TOP=tests/contract -D LIST=tests/contract/list.txt
    -D EXPECT=tests/contract/expected.txt -P tests/contract.cmake
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME contract-fails-on-nothing COMMAND "${CMAKE_COMMAND}"
    -D TOP=tests/contract -D LIST=tests/contract/empty.txt
    -P tests/contract.cmake
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")

# The check of the replay tool, on the golden runs, on its planted faults,
# and on docs, which holds no record
add_test(NAME replay COMMAND "${CMAKE_COMMAND}"
    -D "RECORDS=${CMAKE_CURRENT_SOURCE_DIR}/tests/records"
    -D "PROGRAM=${replay_program}"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/replay.cmake")
add_test(NAME replay-finds-faults COMMAND "${CMAKE_COMMAND}"
    -D RECORDS=tests/replay/records -D "PROGRAM=${replay_program}"
    -D EXPECT=tests/replay/expected.txt -P tests/replay.cmake
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME replay-fails-on-nothing COMMAND "${CMAKE_COMMAND}"
    -D RECORDS=docs -D "PROGRAM=${replay_program}"
    -P tests/replay.cmake
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")

# The replay tool itself, run as a program, in Node too, where the tests
# can't start one: it refuses the record kept from version 0.4.0, saying
# why, both to replay it and to tally it, and it tallies a golden run.
# These read only what it prints, so the tests of the replay tool, on
# Windows, check how it ends
set(old_record tests/old_records/skip_to_the_first_ring-0.4.0.txt)
add_test(NAME replay-refuses-an-old-record COMMAND "${replay_program}"
    ${old_record} WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME replay-tally-refuses-an-old-record COMMAND
    "${replay_program}" --tally ${old_record}
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
set_tests_properties(replay-refuses-an-old-record
    replay-tally-refuses-an-old-record PROPERTIES PASS_REGULAR_EXPRESSION
    "is a record of version 0\\.4\\.0, but this is version")
add_test(NAME replay-tallies COMMAND "${replay_program}" --tally
    tests/records/stand_still.txt tests/records/skip_to_the_first_ring.txt
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
set_tests_properties(replay-tallies PROPERTIES PASS_REGULAR_EXPRESSION
    "seed 7: fell at 1:55, level 7\n.*helped by the dev screen: 1 skip\n")

# The check that a run is the same on Windows and in Node, in the browser's
# build: every golden run replayed a second at a time by the Windows
# builds' replay tools, Release's and Debug's, which check.cmd builds
# before the web's, and by the web's, in Node. In every build, the check
# runs on its planted faults, two folders of what replay tools printed,
# on one of those folders given twice, and on docs, which holds no record
if(EMSCRIPTEN)
    set(windows_builds "${CMAKE_CURRENT_SOURCE_DIR}/out/build")
    foreach(windows IN ITEMS release debug)
        add_test(NAME same-run-${windows} COMMAND "${CMAKE_COMMAND}"
            -D "RECORDS=${CMAKE_CURRENT_SOURCE_DIR}/tests/records"
            -D "FIRST=${windows_builds}/windows-${windows}/replay.exe"
            -D "SECOND=${replay_program}"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/same_run.cmake")
    endforeach()
endif()
add_test(NAME same-run-finds-faults COMMAND "${CMAKE_COMMAND}"
    -D RECORDS=tests/same_run/records -D FIRST=tests/same_run/first
    -D SECOND=tests/same_run/second -D EXPECT=tests/same_run/expected.txt
    -P tests/same_run.cmake
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME same-run-finds-one-tool-twice COMMAND "${CMAKE_COMMAND}"
    -D RECORDS=tests/same_run/records -D FIRST=tests/same_run/first
    -D SECOND=tests/same_run/../same_run/first
    -D EXPECT=tests/same_run/twice.txt -P tests/same_run.cmake
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME same-run-fails-on-nothing COMMAND "${CMAKE_COMMAND}"
    -D RECORDS=docs -D FIRST=tests/same_run/first
    -D SECOND=tests/same_run/second -P tests/same_run.cmake
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")

# The check of the batch tool, tests/batch.cmake: the bot plays seed 64,
# steering and taking its cards at random, until it falls at 2:32, into a
# folder of the build's own emptied first, and its summary and record must
# be the frozen ones in tests/batch/frozen, and its record replay to the
# frozen fingerprint, in every build, Windows's and Node's alike. It isn't
# built with AddressSanitizer. In every build, the check also runs on a
# planted folder of what a batch tool wrote, against the frozen run, and
# on docs, which holds no frozen run
if(NOT WICKSTAND_ASAN)
    add_test(NAME batch COMMAND "${CMAKE_COMMAND}"
        "-DPROGRAM=${batch_program}"
        "-DWORDS=--runs;1;--first;64;--cards;random"
        "-DOUT=${CMAKE_CURRENT_BINARY_DIR}/batch-check"
        "-DFROZEN=${CMAKE_CURRENT_SOURCE_DIR}/tests/batch/frozen"
        "-DREPLAY=${replay_program}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/batch.cmake")
endif()
add_test(NAME batch-finds-faults COMMAND "${CMAKE_COMMAND}"
    -D OUT=tests/batch/planted -D FROZEN=tests/batch/frozen
    -D "REPLAY=${replay_program}" -D EXPECT=tests/batch/expected.txt
    -P tests/batch.cmake
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME batch-fails-on-nothing COMMAND "${CMAKE_COMMAND}"
    -D OUT=tests/batch/planted -D FROZEN=docs
    -D "REPLAY=${replay_program}" -P tests/batch.cmake
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")

# The long job's check alone, which reads a job's folder and writes
# nothing, on a whole job of two seeds a batch, in parts of one, which
# needs no runs played, on a job of planted faults, and on docs, which
# holds no job. Each is run by Windows PowerShell, as longjob.cmd runs it
set(longjob_shell powershell -NoProfile -ExecutionPolicy Bypass -File)
add_test(NAME longjob-check COMMAND ${longjob_shell}
    "${CMAKE_CURRENT_SOURCE_DIR}/tools/longjob.ps1" -Check
    -Out "${CMAKE_CURRENT_SOURCE_DIR}/tests/longjob/good")
add_test(NAME longjob-check-finds-faults COMMAND ${longjob_shell}
    tools/longjob.ps1 -Check -Out tests/longjob/faults
    -Expect tests/longjob/expected.txt
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME longjob-check-fails-on-nothing COMMAND ${longjob_shell}
    tools/longjob.ps1 -Check -Out docs
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")

# The check of the game's page, tests/page.cmake, in the browser's build,
# whose Node runs the page's own script: on src/app/page.html, on it with
# a fault planted, which it must find, and on docs/MAP.md, which holds no
# script, where it must fail. Each writes the scripts it hands Node in a
# folder of its own in the build's
if(EMSCRIPTEN)
    set(page_check "${CMAKE_CURRENT_BINARY_DIR}/page-check")
    add_test(NAME page COMMAND "${CMAKE_COMMAND}"
        -D PAGE=src/app/page.html -D "NODE=${CMAKE_CROSSCOMPILING_EMULATOR}"
        -D "WORK=${page_check}/page" -P tests/page.cmake
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME page-finds-faults COMMAND "${CMAKE_COMMAND}"
        -D PAGE=src/app/page.html -D PLANT=ON
        -D "NODE=${CMAKE_CROSSCOMPILING_EMULATOR}"
        -D "WORK=${page_check}/planted" -P tests/page.cmake
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME page-fails-on-nothing COMMAND "${CMAKE_COMMAND}"
        -D PAGE=docs/MAP.md -D "NODE=${CMAKE_CROSSCOMPILING_EMULATOR}"
        -D "WORK=${page_check}/nothing" -P tests/page.cmake
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
    set_tests_properties(page-fails-on-nothing PROPERTIES WILL_FAIL TRUE)
endif()

# The check of the map, on the game's folder, on its planted faults, and on
# docs, which holds no code
add_test(NAME map COMMAND "${CMAKE_COMMAND}"
    -D "TOP=${CMAKE_CURRENT_SOURCE_DIR}"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/map.cmake")
add_test(NAME map-finds-faults COMMAND "${CMAKE_COMMAND}"
    -D TOP=tests/map -D EXPECT=tests/map/expected.txt -P tests/map.cmake
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME map-fails-on-nothing COMMAND "${CMAKE_COMMAND}"
    -D TOP=docs -P tests/map.cmake
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")

# The guards against fast math, tried. A file that includes base/exact.h
# is built once with each setting that takes shortcuts with fractions,
# given to it alone, as the check of settings above can't see, and each
# build must fail, by a guard's own words, as tests/exact/refused.cmake
# sees. The settings that a compiler names by a macro are the header's to
# refuse, so in the browser's build those are built without the launcher's
# check, with only its frozen cache. The rest, which Clang names by no
# macro, and EMCC_CFLAGS given as the build runs, are the launcher's to
# refuse. The file is built once more with the strictest exact setting,
# which must build, through the launcher. Each is built only by its test,
# never with the game
if(MSVC)
    set(exact_faults "/fp:fast" "/fp:contract")
    set(exact_unnamed "")
    set(exact_fine "/fp:strict")
else()
    set(exact_faults -ffast-math -Ofast -ffp-model=aggressive
        -ffinite-math-only "-fno-honor-nans -fno-honor-infinities")
    set(exact_unnamed -ffp-model=fast -ffp-contract=fast)
    set(exact_fine "-ffp-model=strict")
endif()
function(exact_trial name flags)
    add_library(${name} OBJECT EXCLUDE_FROM_ALL tests/exact/trial.cpp)
    separate_arguments(flags UNIX_COMMAND "${flags}")
    target_compile_options(${name} PRIVATE ${flags})
    target_include_directories(${name} PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/src")
endfunction()
function(exact_refused name)
    add_test(NAME ${name} COMMAND "${CMAKE_COMMAND}"
        "-DBUILD=${CMAKE_CURRENT_BINARY_DIR}" -DTARGET=${name} ${ARGN}
        -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/exact/refused.cmake")
endfunction()
foreach(flags IN LISTS exact_faults exact_unnamed exact_fine)
    string(TOLOWER "${flags}" id)
    string(REGEX REPLACE "[^a-z0-9]+" "-" id "${id}")
    string(REGEX REPLACE "^-|-$" "" id "${id}")
    if(flags IN_LIST exact_fine)
        exact_trial(exact-allows-${id} "${flags}")
        add_test(NAME exact-allows-${id} COMMAND "${CMAKE_COMMAND}"
            --build "${CMAKE_CURRENT_BINARY_DIR}" --target exact-allows-${id})
    else()
        exact_trial(exact-finds-${id} "${flags}")
        exact_refused(exact-finds-${id})
        if(EMSCRIPTEN AND flags IN_LIST exact_faults)
            set_target_properties(exact-finds-${id} PROPERTIES
                CXX_COMPILER_LAUNCHER
                "${CMAKE_COMMAND};-E;env;EM_FROZEN_CACHE=1")
        endif()
    endif()
endforeach()
if(EMSCRIPTEN)
    exact_trial(exact-finds-emcc-cflags "")
    exact_refused(exact-finds-emcc-cflags "-DEMCC_CFLAGS=-ffp-model=fast")
endif()

# A check given nothing to check passes this test only by failing
set_tests_properties(borders-fails-on-nothing borders-fails-on-no-bot
    sizes-fails-on-nothing
    test-files-fails-on-nothing contract-fails-on-nothing
    replay-fails-on-nothing same-run-fails-on-nothing map-fails-on-nothing
    batch-fails-on-nothing longjob-check-fails-on-nothing
    PROPERTIES WILL_FAIL TRUE)
