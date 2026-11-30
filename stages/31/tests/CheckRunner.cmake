# The runner check. It replays records with the runner, as AGENTS.md shows,
# and checks the code it exits with and what it prints. Every record in
# tests/records must replay to the hash in the file of the same name ending
# .hash, and every hash there must have its record. The golden record's
# file name names no foe, so the runner must replay it against the Pale
# Crawler. The others are saves, as the game saves them, so each must be
# replayed against the foe it says. A record with no choices, whose fight
# is never over, must make it say the fight was still going, against the
# foe its file's name starts with, or the one it's named, and print no
# hash. A save that says how its fight began, as the game saves one, must be
# begun as it says, against the foe it says rather than its file name's.
# From Chapter 14, "runner events" must replay a save as far as its choices
# go, as the dev screen's record so far is, print every event, and say how
# the fight stands: still going, or over with the hash "runner replay"
# prints. From Chapter 22's review, a run's record among them, whose first
# line is "run", replays with "runner run", and there must be one, and the
# run's record in old/, from version 2 of the rules, must be set aside, not
# replayed. From Chapter 25, there must be a run saved in a browser among
# them, a record whose name starts with browser- and whose first line is
# "run", which replays to the hash the browser had, as docs/SAME.md says.
# From Part 5's review, a fight's record says which data it was played
# with, as a run's does, so one that says nothing of it, as a fight saved
# before then doesn't, must be refused, saying so; and the practice fight in
# old/, saved with the data as it was before Round 3's changes, must be
# refused with the data as it is, saying so, and replay to its hash in old/
# with that data, which old/data-before-round-3 keeps, named with --data,
# as must the run's record in old/ saved with that data, run-22 as it was.
# CTest runs it in every preset, the web's with the runner in Node, as
#
#     cmake -DRUNNER=<runner.exe> -DRECORDS=<tests/records>
#         -DWORK=<a folder for its own record> -P tests/CheckRunner.cmake
cmake_minimum_required(VERSION 3.25)

foreach(needed RUNNER RECORDS WORK)
    if(NOT DEFINED ${needed})
        message(FATAL_ERROR "Say where the runner is, where the golden "
            "records are, and where the check may write a record of its "
            "own: cmake -DRUNNER=<runner.exe> -DRECORDS=<tests/records> "
            "-DWORK=<a folder> -P ${CMAKE_SCRIPT_MODE_FILE}")
    endif()
endforeach()

set(problems "")

# Runs the runner with these words, and sets code, out and err to the code
# it exits with and what it prints, on stdout and on stderr, without the
# line breaks at their ends
macro(run_runner)
    execute_process(COMMAND "${RUNNER}" ${ARGN}
        RESULT_VARIABLE code OUTPUT_VARIABLE out ERROR_VARIABLE err
        OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_STRIP_TRAILING_WHITESPACE)
endmacro()

# Notes a problem: what should have happened, in as many pieces of text as
# it's given, and what the runner did
macro(note)
    string(CONCAT problem ${ARGV} ", but the runner exited with ${code}, "
        "printed \"${out}\" and said \"${err}\"")
    list(APPEND problems "${problem}")
endmacro()

# Every record replays to its hash, and every hash has its record. The
# golden record must be among them, since the checks below make records
# from its version of the rules
file(GLOB records RELATIVE "${RECORDS}" LIST_DIRECTORIES false
    "${RECORDS}/*.txt")
file(GLOB hashes RELATIVE "${RECORDS}" LIST_DIRECTORIES false
    "${RECORDS}/*.hash")
list(SORT records)
if(NOT "first_fight.txt" IN_LIST records)
    message(FATAL_ERROR "The runner check found no golden record, "
        "first_fight.txt, in ${RECORDS}")
