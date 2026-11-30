#pragma once
#include <cstdint>   // std::uint64_t, for the fingerprint
#include <string>    // std::string, for folders, files and messages
#include <vector>    // std::vector, for the deck and the problems
#include "rules/Catalog.h"
#include "rules/Tuning.h"

namespace content
{

// The numbers and lists the design gives that aren't cards or enemies:
// the run's tuning, from tuning.json
using Tuning = rules::RunTuning;

// One thing wrong with the data: the file, the entry's id (empty when the
// problem is with the file itself), and what's wrong
struct Problem
{
    std::string file;
    std::string entry;
    std::string what;
};

// Everything the data files hold, or what's wrong with them. When there
// are problems, the catalog and tuning are incomplete and mustn't be used
struct Content
{
    rules::Catalog catalog;
    Tuning tuning;
    std::vector<Problem> problems;

    // A hash of everything that was loaded, which changes when any name,
    // number or text in the data does. Spaces and line breaks don't count
    std::uint64_t fingerprint = 0;
};

// Reads cards.json, enemies.json, finds.json, encounters.json,
// discoveries.json and tuning.json from a folder
Content loadFolder(const std::string& folder);

// Reads the same files from their text, for tests. Leaving out the finds,
// the encounters or the discoveries reads them as having none
Content loadText(const std::string& cards, const std::string& enemies,
                 const std::string& tuning,
                 const std::string& finds = R"({ "finds": [] })",
                 const std::string& encounters = R"({ "encounters": [] })",
                 const std::string& discoveries =
                     R"({ "discoveries": [] })");

}
