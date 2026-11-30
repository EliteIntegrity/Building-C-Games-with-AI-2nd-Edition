# The words part, from Chapter 28: the words a player is told that the
# screens and the runner's show both say, and the Field Journal, as
# docs/WORDS.md and docs/JOURNAL.md say. It uses only the rules' Views,
# Choice, Event and vocabulary, as the include check holds it, so it links
# the rules for the catalog's finders alone.
add_library(words STATIC
    Help.cpp
    Journal.h
    Journal.cpp
    Moves.cpp
    Naming.h
    Naming.cpp
    Supplies.cpp
    Told.cpp
    Words.h
    Words.cpp)
target_link_libraries(words PUBLIC rules)
target_include_directories(words PUBLIC "${PROJECT_SOURCE_DIR}/src")
