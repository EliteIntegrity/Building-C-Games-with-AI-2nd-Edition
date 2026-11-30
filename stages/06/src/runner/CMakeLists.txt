# The runner, runner.exe: plays fights without a window. For now it ends
# three turns against a Pale Crawler and prints every event.
add_executable(runner main.cpp)
target_link_libraries(runner PRIVATE rules)
