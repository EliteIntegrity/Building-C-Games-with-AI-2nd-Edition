# The runner, runner.exe: plays fights without a window. With no command it
# ends three turns against a Pale Crawler and prints every event, and
# "runner replay <record>" replays a record and prints the fight's hash.
add_executable(runner main.cpp)
target_link_libraries(runner PRIVATE rules)
