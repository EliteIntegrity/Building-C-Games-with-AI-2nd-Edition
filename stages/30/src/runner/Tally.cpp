// How a batch's numbers are counted, run by run, and written as the lines of
// numbers.txt, as Tally.h says.
#include "Tally.h"
#include <cstddef>   // std::size_t, for places in lists
#include <set>       // std::set, for the cards and finds a run ended with
#include <vector>    // std::vector, for the legal Choices
#include "rules/Card.h"
#include "rules/Event.h"
#include "rules/Map.h"
#include "rules/Run.h"

namespace runner
{

namespace
{

// A place's kind as numbers.txt names it, as tuning.json's places do
const char* kindName(rules::PlaceKind kind)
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

// A level's zone as numbers.txt names it, as rules::zoneOf() gives it
const char* zoneName(int level)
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

// The kind of the place on this map where the run's View says the hero is
// now, or "?" above the map
std::string kindHere(const rules::Map& map, const rules::RunView& view)
{
    const rules::Place* place = map.placeAt(view.level, view.column);
    return place == nullptr ? "?" : kindName(place->kind);
}

// What a choice that pays silver pays for, as numbers.txt names it: a card,
// a find, leaving a card behind, or else a discovery's option
const char* spentOn(const rules::Choice& choice)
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

// The thing at this place in a list, or nullptr if the place is outside it
template <typename Thing>
const Thing* at(const std::vector<Thing>& list, int place)
{
    return place >= 0 && static_cast<std::size_t>(place) < list.size()
               ? &list[static_cast<std::size_t>(place)]
               : nullptr;
}

// One run as it's counted: its front, and the tallies it adds to. From
// Part 5's review, it sees the run as the bot does, through its View, its
// events and its fight's View, with the map the setup it starts from made,
// as the architecture asks of every part but the tests
class RunCounter
{
public:
    // Starts counting the run of this setup, into these counts
    RunCounter(const content::Content& data,
               const std::map<std::string, std::string>& mendedFrom,
               const rules::RunSetup& setup, Tally::Counts& counts)
        : data_(data), mendedFrom_(mendedFrom), map_(setup.map),
          run_(data.catalog, setup), view_(run_.view()), counts_(counts),
          seen_(run_.events().size())
    {
        for (const rules::Place& place : setup.map.places)
        {
            ++counts_.onMaps[kindName(place.kind)];
        }
        counts_.silver["start"] += setup.silver;
    }

    // Makes the choice, counting what it takes and passes over, and what
    // it brings about. Returns false if the run refuses it
    bool make(const rules::Choice& choice)
    {
        const rules::RunPhase phase = view_.phase;
        countChoice(choice);
        if (!run_.apply(choice))
        {
            return false;
        }

        // In a fight, nothing the run's View shows changes until the fight
        // ends, as Run.h says, so it's read again only then, or after a
        // choice made between fights, which keeps the count quick
        if (phase != rules::RunPhase::Fight || fightEnded())
        {
            view_ = run_.view();
        }
        if (choice.kind == rules::ChoiceKind::Path)
        {
            ++counts_.visited[kindHere(map_, view_)];
        }
        for (; seen_ < run_.events().size(); ++seen_)
        {
            countEvent(run_.events()[seen_], choice);
        }
        if (view_.phase != phase)
        {
            countOffer();
        }
        return true;
    }

    // The run's View now
    const rules::RunView& view() const
    {
        return view_;
    }

    // Counts how the run ended, won or not, with the cards and finds it
    // ended with, and gives its hash
    std::uint64_t end(bool won)
    {
        counts_.silver["end"] += view_.silver;
        std::set<std::string> cards;
        for (const std::string& card : view_.deck)
        {
            cards.insert(countedAs(card));
        }
        for (const std::string& card : cards)
        {
            ++counts_.cards[card].runs;
            counts_.cards[card].won += won ? 1 : 0;
        }
        std::set<std::string> finds;
        for (const rules::Find& find : view_.finds)
        {
            finds.insert(find.id);
        }
        for (const std::string& find : finds)
        {
            ++counts_.finds[find].runs;
            counts_.finds[find].won += won ? 1 : 0;
        }
        return run_.hash();
    }

private:
    // Whether the events the choice just made brought about end a fight
    bool fightEnded() const
    {
        for (std::size_t event = seen_; event < run_.events().size(); ++event)
        {
            const rules::EventKind kind = run_.events()[event].kind;
            if (kind == rules::EventKind::FightWon ||
                kind == rules::EventKind::FightLost)
            {
                return true;
            }
        }
        return false;
    }

