# The runner, runner.exe: plays fights without a window. With no command it
# ends three turns against a Pale Crawler and prints every event, "runner
# replay <record>" replays a record and prints the fight's hash, and "runner
# events <record>" replays one as far as it goes and prints every event.
# Each can be given another foe, as in "runner replay <record> bats". From
# Chapter 19, "runner run <save>" replays a run's save and prints the run's
# hash, in RunReplay.cpp, and from Chapter 26 "runner batch" plays runs with
# the bot, in Batch.cpp and BotRun.cpp, as docs/BOT.md says, and from its
# end "runner show <record>" shows a run as a player sees it, in Show.cpp,
# ShowChoices.cpp and ShowWords.cpp, and from Chapter 27 "runner numbers"
# counts a batch's numbers, in Numbers.cpp, Tally.cpp and TallyLines.cpp,
# and "runner compare" judges two batches, in Compare.cpp, both reading
# runs.txt with RunsFile.cpp, each with the data files from the project's
# data/ or the folder --data names, as Data.cpp loads them.
add_executable(runner
    main.cpp
    Batch.h
    Batch.cpp
    BotRun.h
    BotRun.cpp
    Compare.h
    Compare.cpp
    Data.h
    Data.cpp
    Numbers.h
    Numbers.cpp
    RunReplay.h
    RunReplay.cpp
    Show.h
    Show.cpp
    ShowChoices.h
    ShowChoices.cpp
    ShowWords.h
    ShowWords.cpp
    RunsFile.h
    RunsFile.cpp
    Tally.h
    Tally.cpp
    TallyLines.cpp)
target_link_libraries(runner PRIVATE rules content bot)

# The data files it loads as it starts: the ones in the project's data/,
# as the tests load them, so a change to them shows without a build
target_compile_definitions(runner PRIVATE
    DATA_DIR="${PROJECT_SOURCE_DIR}/data")