endif()
set(runRecords 0)
set(browserRuns 0)
foreach(record IN LISTS records)
    string(REGEX REPLACE "\\.txt$" ".hash" hash "${record}")
    list(REMOVE_ITEM hashes "${hash}")
    if(NOT EXISTS "${RECORDS}/${hash}")
        list(APPEND problems "${record} has no ${hash} to replay to")
        continue()
    endif()
    file(READ "${RECORDS}/${hash}" saved)
    string(STRIP "${saved}" saved)

    # From Chapter 22's review, a run's record, whose first line is "run",
    # replays with "runner run", and the rest with "runner replay"
    file(STRINGS "${RECORDS}/${record}" first LIMIT_COUNT 1)
    set(command replay)
    if(first STREQUAL "run")
        set(command run)
        math(EXPR runRecords "${runRecords} + 1")
        if(record MATCHES "^browser-")
            math(EXPR browserRuns "${browserRuns} + 1")
        endif()
    endif()
    run_runner(${command} "${RECORDS}/${record}")
    if(NOT code EQUAL 0 OR NOT out STREQUAL saved)
        note("${record} should replay to ${saved} with \"runner ${command}\","
            " and exit with 0")
    endif()
endforeach()

# From Chapter 22's review, a run's golden record, whose choices go through
# a fight and the places after it, so its hash proves the run's own
# choices replay, as the fights' records prove theirs
if(runRecords EQUAL 0)
    string(CONCAT problem "${RECORDS} has no run's record, whose first line "
        "is \"run\", to replay to its hash")
    list(APPEND problems "${problem}")
endif()

# From Chapter 25, a run saved in a browser, as docs/SAME.md says under "The
# Same Records": its save from the page's storage, as browser-<seed>.txt,
# whose first line is "run", and the hash the browser's console said as it
# was saved, as browser-<seed>.hash, which this build's runner must replay
# it to, as the other records are replayed above
if(browserRuns EQUAL 0)
    list(APPEND problems "${RECORDS} has no run saved in a browser")
endif()

# and a run's record made before the rules' version went up, kept in old/,
# is set aside before any of its choices is made, and never replayed
set(old "${RECORDS}/old/run-22-version-2.txt")
run_runner(run "${old}")
if(NOT code EQUAL 1 OR NOT out STREQUAL "" OR
   NOT err MATCHES "made with version 2 of the rules")
    note("old/run-22-version-2.txt, a run's record from version 2 of the "
        "rules, should make the run command say so, print no hash, and "
        "exit with 1")
endif()
foreach(hash IN LISTS hashes)
    string(REGEX REPLACE "\\.hash$" ".txt" record "${hash}")
    list(APPEND problems "${hash} has no record, ${record}, to replay")
endforeach()
list(LENGTH records recordCount)

# The data's fingerprint, which a run's save from other data files makes
# the runner say, as the check of that below shows. From Part 5's review,
# the fights' records the check makes hold it, as the game's do
file(STRINGS "${RECORDS}/first_fight.txt" version LIMIT_COUNT 1)
file(MAKE_DIRECTORY "${WORK}")
file(WRITE "${WORK}/run.txt"
    "run\n${version}\ndata 0000000000000000\nseed 7\n")
run_runner(run "${WORK}/run.txt")
set(fingerprint "")
if(err MATCHES "data files' is ([0-9a-f]+)")
    set(fingerprint "${CMAKE_MATCH_1}")
endif()

# A record with no choices, from the golden record's version of the rules
# and with the data's fingerprint, in a file named as the game names one of
# a fight against two Drip Bats
set(bats "${WORK}/bats-7.txt")
file(WRITE "${bats}" "${version}\ndata ${fingerprint}\nseed 7\n")

# Told no foe, the runner takes the bats, from the file's name
run_runner(replay "${bats}")
if(NOT code EQUAL 1 OR NOT out STREQUAL "" OR
   NOT err MATCHES "fight against bats was still going")
    note("bats-7.txt, with no choices, should leave the fight against bats "
        "still going, print no hash, and exit with 1")
endif()

# Told the Pale Crawler, it takes that
run_runner(replay "${bats}" crawler)
if(NOT code EQUAL 1 OR NOT out STREQUAL "" OR
   NOT err MATCHES "fight against crawler was still going")
    note("bats-7.txt, with no choices and crawler named, should leave the "
        "fight against crawler still going, print no hash, and exit with 1")
