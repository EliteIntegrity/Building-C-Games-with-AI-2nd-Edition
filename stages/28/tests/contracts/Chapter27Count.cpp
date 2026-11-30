// A batch's numbers counted again in the test, from its files, as "The
// Numbers" in docs/BALANCE.md says, for Chapter 27's tests to hold
// numbers.txt to, as countedNumbers() in Chapter27Helpers.h says.
#include <cstdio>    // std::snprintf, for a hash in hexadecimal
#include <map>       // std::map, for the tallies, in the same order
                     // everywhere
#include <optional>  // std::optional, for a record that may not read
#include <set>       // std::set, for the cards and finds a run held
#include <string>    // std::string, for ids and lines
#include <vector>    // std::vector, for runs' lines
#include "doctest/doctest.h"
#include "rules/Record.h"
#include "rules/Run.h"
#include "Chapter26Helpers.h"
#include "Chapter27Helpers.h"

namespace
{

// A fight's numbers, as its line in numbers.txt gives them
struct FightNumbers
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
struct CardNumbers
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
struct FindNumbers
{
    long long offered = 0;
    long long taken = 0;
    long long gained = 0;
    long long runs = 0;
    long long won = 0;
};

// Everything numbers.txt counts, as it's counted, run by run
struct Counts
{
    std::map<std::string, FightNumbers> fights;   // by "<kind> <zone>"
    std::map<std::string, long long> onMaps;      // by kind
    std::map<std::string, long long> visited;     // by kind
    std::map<std::string, long long> silver;      // by what, as below
    std::map<std::string, CardNumbers> cards;     // by id
    std::map<std::string, FindNumbers> finds;     // by id
};

// A place's kind as numbers.txt names it, as tuning.json's places do
std::string kindName(rules::PlaceKind kind)
{
    switch (kind)
    {
    case rules::PlaceKind::Fight:
        return "fight";
    case rules::PlaceKind::HardFight:
        return "hardFight";
    case rules::PlaceKind::Discovery:
        return "discovery";
    case rules::PlaceKind::Trader:
        return "trader";
    case rules::PlaceKind::Camp:
        return "camp";
    case rules::PlaceKind::Cache:
        return "cache";
    case rules::PlaceKind::Boss:
        return "boss";
    }
    return "?";
}

// A level's zone as numbers.txt names it
std::string zoneName(int level)
{
    switch (rules::zoneOf(level))
    {
    case rules::Zone::Upper:
        return "upper";
    case rules::Zone::Flooded:
        return "flooded";
    case rules::Zone::Deep:
        return "deep";
    }
    return "?";
}

// The card a card's id counts as: itself, or for a mended form, the card
// whose mended form it is
std::string countedAs(const rules::Catalog& catalog, const std::string& id)
{
    for (const auto& [card, definition] : catalog.cards)
    {
        if (definition.mended == id)
        {
            return card;
        }
    }
    return id;
}

// The kind of the place the run's hero is at now
std::string kindHere(const rules::RunState& state)
{
    const rules::Place* place = state.map.placeAt(state.level, state.column);
    return place == nullptr ? "?" : kindName(place->kind);
}

// Counts what a discovery offers: each card its options add, and each find
// they name, once each time it comes up, and what the option taken gives
void countDiscovery(const rules::DiscoveryDef& discovery, int taken,
                    Counts& counts)
{
    for (std::size_t option = 0; option < discovery.options.size(); ++option)
    {
        for (const rules::Outcome& outcome :
             discovery.options[option].outcomes)
        {
            const bool card = outcome.kind == rules::OutcomeKind::AddCard;
            const bool find = outcome.kind == rules::OutcomeKind::GainFind &&
                              !outcome.find.empty();
            const long long add = static_cast<int>(option) == taken ? 1 : 0;
            if (card && taken < 0)
            {
                ++counts.cards[outcome.card].offered;
            }
            if (find && taken < 0)
            {
                ++counts.finds[outcome.find].offered;
            }
            counts.cards[outcome.card].taken += card ? add : 0;
            counts.finds[outcome.find].taken += find ? add : 0;
        }
    }
    counts.cards.erase("");
    counts.finds.erase("");
}

// Counts what the choice about to be made in the run takes, and the cards
// it passes over, as docs/BALANCE.md says
void countChoice(const rules::Run& run, const rules::Choice& choice,
                 const rules::Catalog& catalog, Counts& counts)
{
    const rules::RunState& state = run.state();
    const std::size_t place = static_cast<std::size_t>(choice.card);
    switch (choice.kind)
    {
    case rules::ChoiceKind::EndTurn:
        if (state.phase == rules::RunPhase::Fight)
        {
            const rules::FightView view = run.fight()->view();
            for (std::size_t card = 0; card < view.hand.size(); ++card)
            {
                bool legal = false;
                for (const rules::Choice& other : run.allowed())
                {
                    legal = legal ||
                            (other.kind == rules::ChoiceKind::Play &&
                             other.card == static_cast<int>(card));
                }
                counts.cards[countedAs(catalog, view.hand[card].id)].passed +=
                    legal ? 1 : 0;
            }
        }
        break;
    case rules::ChoiceKind::TakeCard:
        ++counts.cards[state.offer[place]].taken;
        break;
    case rules::ChoiceKind::BuyCard:
        ++counts.cards[state.stock.cards[place].id].taken;
        break;
    case rules::ChoiceKind::BuyFind:
        ++counts.finds[state.stock.finds[place].id].taken;
        break;
    case rules::ChoiceKind::Option:
        countDiscovery(*catalog.findDiscovery(state.discovery), choice.target,
                       counts);
        break;
    default:
        break;
    }
}

// Counts what the run now offers, as its phase has just begun
void countOffer(const rules::Run& run, const rules::Catalog& catalog,
                Counts& counts)
{
    const rules::RunState& state = run.state();
    if (state.phase == rules::RunPhase::Reward)
    {
        for (const std::string& card : state.offer)
        {
            ++counts.cards[card].offered;
        }
    }
    if (state.phase == rules::RunPhase::Trader)
    {
        for (const rules::Ware& ware : state.stock.cards)
        {
            ++counts.cards[ware.id].offered;
        }
        for (const rules::Ware& ware : state.stock.finds)
        {
            ++counts.finds[ware.id].offered;
        }
    }
    if (state.phase == rules::RunPhase::Discovery)
    {
        countDiscovery(*catalog.findDiscovery(state.discovery), -1, counts);
    }
}

// What a choice that spends silver spends it on, as numbers.txt names it
std::string spentOn(const rules::Choice& choice)
{
    switch (choice.kind)
    {
    case rules::ChoiceKind::BuyCard:
        return "card";
    case rules::ChoiceKind::BuyFind:
        return "find";
    case rules::ChoiceKind::LeaveCard:
        return "leave";
    default:
        return "discovery";
    }
}

// Counts one run, replaying its record choice by choice, and returns its
// hash as it ended
std::uint64_t countRun(const content::Content& data,
                       const rules::Record& record, bool won, Counts& counts)
{
    const rules::RunSetup setup = rules::newRun(
        data.catalog, data.tuning.run, data.tuning.startingDeck,
        data.tuning.startingHealth, record.seed, data.fingerprint);
    for (const rules::Place& place : setup.map.places)
    {
        ++counts.onMaps[kindName(place.kind)];
    }
    counts.silver["start"] += setup.silver;
    rules::Run run(data.catalog, setup);
    std::size_t seen = run.events().size();
    std::string fight;   // "<kind> <zone>" of the fight going on
    long long turn = 0;
    long long health = 0;   // from Part 5's review, the fight going on's,
    bool fighting = false;  // counted as it ends, so a stopped run's isn't
    for (const rules::Choice& choice : record.choices)
    {
        const rules::RunPhase phase = run.state().phase;
        countChoice(run, choice, data.catalog, counts);
        REQUIRE(run.apply(choice));
        const rules::RunState& state = run.state();
        if (choice.kind == rules::ChoiceKind::Path)
        {
            ++counts.visited[kindHere(state)];
        }
        for (; seen < run.events().size(); ++seen)
        {
            const rules::Event& event = run.events()[seen];
            const bool hero = event.who == rules::HERO;
            switch (event.kind)
            {
            case rules::EventKind::FightStarted:
                fight = kindHere(state) + " " + zoneName(state.level);
                turn = 0;
                health = 0;
                fighting = true;
                break;
            case rules::EventKind::TurnStarted:
                turn = event.amount;
                break;
            case rules::EventKind::Damaged:
                (fighting ? health : counts.fights[fight].health) +=
                    hero ? event.amount : 0;
                break;
            case rules::EventKind::Healed:
                (fighting ? health : counts.fights[fight].health) -=
                    hero ? event.amount : 0;
                break;
            case rules::EventKind::FightWon:
            case rules::EventKind::FightLost:
            {
                FightNumbers& numbers = counts.fights[fight];
                const int light = run.fight()->view().light;
                ++numbers.fights;
                numbers.won += event.kind == rules::EventKind::FightWon;
                numbers.turns += turn;
                numbers.health += health;
                fighting = false;
                numbers.bright += light >= 4;
                numbers.dim += light >= 1 && light <= 3;
                numbers.dark += light == 0;
                break;
            }
            case rules::EventKind::Drew:
                ++counts.cards[countedAs(data.catalog, event.card.id)].drawn;
                break;
            case rules::EventKind::Played:
                ++counts.cards[countedAs(data.catalog, event.card.id)].played;
                break;
            case rules::EventKind::FindGained:
                ++counts.finds[event.id].gained;
                break;
            case rules::EventKind::SilverChanged:
                if (event.amount > 0)
                {
                    counts.silver["earned"] += event.amount;
                    counts.silver["earned " + kindHere(state)] += event.amount;
                }
                else
                {
                    counts.silver["spent"] -= event.amount;
                    counts.silver["spent " + spentOn(choice)] -= event.amount;
                }
                break;
            default:
                break;
            }
        }
        if (state.phase != phase)
        {
            countOffer(run, data.catalog, counts);
        }
    }
    counts.silver["end"] += run.state().silver;
    std::set<std::string> cards;
    for (const std::string& card : run.state().deck)
    {
        cards.insert(countedAs(data.catalog, card));
    }
    for (const std::string& card : cards)
    {
        ++counts.cards[card].runs;
        counts.cards[card].won += won;
    }
    std::set<std::string> finds;
    for (const rules::Find& find : run.state().finds)
    {
        finds.insert(find.id);
    }
    for (const std::string& find : finds)
    {
        ++counts.finds[find].runs;
        counts.finds[find].won += won;
    }
    return run.hash();
}

// A number as numbers.txt writes it
std::string number(long long value)
{
    return std::to_string(value);
}

// A hash or a fingerprint as 16 hexadecimal digits, in lower case
std::string hexOf(std::uint64_t value)
{
    char text[17] = {};
    std::snprintf(text, sizeof text, "%016llx",
                  static_cast<unsigned long long>(value));
    return text;
}

// The lines for the fights, the places and the silver, from the counts
std::string middleLines(Counts& counts)
{
    std::string text;
    for (const char* kind : {"fight", "hardFight", "boss"})
    {
        for (const char* zone : {"upper", "flooded", "deep"})
        {
            if (std::string(kind) == "boss" && std::string(zone) != "deep")
            {
                continue;
            }
            const FightNumbers& f =
                counts.fights[std::string(kind) + " " + zone];
            text += std::string("fight ") + kind + " " + zone + " fights " +
                    number(f.fights) + " won " + number(f.won) + " turns " +
                    number(f.turns) + " health " + number(f.health) +
                    " bright " + number(f.bright) + " dim " +
                    number(f.dim) + " dark " + number(f.dark) + "\n";
        }
    }
    for (const char* kind : {"fight", "hardFight", "discovery", "trader",
                             "camp", "cache", "boss"})
    {
        text += std::string("place ") + kind + " map " +
                number(counts.onMaps[kind]) + " visited " +
                number(counts.visited[kind]) + "\n";
    }
    std::map<std::string, long long>& s = counts.silver;
    text += "silver start " + number(s["start"]) + " earned " +
            number(s["earned"]) + " spent " + number(s["spent"]) + " end " +
            number(s["end"]) + "\n";
    text += "silver earned fight " + number(s["earned fight"]) +
            " hardFight " + number(s["earned hardFight"]) + " cache " +
            number(s["earned cache"]) + " discovery " +
            number(s["earned discovery"]) + "\n";
    text += "silver spent card " + number(s["spent card"]) + " find " +
            number(s["spent find"]) + " leave " + number(s["spent leave"]) +
            " discovery " + number(s["spent discovery"]) + "\n";
    return text;
}

}

