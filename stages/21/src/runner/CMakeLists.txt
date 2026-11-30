# The runner, runner.exe: plays fights without a window. With no command it
# ends three turns against a Pale Crawler and prints every event, "runner
# replay <record>" replays a record and prints the fight's hash, and "runner
# events <record>" replays one as far as it goes and prints every event.
# Each can be given another foe, as in "runner replay <record> bats". From
# Chapter 19, "runner run <save>" replays a run's save and prints the run's
# hash, in RunReplay.cpp.
add_executable(runner main.cpp RunReplay.h RunReplay.cpp)
target_link_libraries(runner PRIVATE rules content)

# The data files it loads as it starts: the ones in the project's data/,
# as the tests load them, so a change to them shows without a build
target_compile_definitions(runner PRIVATE
    DATA_DIR="${PROJECT_SOURCE_DIR}/data")