endif()

# A save that says its fight began against the bats, with one of every card
# and the Glowstone, in a file whose name says the Crawler. The runner must
# begin it as it says, which needs the deck and the find to be ones it can
# start with, and take the save's foe over its file's name
set(saved "${WORK}/crawler-8.txt")
file(WRITE "${saved}" "foe bats\ndeck every_card\nfinds glowstone\n"
    "${version}\ndata ${fingerprint}\nseed 8\n")
run_runner(replay "${saved}")
if(NOT code EQUAL 1 OR NOT out STREQUAL "" OR
   NOT err MATCHES "fight against bats was still going")
    note("crawler-8.txt, a save against bats with no choices, should leave "
        "the fight against bats still going, print no hash, and exit with 1")
endif()

# and a find the data doesn't have stops it before it starts
file(WRITE "${saved}" "foe bats\ndeck every_card\nfinds no_such_find\n"
    "${version}\ndata ${fingerprint}\nseed 8\n")
run_runner(replay "${saved}")
if(NOT code EQUAL 1 OR NOT out STREQUAL "" OR
   NOT err MATCHES "isn't a find in the catalog")
    note("crawler-8.txt, a save with a find the data lacks, should say the "
        "find isn't in the catalog, print no hash, and exit with 1")
endif()

# From Part 5's review, a fight's record that says nothing of the data it
# was played with, as a fight saved before then doesn't, is refused before
# any of its choices is made, by both commands, saying so
set(unsaid "${WORK}/bats-9.txt")
file(WRITE "${unsaid}" "${version}\nseed 9\nend\n")
foreach(command replay events)
    run_runner(${command} "${unsaid}")
    if(NOT code EQUAL 1 OR NOT out STREQUAL "" OR
       NOT err MATCHES "says nothing of the data files it was played with")
        note("bats-9.txt, a fight's record with no data line, should make "
            "the ${command} command say it says nothing of the data files "
            "it was played with, print nothing, and exit with 1")
    endif()
endforeach()

# and the practice fight saved with the data as it was before Round 3's
# changes is refused with the data as it is, saying both fingerprints
set(retuned "${RECORDS}/old/crawler-3-before-round-3")
string(CONCAT saysBoth "saved with other data files, whose fingerprint "
    "is f197fe7a5a98e5d0, and these data files' is ${fingerprint}")
run_runner(replay "${retuned}.txt")
if(NOT code EQUAL 1 OR NOT out STREQUAL "" OR NOT err MATCHES "${saysBoth}")
    note("old/crawler-3-before-round-3.txt, a fight saved with other data "
        "files, should make the replay command say so, with both "
        "fingerprints, print no hash, and exit with 1")
endif()

# but with that data, named with --data, it replays to its hash, and the
# events command replays it to the same end
file(READ "${retuned}.hash" then)
string(STRIP "${then}" then)
set(before "${RECORDS}/old/data-before-round-3")
run_runner(replay "${retuned}.txt" --data "${before}")
if(NOT code EQUAL 0 OR NOT out STREQUAL then)
    note("old/crawler-3-before-round-3.txt, with the data it was played "
        "with, should replay to ${then} and exit with 0")
endif()
run_runner(events "${retuned}.txt" crawler --data "${before}")
if(NOT code EQUAL 0 OR
   NOT out MATCHES "fight against crawler was won, with the hash ${then}$")
    note("old/crawler-3-before-round-3.txt, with crawler named and the "
        "data it was played with, should have the events command say the "
        "fight against crawler was won, with the hash ${then}, and exit "
        "with 0")
endif()

# From Part 5's review, so does run-22 as it was saved before Round 3's
# changes, with this version of the rules, as the game refuses it too
set(olderRun "${RECORDS}/old/run-22-before-round-3")
run_runner(run "${olderRun}.txt")
if(NOT code EQUAL 1 OR NOT out STREQUAL "" OR NOT err MATCHES "${saysBoth}")
    note("old/run-22-before-round-3.txt, a run saved with other data "
        "files, should make the run command say so, with both "
        "fingerprints, print no hash, and exit with 1")
