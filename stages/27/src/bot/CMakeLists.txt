# The bot, from Chapter 26: a small library that picks one of the legal
# Choices from a fight's View or a run's, and the catalog, by the rules of
# thumb in docs/BOT.md. It uses only the rules' Views, Choice and vocabulary,
# as the include check holds it, so it links the rules for the catalog's
# finders alone.
add_library(bot STATIC
    Bot.h
    Bot.cpp
    Count.h
    Count.cpp
    RunRules.cpp)
target_link_libraries(bot PUBLIC rules)
target_include_directories(bot PUBLIC "${PROJECT_SOURCE_DIR}/src")
