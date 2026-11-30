// How a tally's numbers are written as the lines of numbers.txt, from where
// runs end to the targets, as Tally.h's lines() says.
#include "Tally.h"
#include <set>       // std::set, for the starting deck's cards
#include "rules/Card.h"
#include "rules/Map.h"

namespace runner
{

namespace
{

// A number as numbers.txt writes it
std::string number(long long value)
{
    return std::to_string(value);
}

// The kinds of fight and their zones, in the order numbers.txt gives them
constexpr const char* FIGHTS[] = {
    "fight upper",       "fight flooded",       "fight deep",
    "hardFight upper",   "hardFight flooded",   "hardFight deep",
    "boss deep"};

// The kinds of place, in the order numbers.txt gives them
constexpr const char* PLACES[] = {"fight",  "hardFight", "discovery",
                                  "trader", "camp",      "cache",
                                  "boss"};

// The line of one kind of fight in one zone
std::string fightLine(const std::string& name, const Tally::FightTally& f)
{
    return "fight " + name + " fights " + number(f.fights) + " won " +
           number(f.won) + " turns " + number(f.turns) + " health " +
           number(f.health) + " bright " + number(f.bright) + " dim " +
           number(f.dim) + " dark " + number(f.dark) + "\n";
}

// The value in a map of tallies by this key, or its default if it has none
template <typename Value>
Value valueIn(const std::map<std::string, Value>& map, const std::string& key)
{
    const auto found = map.find(key);
    return found == map.end() ? Value{} : found->second;
}

// The three lines of the silver
std::string silverLines(const std::map<std::string, long long>& silver)
{
    const auto s = [&](const char* key)
    {
        return number(valueIn(silver, key));
    };
    return "silver start " + s("start") + " earned " + s("earned") +
           " spent " + s("spent") + " end " + s("end") + "\n" +
           "silver earned fight " + s("earned fight") + " hardFight " +
           s("earned hardFight") + " cache " + s("earned cache") +
           " discovery " + s("earned discovery") + "\n" +
           "silver spent card " + s("spent card") + " find " +
           s("spent find") + " leave " + s("spent leave") + " discovery " +
           s("spent discovery") + "\n";
}

// The word for whether a target is met
std::string yesOrNo(bool met)
{
    return met ? "yes" : "no";
}

}

std::string Tally::lines() const
{
    const Counts& c = counts_;
    std::string text;
    long long lost = 0;
    long long lostLate = 0;
    for (const auto& [level, runs] : c.lostOn)
    {
        lost += runs;
        lostLate += level >= 9 ? runs : 0;
    }
    for (int level = 1; level <= rules::BOSS_LEVEL; ++level)
    {
        const auto found = c.lostOn.find(level);
        text += "lost on " + number(level) + " " +
                number(found == c.lostOn.end() ? 0 : found->second) + "\n";
    }
    for (const char* fight : FIGHTS)
    {
        text += fightLine(fight, valueIn(c.fights, fight));
    }
    for (const char* kind : PLACES)
    {
        text += std::string("place ") + kind + " map " +
                number(valueIn(c.onMaps, kind)) + " visited " +
                number(valueIn(c.visited, kind)) + "\n";
    }
    text += silverLines(c.silver);

    // No card but the starting deck's may be in 9 of every 10 won decks.
    // From Part 5's review, those are the tuning's starting deck's, each
    // counted as the deck's numbers count it, a mended form as its card,
    // whatever their rarity, as a copied tuning's may be any
    std::set<std::string> starting;
    for (const std::string& id : data_.tuning.startingDeck)
    {
        const auto found = mendedFrom_.find(id);
        starting.insert(found == mendedFrom_.end() ? id : found->second);
    }
    bool decks = true;
    for (const auto& [id, card] : data_.catalog.cards)
    {
        if (card.rarity == rules::Rarity::Mended)
        {
            continue;
        }
        const CardTally t = valueIn(c.cards, id);
        text += "card " + id + " offered " + number(t.offered) + " taken " +
                number(t.taken) + " drawn " + number(t.drawn) + " played " +
                number(t.played) + " passed " + number(t.passed) + " runs " +
                number(t.runs) + " won " + number(t.won) + "\n";
        decks = decks && (starting.count(id) > 0 || c.won == 0 ||
                          t.won * 10 < c.won * 9);
    }
    for (const auto& [id, find] : data_.catalog.finds)
    {
        const FindTally t = valueIn(c.finds, id);
        text += "find " + id + " offered " + number(t.offered) + " taken " +
                number(t.taken) + " gained " + number(t.gained) + " runs " +
                number(t.runs) + " won " + number(t.won) + "\n";
    }

    // From Part 5's review, a batch with a stopped run meets no target, as
    // docs/BALANCE.md says, though its other numbers are counted
    const bool finished = c.stopped == 0;
    const bool wins =
        c.runs > 0 && c.won * 5 >= c.runs && c.won * 3 <= c.runs;
    text += "target wins " + yesOrNo(finished && wins) + "\n";
    text += "target losses " + yesOrNo(finished && lostLate * 2 > lost) +
            "\n";
    text += "target decks " + yesOrNo(finished && decks) + "\n";
    return text;
}

}
