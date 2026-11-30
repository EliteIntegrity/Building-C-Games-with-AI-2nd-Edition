// From Part 5's review, split from main.cpp: a saved fight replayed in the
// game's fight as it began, with the data files, as "runner replay" and
// "runner events" replay one, refusing one from another version of the
// rules or played with other data.
#pragma once
#include <cstddef>   // std::size_t, for counting choices
#include <cstdint>   // std::uint32_t, for the seed
#include <optional>  // std::optional, for a fight that can't be replayed
#include <string>    // std::string, for the file's path
#include "content/Load.h"
#include "rules/Fight.h"
#include "rules/StarterFight.h"

namespace runner
{

// The game's fight from how it began and this seed, with the deck and the
// health from the data files
rules::FightSetup gameFight(const rules::FightStart& start,
                            const content::Content& data, std::uint32_t seed);

// A saved fight, replayed as far as its choices go
struct Replayed
{
    rules::Fight fight;     // as the replay left it
    rules::Foe foe = rules::Foe::PaleCrawler;   // whom it's against
    bool allowed = false;   // whether the fight allowed every choice
    std::size_t made = 0;   // how many choices the record has
};

// The saved fight in this file, replayed in the game's fight as it began,
// with the record's seed, against the foe named, if one is. Nothing, and
// why on stderr, if the file can't be read, isn't a saved fight or a
// record, is from another version of the rules, or its fight can't start,
// or from Part 5's review, if it says nothing of its data, or another's
std::optional<Replayed> replayFrom(const content::Content& data,
                                   const std::string& path,
                                   std::optional<rules::Foe> named);

// From Chapter 30: the saved fight in this text, replayed as replayFrom()
// replays a file's, as a crash log's record so far is, naming this path
// where it says why it can't
std::optional<Replayed> replayText(const content::Content& data,
                                   const std::string& path,
                                   const std::string& text,
                                   std::optional<rules::Foe> named);

}
