# The runner, runner.exe: plays fights without a window. With no command it
# ends three turns against a Pale Crawler and prints every event, "runner
# replay <record>" replays a record and prints the fight's hash, and "runner
# events <record>" replays one as far as it goes and prints every event.
# Each can be given another foe, as in "runner replay <record> bats", and
# from Part 5's review, the data's folder, with --data; FightReplay.cpp
# replays the fight, with the data it was played with only. From
# Chapter 19, "runner run <save>" replays a run's save and prints the run's
# hash, in RunReplay.cpp, and from Chapter 26 "runner batch" plays runs with
# the bot, in Batch.cpp and BotRun.cpp, as docs/BOT.md says, and from its
# end "runner show <record>" shows a run as a player sees it, in Show.cpp
# and ShowChoices.cpp, from Chapter 28 in the words part's words, and from
# Chapter 27 "runner numbers"
# counts a batch's numbers, in Numbers.cpp, Tally.cpp and TallyLines.cpp,
# and "runner compare" judges two batches, in Compare.cpp, both reading
# runs.txt with RunsFile.cpp, each with the data files from the project's
# data/ or the folder --data names, as Data.cpp loads them. From Chapter
# 30, "runner crash <crash log>" says what a crash log the game left says,
# read in CrashLog.cpp, and replays its record so far, as show or events.
add_executable(runner
    main.cpp
    Batch.h
    Batch.cpp
    BotRun.h
    BotRun.cpp
    Compare.h
    Compare.cpp
    CrashLog.h
    CrashLog.cpp
    Data.h
    Data.cpp
    FightReplay.h
    FightReplay.cpp
    Numbers.h
    Numbers.cpp
    RunReplay.h
    RunReplay.cpp
    Show.h
    Show.cpp
    ShowChoices.h
    ShowChoices.cpp
    RunsFile.h
    RunsFile.cpp
    Tally.h
    Tally.cpp
    TallyLines.cpp)
target_link_libraries(runner PRIVATE rules content bot words)

# The data files it loads as it starts: the ones in the project's data/,
# as the tests load them, so a change to them shows without a build
target_compile_definitions(runner PRIVATE
    DATA_DIR="${PROJECT_SOURCE_DIR}/data")
