// The content part's front: loading the data files into the catalog and
// the tuning, or into the list of their problems.
#pragma once
#include <cstdint>      // std::uint64_t, for the fingerprint
#include <filesystem>   // std::filesystem::path, for the data folder
#include <optional>     // std::optional, for the files loadText() may be
                        // handed none of
#include <string>       // std::string, for the files' text and the problems
#include <vector>       // std::vector, for the starting deck and the problems
#include "rules/Catalog.h"
#include "rules/Tuning.h"

namespace content
{

// The design's numbers that aren't cards, enemies or finds, from
// tuning.json
struct Tuning
{
    // The caver's health, and most health, as a run starts
    int startingHealth = 0;

    // The deck a run starts with, as card ids, one for each copy. A fight
    // shuffles it, so this order is only where the shuffle starts
    std::vector<std::string> startingDeck;

    // From Chapter 16: the run's numbers, each as tuning.json gives it, or
    // as rules::RunTuning has it where tuning.json leaves it out
    rules::RunTuning run;

    bool operator==(const Tuning&) const = default;
};

// One thing wrong with the data, named as docs/DATA.md says
struct Problem
{
    // "cards.json", "enemies.json", "tuning.json", "finds.json", or from
    // Chapter 16 "encounters.json" or "discoveries.json", whether the data
    // came from a folder or from text
    std::string file;

    // The id of the card, enemy, find, encounter or discovery it's in, or
    // its place in its file, as in "#3", when it has no usable id. Empty for
    // a problem with a whole file, and for every problem in tuning.json
    std::string entry;

    // What's wrong, in the exact words docs/DATA.md gives
    std::string what;

    bool operator==(const Problem&) const = default;
};

// Everything the data files hold, or everything wrong with them
struct Content
{
    // Every card, enemy, find, encounter and discovery, by id. Empty if
    // there are any problems
    rules::Catalog catalog;

    // tuning.json's numbers. Empty, as Tuning{} is, if there are any problems
    Tuning tuning;

    // Everything wrong with the data, in the order docs/DATA.md gives. A
    // program that's handed any shows them all and stops
    std::vector<Problem> problems;

    // rules::fnv1a() of everything loaded, as docs/DATA.md says, which
    // changes when any name, number or text in the data does, but not with
    // spaces or line breaks. 0 if there are any problems
    std::uint64_t fingerprint = 0;
};

// Reads cards.json, enemies.json, tuning.json, finds.json, and from Chapter
// 16 encounters.json and discoveries.json, from this folder, checks them
// against every rule in docs/DATA.md, and hands over what they hold, or
// every problem. It never throws: what's wrong is in the problems
Content loadFolder(const std::filesystem::path& folder);

// The same as loadFolder(), but from the six files' text, for tests.
// finds.json's text may be left out, for a list of no finds, as Chapter 8's
// tests, from before there were finds, leave it. From Chapter 16,
// encounters.json's and discoveries.json's may be left out too, as the
// tests from before then leave them, and then the catalog has no
// encounters, or no discoveries, and nothing is checked of the file, as
// docs/DATA.md says
Content loadText(const std::string& cards, const std::string& enemies,
                 const std::string& tuning, const std::string& finds = "[]",
                 const std::optional<std::string>& encounters = std::nullopt,
                 const std::optional<std::string>& discoveries =
                     std::nullopt);

}