endif()
file(READ "${olderRun}.hash" then)
string(STRIP "${then}" then)
run_runner(run "${olderRun}.txt" --data "${before}")
if(NOT code EQUAL 0 OR NOT out STREQUAL then)
    note("old/run-22-before-round-3.txt, with the data it was played with, "
        "should replay to ${then} and exit with 0")
endif()

# The events command replays a record whose choices run out while its fight
# is still going, prints every event from the first, and says so
run_runner(events "${bats}")
if(NOT code EQUAL 0 OR NOT out MATCHES "^FightStarted " OR
   NOT out MATCHES "fight against bats is still going after 0 choices$")
    note("bats-7.txt, with no choices, should have the events command "
        "print every event, say the fight against bats is still going, and "
        "exit with 0")
endif()

# and replays a finished fight to its end, with the hash replay prints
file(READ "${RECORDS}/first_fight.hash" golden)
string(STRIP "${golden}" golden)
run_runner(events "${RECORDS}/first_fight.txt")
if(NOT code EQUAL 0 OR NOT out MATCHES "^FightStarted " OR
   NOT out MATCHES "fight against crawler was won, with the hash ${golden}$")
    note("first_fight.txt should have the events command print every "
        "event, and say the fight against crawler was won, with the hash "
        "${golden}, and exit with 0")
endif()

# From Chapter 19, "runner run" replays a run's save. A fight's record is no
# run's save
run_runner(run "${RECORDS}/first_fight.txt")
if(NOT code EQUAL 1 OR NOT out STREQUAL "" OR
   NOT err MATCHES "isn't a run's save")
    note("first_fight.txt, a fight's record, should make the run command "
        "say it isn't a run's save, print no hash, and exit with 1")
endif()

# A run saved with other data files says so, with the data's fingerprint,
# from which the check makes a run's save of the data as it is, with no
# choices yet, as the game saves a new run. Its first line says it's a
# run's, and its version comes after it, as Record.h says
set(run "${WORK}/run.txt")
file(WRITE "${run}"
    "run\n${version}\ndata 0000000000000000\nseed 7\n")
run_runner(run "${run}")
if(NOT code EQUAL 1 OR NOT out STREQUAL "" OR
   NOT err MATCHES "saved with other data files.* data files' is ([0-9a-f]+)")
    note("run.txt, saved with other data files, should make the run command "
        "say so, with the data's fingerprint, print no hash, and exit with 1")
else()
    file(WRITE "${run}" "run\n${version}\ndata ${CMAKE_MATCH_1}\nseed 7\n")
    run_runner(run "${run}")
    set(first "${out}")
    set(firstCode "${code}")
    run_runner(run "${run}")
    if(NOT firstCode EQUAL 0 OR NOT code EQUAL 0 OR
       NOT out MATCHES "^[0-9a-f]+$" OR NOT out STREQUAL first)
        note("run.txt, a new run from seed 7, should make the run command "
            "print the same hash each time, and exit with 0 each time")
    endif()

    # and a choice the run refuses stops the replay there
    file(APPEND "${run}" "end\n")
    run_runner(run "${run}")
    if(NOT code EQUAL 1 OR NOT out STREQUAL "" OR
       NOT err MATCHES "run refused choice 1 of 1")
        note("run.txt, with an end of a turn on the map, should make the run "
            "command say the run refused choice 1 of 1, and exit with 1")
    endif()
endif()

if(problems)
    list(LENGTH problems problemCount)
    list(JOIN problems "\n  " report)
    message(FATAL_ERROR "The runner check found ${problemCount} "
        "problem(s):\n  ${report}")
endif()
message(STATUS "The runner check passed: all ${recordCount} records replay "
    "to their hashes, ${browserRuns} of them saved in a browser, a record "
    "whose choices run out says so, against the "
    "right foe, a save is begun as it says, and the events command replays "
    "a record as far as it goes; and a fight's record that says nothing of "
    "its data, or was played with other data, is refused, and replays with "
    "its own")
