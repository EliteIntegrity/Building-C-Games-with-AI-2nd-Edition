// Our own soak test of the supplies, from Chapter 31, beside Chapter 16's in
// contracts/Chapter16SoakTests.cpp, which picks among the choices it lists,
// none of which packs: runs of choices picked at random from those allowed,
// packing among them, all end, add up and replay to their hashes, and the
// pack holds only Used-up cards, never more than PACK_SIZE, each fight
// starting with the pack's cards in its hand, in order, and ending with the
// pack less each supply it played, by its number, not its card, as many of
// them pack and play supplies, and every other fight keeps them.
#include <cstddef>   // std::size_t, for places in lists
#include <cstdint>   // std::uint32_t, for seeds
#include <string>    // std::string, for ids
#include <vector>    // std::vector, for choices, packs and numbers
#include "doctest/doctest.h"
#include "rules/Run.h"
#include "../contracts/Chapter16Helpers.h"

using namespace rules;

namespace
{

// Every choice a run might allow now, but the dev screen's commands, as
// Chapter 16's soak lists them, and from Chapter 31 packing each card
// offered too
std::vector<Choice> candidates(const Run& run)
{
    const RunState& state = run.state();
    const int deck = static_cast<int>(state.deck.size());
    std::vector<Choice> all = {Choice::skipCards(), Choice::rest(),
                               Choice::trim(), Choice::moveOn()};
    for (int column = 0; column < COLUMNS; ++column)
    {
        all.push_back(Choice::path(column));
    }
    if (run.fight() != nullptr)
    {
        const FightState& fight = run.fight()->state();
        all.push_back(Choice::endTurn());
        for (int card = 0; card < static_cast<int>(fight.hand.size()); ++card)
        {
            all.push_back(Choice::play(card, NO_TARGET));
            for (int enemy = 0; enemy < static_cast<int>(fight.enemies.size());
                 ++enemy)
            {
                all.push_back(Choice::play(card, enemy));
            }
        }
    }
    for (int place = 0; place < static_cast<int>(state.offer.size()); ++place)
    {
        all.push_back(Choice::takeCard(place));
        all.push_back(Choice::packCard(place));
    }
    for (int place = 0; place < 10; ++place)
    {
        all.push_back(Choice::buyCard(place));
        all.push_back(Choice::buyFind(place));
    }
    for (int card = NO_CARD; card < deck; ++card)
    {
        all.push_back(Choice::mend(card));
        all.push_back(Choice::leaveCard(card));
        for (int option = 0; option < 3; ++option)
        {
            all.push_back(Choice::option(option, card));
        }
    }
    return all;
}

// Whether a choice plays one of the run's fight's supplies
bool isSupply(const Run& run, const Choice& choice)
{
    if (choice.kind != ChoiceKind::Play || run.fight() == nullptr)
    {
        return false;
    }
    const FightState& fight = run.fight()->state();
    const int number =
        fight.hand[static_cast<std::size_t>(choice.card)].number;
    for (const int supply : fight.supplies)
    {
        if (supply == number)
        {
            return true;
        }
    }
    return false;
}

// What a run's fight began with and has played so far, as the soak sees
// its events: the pack it started with, the numbers its supplies were
// given, in the pack's order, and the numbers of the cards it has played
struct Watched
{
    std::vector<std::string> pack;
    std::vector<int> supplies;
    std::vector<int> played;
};

// The pack a fight should leave: the one it started with, less each supply
// whose number one of its Played events has, in order
std::vector<std::string> leftOf(const Watched& fight)
{
    std::vector<std::string> left;
    for (std::size_t one = 0; one < fight.pack.size(); ++one)
    {
        bool played = false;
        for (const int number : fight.played)
        {
            played = played || (one < fight.supplies.size() &&
                                number == fight.supplies[one]);
        }
        if (!played)
        {
            left.push_back(fight.pack[one]);
        }
    }
    return left;
}

// Checks a fight that has just started, from its FightStarted event at this
// place among the run's events: after the deck's shuffle, if it has one,
// each of the pack's cards comes into the hand, in order, numbered from the
// deck's size, as the fight's supplies say
void checkStart(const Run& run, std::size_t at, const Watched& fight)
{
    const std::vector<Event>& events = run.events();
    std::size_t next = at + 1;
    if (next < events.size() && events[next].kind == EventKind::Shuffled)
    {
        ++next;
    }
    const std::size_t deck = run.state().deck.size();
    REQUIRE(fight.supplies.size() == fight.pack.size());
    for (std::size_t one = 0; one < fight.pack.size(); ++one)
    {
        CAPTURE(one);
        REQUIRE(next + one < events.size());
        const Event& added = events[next + one];
        CHECK(added.kind == EventKind::CardAdded);
        CHECK(added.pile == Pile::Hand);
        CHECK(added.card ==
              Card{fight.pack[one], static_cast<int>(deck + one)});
        CHECK(fight.supplies[one] == static_cast<int>(deck + one));
    }
}

}