    // The card a card's id counts as: itself, or for a mended form, the
    // card it was mended from
    const std::string& countedAs(const std::string& id) const
    {
        const auto found = mendedFrom_.find(id);
        return found == mendedFrom_.end() ? id : found->second;
    }

    // Counts each card in the hand that a Play of was legal as the turn is
    // ended, once for each copy, by the fight's allowed() just before
    void countPassed()
    {
        const rules::Fight* fight = run_.fight();
        if (fight == nullptr)
        {
            return;
        }
        const rules::FightView view = fight->view();
        const std::vector<rules::Choice> legal = run_.allowed();
        for (std::size_t card = 0; card < view.hand.size(); ++card)
        {
            for (const rules::Choice& other : legal)
            {
                if (other.kind == rules::ChoiceKind::Play &&
                    other.card == static_cast<int>(card))
                {
                    ++counts_.cards[countedAs(view.hand[card].id)].passed;
                    break;
                }
            }
        }
    }

    // Counts each card and find a discovery's option offers, or, for the
    // option taken, takes
    void countOptions(const rules::DiscoveryDef& discovery, int taken)
    {
        for (std::size_t place = 0; place < discovery.options.size(); ++place)
        {
            if (taken >= 0 && static_cast<int>(place) != taken)
            {
                continue;
            }
            for (const rules::Outcome& outcome :
                 discovery.options[place].outcomes)
            {
                const bool card = outcome.kind == rules::OutcomeKind::AddCard;
                const bool find =
                    outcome.kind == rules::OutcomeKind::GainFind &&
                    !outcome.find.empty();
                if (card)
                {
                    long long& count =
                        taken < 0 ? counts_.cards[outcome.card].offered
                                  : counts_.cards[outcome.card].taken;
                    ++count;
                }
                if (find)
                {
                    long long& count =
                        taken < 0 ? counts_.finds[outcome.find].offered
                                  : counts_.finds[outcome.find].taken;
                    ++count;
                }
            }
        }
    }

    // Counts what the choice about to be made takes, or passes over
    void countChoice(const rules::Choice& choice)
    {
        const rules::DiscoveryDef* discovery =
            data_.catalog.findDiscovery(view_.discovery);
        const std::string* offered = at(view_.offer, choice.card);
        const rules::Ware* card = at(view_.stock.cards, choice.card);
        const rules::Ware* find = at(view_.stock.finds, choice.card);
        switch (choice.kind)
        {
        case rules::ChoiceKind::EndTurn:
            countPassed();
            break;
        case rules::ChoiceKind::TakeCard:
            counts_.cards[offered != nullptr ? *offered : ""].taken += 1;
            break;
        case rules::ChoiceKind::BuyCard:
            counts_.cards[card != nullptr ? card->id : ""].taken += 1;
            break;
        case rules::ChoiceKind::BuyFind:
            counts_.finds[find != nullptr ? find->id : ""].taken += 1;
            break;
        case rules::ChoiceKind::Option:
            if (discovery != nullptr && choice.target >= 0)
            {
                countOptions(*discovery, choice.target);
            }
            break;
        default:
            break;
        }
    }

    // Counts what the run offers now, as its phase has just begun: a
    // reward's cards, a trader's cards and finds, or a discovery's
    void countOffer()
    {
        if (view_.phase == rules::RunPhase::Reward)
        {
            for (const std::string& card : view_.offer)
            {
                ++counts_.cards[card].offered;
            }
        }
        if (view_.phase == rules::RunPhase::Trader)
        {
            for (const rules::Ware& ware : view_.stock.cards)
            {
                ++counts_.cards[ware.id].offered;
            }
            for (const rules::Ware& ware : view_.stock.finds)
            {
                ++counts_.finds[ware.id].offered;
            }
        }
        const rules::DiscoveryDef* discovery =
            data_.catalog.findDiscovery(view_.discovery);
        if (view_.phase == rules::RunPhase::Discovery && discovery != nullptr)
        {
            countOptions(*discovery, -1);
        }
    }

    // Counts a fight's end: its turns, the health it cost, and the Light it
    // ended at, by the fight's View as it ended
    void countFightEnd(bool won)
    {
        Tally::FightTally& tally = counts_.fights[fight_];
        const rules::Fight* fight = run_.fight();
        const int light = fight == nullptr ? 0 : fight->view().light;
        ++tally.fights;
        tally.won += won ? 1 : 0;
        tally.turns += turn_;
        tally.health += health_;
        health_ = 0;
        fighting_ = false;
        tally.bright += light >= 4 ? 1 : 0;
        tally.dim += light >= 1 && light <= 3 ? 1 : 0;
        tally.dark += light == 0 ? 1 : 0;
    }