std::string countedNumbers(const std::string& folder,
                           const content::Content& data)
{
    REQUIRE(data.problems.empty());
    Counts counts;
    long long won = 0;
    long long lost = 0;
    long long lostLate = 0;
    long long stopped = 0;
    std::map<int, long long> lostOn;
    const std::vector<RunLine> lines =
        runLinesOf(fileText(folder + "/runs.txt"));
    for (const RunLine& line : lines)
    {
        CAPTURE(line.seed);
        const std::optional<rules::Record> record = rules::Record::fromText(
            fileText(folder + "/run-" + std::to_string(line.seed) + ".txt"));
        REQUIRE(record.has_value());
        CHECK(hexOf(countRun(data, *record, line.end == "won", counts)) ==
              line.hash);
        won += line.end == "won";
        lost += line.end == "lost";
        lostLate += line.end == "lost" && line.level >= 9;
        lostOn[line.level] += line.end == "lost";
        stopped += line.end == "stuck" || line.end == "endless";
    }
    std::string text = fileText(folder + "/summary.txt");
    text += "data " + hexOf(data.fingerprint) + "\n";
    for (int level = 1; level <= rules::BOSS_LEVEL; ++level)
    {
        text += "lost on " + number(level) + " " + number(lostOn[level]) +
                "\n";
    }
    text += middleLines(counts);
    // From Part 5's review: the tuning's starting deck, whatever its rarity
    std::set<std::string> starting;
    for (const std::string& id : data.tuning.startingDeck)
    {
        starting.insert(countedAs(data.catalog, id));
    }
    bool decks = true;
    for (const auto& [id, card] : data.catalog.cards)
    {
        if (card.rarity == rules::Rarity::Mended)
        {
            continue;
        }
        const CardNumbers& c = counts.cards[id];
        text += "card " + id + " offered " + number(c.offered) + " taken " +
                number(c.taken) + " drawn " + number(c.drawn) + " played " +
                number(c.played) + " passed " + number(c.passed) + " runs " +
                number(c.runs) + " won " + number(c.won) + "\n";
        decks = decks &&
                (starting.count(id) > 0 || won == 0 || c.won * 10 < won * 9);
    }
    for (const auto& [id, find] : data.catalog.finds)
    {
        const FindNumbers& f = counts.finds[id];
        text += "find " + id + " offered " + number(f.offered) + " taken " +
                number(f.taken) + " gained " + number(f.gained) + " runs " +
                number(f.runs) + " won " + number(f.won) + "\n";
    }
    // From Part 5's review: a batch with a stopped run meets no target
    const long long runs = static_cast<long long>(lines.size());
    const bool wins = stopped == 0 && runs > 0 && won * 5 >= runs &&
                      won * 3 <= runs;
    text += std::string("target wins ") + (wins ? "yes" : "no") + "\n";
    text += std::string("target losses ") +
            (stopped == 0 && lostLate * 2 > lost ? "yes" : "no") + "\n";
    text += std::string("target decks ") +
            (stopped == 0 && decks ? "yes" : "no") + "\n";
    return text;
}
