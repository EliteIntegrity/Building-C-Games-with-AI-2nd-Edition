// A batch's numbers, from Chapter 27, as runner numbers counts them: each
// run's record replayed in the run's front, choice by choice, and the lines
// of numbers.txt written from what was counted, as "The Numbers" in
// docs/BALANCE.md says.
#pragma once
#include <cstdint>   // std::uint64_t, for a run's hash
#include <map>       // std::map, for the tallies, in the same order
                     // everywhere
#include <optional>  // std::optional, for a record that doesn't replay
#include <string>    // std::string, for ids and lines
#include "content/Load.h"
#include "rules/Record.h"
#include "rules/RunView.h"

namespace runner
{

// From Chapter 27: what numbers.txt counts of a batch, run by run, with the
// data the batch was played with. Each run's record is replayed in the
// run's front, so every number is one a reader can count again
class Tally
{
public:
    // A tally of no runs yet, with this data, which must have no problems
    // and must outlive the tally
    explicit Tally(const content::Content& data);

    // How a run's record replayed, as count() gives it: the run's hash as
    // it ended, and its phase and the hero's level then, by its View
    struct Replayed
    {
        std::uint64_t hash = 0;
        rules::RunPhase phase = rules::RunPhase::Map;
        int level = 0;
    };

    // Counts the run of this record, by how its replay in the run's front
    // ended, won, lost, or, as a stopped run's does, neither, and gives how
    // it ended, or nothing, having counted none of it, if the record isn't
    // a run's of this version and this data, or the run refuses one of its
    // choices. From Part 5's review, the caller holds the run's line in
    // runs.txt to what this gives
    std::optional<Replayed> count(const rules::Record& record);

    // The lines of numbers.txt after the summary's and the data's, from
    // where runs end to the targets, as docs/BALANCE.md gives them, each
    // ending with a line break
    std::string lines() const;

    // A fight's numbers, as its line gives them
    struct FightTally
    {
        long long fights = 0;
        long long won = 0;
        long long turns = 0;
        long long health = 0;
        long long bright = 0;
        long long dim = 0;
        long long dark = 0;
    };

    // A card's numbers, as its line gives them
    struct CardTally
    {
        long long offered = 0;
        long long taken = 0;
        long long drawn = 0;
        long long played = 0;
        long long passed = 0;
        long long runs = 0;
        long long won = 0;
    };

    // A find's numbers, as its line gives them
    struct FindTally
    {
        long long offered = 0;
        long long taken = 0;
        long long gained = 0;
        long long runs = 0;
        long long won = 0;
    };

    // Everything counted so far, which count() adds to, run by run
    struct Counts
    {
        long long runs = 0;
        long long won = 0;
        long long stopped = 0;   // neither won nor lost, as a stopped run
        std::map<int, long long> lostOn;              // by level
        std::map<std::string, FightTally> fights;     // by "<kind> <zone>"
        std::map<std::string, long long> onMaps;      // by the place's kind
        std::map<std::string, long long> visited;     // by the place's kind
        std::map<std::string, long long> silver;      // by what, as written
        std::map<std::string, CardTally> cards;       // by id
        std::map<std::string, FindTally> finds;       // by id
    };

private:
    const content::Content& data_;

    // Each mended form's id, and the id of the card mended into it
    std::map<std::string, std::string> mendedFrom_;

    Counts counts_;
};

}