    // Adds to the health the hero lost: to the fight going on, which counts
    // it as it ends, so a stopped run's last fight costs nothing, as it's
    // never counted; or, once a fight is over, as the next hasn't started,
    // to that fight's, as it always was
    void addHealth(long long amount)
    {
        (fighting_ ? health_ : counts_.fights[fight_].health) += amount;
    }

    // Counts one of the events the choice brought about
    void countEvent(const rules::Event& event, const rules::Choice& choice)
    {
        const bool hero = event.who == rules::HERO;
        switch (event.kind)
        {
        case rules::EventKind::FightStarted:
            fight_ = kindHere(map_, view_) + " " + zoneName(view_.level);
            turn_ = 0;
            health_ = 0;
            fighting_ = true;
            break;
        case rules::EventKind::TurnStarted:
            turn_ = event.amount;
            break;
        case rules::EventKind::Damaged:
            addHealth(hero ? event.amount : 0);
            break;
        case rules::EventKind::Healed:
            addHealth(hero ? -event.amount : 0);
            break;
        case rules::EventKind::FightWon:
        case rules::EventKind::FightLost:
            countFightEnd(event.kind == rules::EventKind::FightWon);
            break;
        case rules::EventKind::Drew:
            ++counts_.cards[countedAs(event.card.id)].drawn;
            break;
        case rules::EventKind::Played:
            ++counts_.cards[countedAs(event.card.id)].played;
            break;
        case rules::EventKind::FindGained:
            ++counts_.finds[event.id].gained;
            break;
        case rules::EventKind::SilverChanged:
            if (event.amount > 0)
            {
                counts_.silver["earned"] += event.amount;
                counts_.silver["earned " + kindHere(map_, view_)] +=
                    event.amount;
            }
            else
            {
                counts_.silver["spent"] -= event.amount;
                counts_.silver[std::string("spent ") + spentOn(choice)] -=
                    event.amount;
            }
            break;
        default:
            break;
        }
    }

    const content::Content& data_;
    const std::map<std::string, std::string>& mendedFrom_;
    rules::Map map_;         // the run's map, as its setup made it
    rules::Run run_;
    rules::RunView view_;    // the run's View, as the last choice left it
    Tally::Counts& counts_;
    std::size_t seen_ = 0;   // the run's events counted so far
    std::string fight_;      // "<kind> <zone>" of the fight going on, or
                             // the last one
    long long turn_ = 0;     // its last TurnStarted's turn
    long long health_ = 0;   // what the fight going on has cost so far
    bool fighting_ = false;  // whether a fight is going on
};

}

Tally::Tally(const content::Content& data) : data_(data)
{
    // A mended form counts as the first card, by id, mended into it
    for (const auto& [id, card] : data.catalog.cards)
    {
        if (!card.mended.empty())
        {
            mendedFrom_.emplace(card.mended, id);
        }
    }
}

std::optional<Tally::Replayed> Tally::count(const rules::Record& record)
{
    if (!record.run || record.version != rules::RULES_VERSION ||
        record.fingerprint != data_.fingerprint)
    {
        return std::nullopt;
    }
    const rules::RunSetup setup = rules::newRun(
        data_.catalog, data_.tuning.run, data_.tuning.startingDeck,
        data_.tuning.startingHealth, record.seed, data_.fingerprint);
    if (!rules::checkRunSetup(data_.catalog, setup).empty())
    {
        return std::nullopt;
    }

    // A run that refuses a choice is counted not at all
    const Counts before = counts_;
    RunCounter counter(data_, mendedFrom_, setup, counts_);
    for (const rules::Choice& choice : record.choices)
    {
        if (!counter.make(choice))
        {
            counts_ = before;
            return std::nullopt;
        }
    }

    // From Part 5's review, it's counted as its replay ended, which the
    // caller holds its line in runs.txt to
    const rules::RunPhase phase = counter.view().phase;
    const int level = counter.view().level;
    const bool won = phase == rules::RunPhase::Won;
    const bool lost = phase == rules::RunPhase::Lost;
    ++counts_.runs;
    counts_.won += won ? 1 : 0;
    counts_.stopped += !won && !lost ? 1 : 0;
    counts_.lostOn[level] += lost ? 1 : 0;
    return Replayed{counter.end(won), phase, level};
}

}