TEST_CASE("Runs of choices at random, packing among them, all end, add up "
          "and replay, with the pack only ever Used-up cards, as many play")
{
    // Each run's deck holds a Lamp Oil and a Flare too, the cards it can
    // pack, so a supply is often in a fight beside the same card drawn from
    // the deck, and which of them was played matters
    const Catalog catalog = chapter16Catalog();
    std::vector<std::string> deck = starterDeck();
    deck.push_back("lamp_oil");
    deck.push_back("flare");
    int packing = 0;   // runs that packed a card
    int supplied = 0;  // supplies played, in all the runs
    int ended = 0;     // fights that ended with something in the pack
    for (std::uint32_t seed = 1; seed <= 60; ++seed)
    {
        CAPTURE(seed);
        const RunSetup setup =
            newRun(catalog, RunTuning{}, deck, 50, seed, 99);
        Run run(catalog, setup);
        Rng dice(seed);
        bool packed = false;
        Watched fight;
        int fights = 0;   // the fights the run has started
        int made = 0;
        for (; made < 5000; ++made)
        {
            const RunPhase phase = run.state().phase;
            if (phase == RunPhase::Won || phase == RunPhase::Lost)
            {
                break;
            }
            // In every other fight, the supplies are kept, so a card drawn
            // from the deck that's the same as one is played alone
            std::vector<Choice> allowed;
            for (const Choice& choice : candidates(run))
            {
                if (run.canApply(choice) &&
                    !(fights % 2 == 0 && isSupply(run, choice)))
                {
                    allowed.push_back(choice);
                }
            }
            REQUIRE_FALSE(allowed.empty());
            const Choice choice = allowed[static_cast<std::size_t>(
                dice.range(0, static_cast<int>(allowed.size()) - 1))];
            packed = packed || choice.kind == ChoiceKind::PackCard;
            const std::vector<std::string> before = run.state().pack;
            const std::size_t from = run.events().size();
            REQUIRE(run.apply(choice));

            // The pack, as it's checked
            const RunState& state = run.state();
            CHECK(state.pack.size() <= static_cast<std::size_t>(PACK_SIZE));
            for (const std::string& id : state.pack)
            {
                CHECK(catalog.findCard(id)->usedUp);
            }

            // Each fight, as it starts and as it ends, by the choice's
            // events, which can start one and end it too
            const std::vector<Event>& events = run.events();
            for (std::size_t at = from; at < events.size(); ++at)
            {
                const Event& event = events[at];
                if (event.kind == EventKind::FightStarted)
                {
                    REQUIRE(run.fight() != nullptr);
                    ++fights;
                    fight = Watched{before, run.fight()->state().supplies,
                                    {}};
                    checkStart(run, at, fight);
                }
                else if (event.kind == EventKind::Played)
                {
                    fight.played.push_back(event.card.number);
                    for (const int number : fight.supplies)
                    {
                        supplied += number == event.card.number ? 1 : 0;
                    }
                }
                else if (event.kind == EventKind::FightWon ||
                         event.kind == EventKind::FightLost)
                {
                    CHECK(state.pack == leftOf(fight));
                    ended += fight.pack.empty() ? 0 : 1;
                }
            }
        }
        REQUIRE(made < 5000);
        packing += packed ? 1 : 0;
        checkRunEventsAddUp(run, setup);

        Run again(catalog, setup);
        REQUIRE(replay(again, run.record()));
        CHECK(again.state().describe() == run.state().describe());
        CHECK(again.hash() == run.hash());
    }

    // Lamp Oil and Flare are among the cards offered, so many runs pack
    // one, and play it, and many fights end with one
    CHECK(packing > 10);
    CHECK(supplied > 10);
    CHECK(ended > 10);
}
