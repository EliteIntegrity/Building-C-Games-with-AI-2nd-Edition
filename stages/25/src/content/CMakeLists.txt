# The content part: loads the data files in data/ into the catalog, checks
# them against every rule in docs/DATA.md, and hands over either the catalog
# or a list of clear problems. It uses the vocabulary and the hash in rules,
# and reads JSON with nlohmann/json.

# nlohmann/json is one header, which content includes as
# <nlohmann/json.hpp>. SYSTEM keeps the warnings in other people's code out
# of ours.
add_library(nlohmann_json INTERFACE)
target_include_directories(nlohmann_json SYSTEM INTERFACE
    "${PROJECT_SOURCE_DIR}/third_party")

add_library(content STATIC
    Load.h
    Load.cpp
    Cards.cpp
    Discoveries.cpp
    Effects.cpp
    Encounters.cpp
    Enemies.cpp
    Fields.h
    Fields.cpp
    Finds.cpp
    Fingerprint.h
    Fingerprint.cpp
    Json.h
    Json.cpp
    Outcomes.cpp
    ProblemText.h
    ProblemText.cpp
    Read.h
    Text.cpp
    Triggers.cpp
    TuningFile.cpp
    Words.h)
target_include_directories(content PUBLIC "${PROJECT_SOURCE_DIR}/src")

# Load.h hands over a rules::Catalog, so whatever uses content uses rules too
target_link_libraries(content PUBLIC rules PRIVATE nlohmann_json)
