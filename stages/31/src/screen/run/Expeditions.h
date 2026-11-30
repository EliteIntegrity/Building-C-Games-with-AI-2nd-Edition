// The expedition log, from Chapter 30: every finished expedition, the last
// 50, newest first, as expeditions.txt keeps them, as docs/PLATFORM.md
// says. Part of Chapter 30's contract.
#pragma once
#include <cstdint>   // std::uint32_t, for an expedition's seed
#include <string>    // std::string, for the log as text
#include <vector>    // std::vector, for the deck, the finds and the log
#include "rules/Find.h"
#include "rules/Run.h"

namespace screen::run
{

// From Chapter 30: a finished expedition, as the design gives an
// expedition's log: its seed, how far the caver got and how it ended, its
// deck and its finds, and the game's version it was played with, as
// game::VERSION says
struct Expedition
{
    std::uint32_t seed = 0;
    std::string version;   // the game's, as in "1.0.0"
    bool won = false;      // the boss beaten, or the caver fallen
    int level = 0;         // where the caver was as it ended, as the run's
                           // View says: past rules::LEVELS at the boss
    std::vector<std::string> deck;    // its cards' ids, in the deck's order
    std::vector<rules::Find> finds;   // in order, the broken too

    bool operator==(const Expedition&) const = default;
};

// How many finished expeditions the log keeps: the newest 50
constexpr int MOST_EXPEDITIONS = 50;

// From Chapter 30: the expedition this finished run was, as its View says
// as it ended, played with this version of the game, game::VERSION. A run
// that isn't over is no expedition yet, so it's Expedition{}
Expedition expeditionOf(const rules::Run& run, const std::string& version);

// From Chapter 30: the log with this expedition added as its newest, first,
// and then those it held, in their order, the newest MOST_EXPEDITIONS kept
std::vector<Expedition> withExpedition(const std::vector<Expedition>& log,
                                       const Expedition& expedition);

// From Chapter 30: one expedition as the log writes it, a line each: its
// seed, its version, how it ended, "won" or "lost", the level, a line for
// each card of its deck, in order, and one for each find, with "broken"
// after a broken one's id, as in
//
//     expedition 2427993167
//     version 1.0.0
//     ended lost
//     level 7
//     card pick_swing
//     card brace
//     find spare_wick
//     find lucky_carabiner broken
std::string expeditionText(const Expedition& expedition);

// From Chapter 30: the log as expeditions.txt keeps it: each expedition as
// expeditionText() writes it, one after another, newest first
std::string expeditionsText(const std::vector<Expedition>& log);

// From Chapter 30: the log this text keeps, as expeditionsText() writes it,
// in its order. Each "expedition" line starts one, and the lines after it
// say the rest, until the next; a line it doesn't know is passed by, and
// so is one before the first "expedition". An empty text, or none, holds
// no expedition, as the game finds before the first one ends. It keeps no
// more than MOST_EXPEDITIONS, the first in the text
std::vector<Expedition> expeditionsFrom(const std::string& text);

}
