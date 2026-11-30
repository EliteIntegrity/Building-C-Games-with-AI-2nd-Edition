// Chapter 31's tests of the supplies in a fight: how they come into the
// hand, stay there and are used up, a run's fight's supplies and what's left
// of the pack once it's over, and a run that packs, saved and loaded.
#include <cstdint>   // std::uint64_t, for hashes
#include <optional>  // std::optional, for a record read back
#include <string>    // std::string, for ids and records as text
#include <vector>    // std::vector, for decks, packs, events and hashes
#include "doctest/doctest.h"
#include "rules/Record.h"
#include "rules/Run.h"
#include "rules/StarterFight.h"
#include "Chapter16Helpers.h"
#include "Chapter31Helpers.h"
#include "DataHelpers.h"
#include "TestHelpers.h"

using namespace rules;

namespace
{

// A fight of the test catalog against a dummy, which never moves, with six
// Braces drawn in their order and Lamp Oil and Flare as its supplies
FightSetup suppliedFight()
{
    FightSetup setup = setupWith(copies("brace", 6), {"dummy"});
    setup.supplies = {"lamp_oil", "flare"};
    return setup;
}

// The place in the fight's hand of the card with this number, or -1
int handPlaceOf(const Fight& fight, int number)
{
    const std::vector<Card>& hand = fight.state().hand;
    for (std::size_t place = 0; place < hand.size(); ++place)
    {
        if (hand[place].number == number)
        {
            return static_cast<int>(place);
        }
    }
    return -1;
}

// Whether a pile holds the card with this number
bool holds(const std::vector<Card>& pile, int number)
{
    for (const Card& card : pile)
    {
        if (card.number == number)
        {
            return true;
        }
    }
    return false;
}

}

TEST_CASE("A fight's supplies come into the hand as it starts, as added cards")
{
    const Catalog catalog = testCatalog();
    const FightSetup setup = suppliedFight();
    REQUIRE(checkSetup(catalog, setup) == "");
    Fight fight(catalog, setup);

    // After FightStarted, before the first turn and its draws, each supply
    // comes into the hand, in order, numbered from the deck's size on
    const std::vector<Event>& events = fight.events();
    REQUIRE(events.size() > 3);
    CHECK(kindsOf({events.begin(), events.begin() + 4}) ==
          std::vector<EventKind>{EventKind::FightStarted, EventKind::CardAdded,
                                 EventKind::CardAdded, EventKind::TurnStarted});
    CHECK(events[1].card == Card{"lamp_oil", 6});
    CHECK(events[1].pile == Pile::Hand);
    CHECK(events[2].card == Card{"flare", 7});
    CHECK(events[2].pile == Pile::Hand);
    CHECK(idsOf(fight.state().hand) ==
          std::vector<std::string>{"lamp_oil", "flare", "brace", "brace",
                                   "brace", "brace", "brace"});
    CHECK(fight.state().supplies == std::vector<int>{6, 7});
    CHECK(fight.view().supplies == std::vector<int>{6, 7});
    checkEventsAddUp(fight, setup);

    // The next card added has the next number
    const std::vector<Event> given = choose(fight, Choice::giveCard("brace"));
    REQUIRE(given.size() == 1);
    CHECK(given[0].card == Card{"brace", 8});

    // A fight with no supplies, a practice fight among them, has none
    const content::Content& data = realData();
    const FightSetup practice =
        starterFight(Foe::PaleCrawler, data.tuning.startingDeck,
                     data.tuning.startingHealth, 7);
    CHECK(practice.supplies.empty());
    const Fight plain(data.catalog, practice);
    CHECK(plain.state().supplies.empty());
    CHECK(plain.view().supplies.empty());
}

TEST_CASE("Only a Used-up card the catalog has can be a fight's supply")
{
    const Catalog catalog = testCatalog();
    FightSetup setup = suppliedFight();
    setup.supplies = {"lamp_oil_mended"};
    CHECK(checkSetup(catalog, setup) == "");
    setup.supplies = {"brace"};
    CHECK(checkSetup(catalog, setup) != "");
    setup.supplies = {"lamp_oil", "no_such_card"};
    CHECK(checkSetup(catalog, setup) != "");
}

TEST_CASE("A supply stays in the hand as the turn ends, until it's played")
{
    const Catalog catalog = testCatalog();
    const FightSetup setup = suppliedFight();
    Fight fight(catalog, setup);

    // Ending the turn discards the Braces, and keeps the supplies, in order
    const std::vector<Event> ended = choose(fight, Choice::endTurn());
    for (const Card& card : cardsOf(ended, EventKind::Discarded))
    {
        CHECK(card.number < 6);
    }
    REQUIRE(fight.state().hand.size() >= 2);
    CHECK(fight.state().hand[0] == Card{"lamp_oil", 6});
    CHECK(fight.state().hand[1] == Card{"flare", 7});

    // Played, a supply goes where its card goes, the used-up pile, and it's
    // still a supply there
    const int light = fight.state().light;
    const std::vector<Event> played = choose(fight, Choice::play(0, NO_TARGET));
    CHECK(cardsOf(played, EventKind::UsedUp) ==
          std::vector<Card>{Card{"lamp_oil", 6}});
    CHECK(holds(fight.state().usedUpPile, 6));
    CHECK_FALSE(holds(fight.state().hand, 6));
    CHECK(fight.state().light == light + 3);
    CHECK(fight.state().supplies == std::vector<int>{6, 7});
    choose(fight, Choice::endTurn());
    CHECK(holds(fight.state().hand, 7));
    CHECK_FALSE(holds(fight.state().hand, 6));
    checkEventsAddUp(fight, setup);
}

TEST_CASE("A run's fight has the pack as its supplies, and it keeps the rest")
{
    Run run(suppliesCatalog(), suppliesSetup({"lamp_oil", "flare"}));
    choose(run, Choice::path(BOSS_COLUMN));
    REQUIRE(run.state().phase == RunPhase::Fight);
    const Fight& fight = *run.fight();
    const int deck = static_cast<int>(run.state().deck.size());
    CHECK(fight.state().supplies == std::vector<int>{deck, deck + 1});
    REQUIRE(fight.state().hand.size() >= 2);
    CHECK(fight.state().hand[0] == Card{"lamp_oil", deck});
    CHECK(fight.state().hand[1] == Card{"flare", deck + 1});

    // During the fight, the pack is as it was as the fight began
    choose(run, Choice::play(0, NO_TARGET));
    CHECK(run.state().pack ==
          std::vector<std::string>{"lamp_oil", "flare"});
    CHECK(run.view().pack == run.state().pack);

    // Once it's won, the one played is gone, and the other stays. The run
    // makes no event of its own for it: after the fight's last, there's the
    // silver and the offer, as before
    const std::size_t from = run.events().size();
    fightKeepingSupplies(run);
    REQUIRE(run.state().phase == RunPhase::Reward);
    CHECK(run.state().pack == std::vector<std::string>{"flare"});
    CHECK(run.view().pack == run.state().pack);
    std::vector<EventKind> after;
    for (std::size_t event = from; event < run.events().size(); ++event)
    {
        after.push_back(run.events()[event].kind);
    }
    REQUIRE(after.size() >= 3);
    CHECK(std::vector<EventKind>(after.end() - 3, after.end()) ==
          std::vector<EventKind>{EventKind::FightWon,
                                 EventKind::SilverChanged,
                                 EventKind::CardsOffered});

    // The next fight has what's left, numbered from the deck's size again
    choose(run, Choice::skipCards());
    choose(run, Choice::path(BOSS_COLUMN));
    REQUIRE(run.state().phase == RunPhase::Fight);
    CHECK(run.fight()->state().supplies == std::vector<int>{deck});
    CHECK(run.fight()->state().hand[0] == Card{"flare", deck});

    // A fight that plays none keeps them all
    CHECK(atFirstOffer({"lamp_oil", "flare"}).state().pack ==
          std::vector<std::string>{"lamp_oil", "flare"});
}

TEST_CASE("A run that packs, plays a supply and keeps one, saved and loaded")
{
    const RunSetup setup = suppliesSetup();
    Run run(suppliesCatalog(), setup);
    std::vector<std::uint64_t> hashes = {run.hash()};
    const auto make = [&run, &hashes](const Choice& choice)
    {
        REQUIRE(run.apply(choice));
        hashes.push_back(run.hash());
    };
    const auto fight = [&run, &make]
    {
        while (run.state().phase == RunPhase::Fight)
        {
            REQUIRE(run.choices().size() < 5000);
            make(keepingSupplies(*run.fight()));
        }
    };

    // Lamp Oil packed at the first offer, and Flare at the second
    make(Choice::path(BOSS_COLUMN));
    fight();
    REQUIRE(run.state().phase == RunPhase::Reward);
    make(Choice::packCard(placeOf(run.state().offer, "lamp_oil")));
    make(Choice::path(BOSS_COLUMN));
    fight();
    REQUIRE(run.state().phase == RunPhase::Reward);
    make(Choice::packCard(placeOf(run.state().offer, "flare")));
    REQUIRE(run.state().pack ==
            std::vector<std::string>{"lamp_oil", "flare"});

    // The third fight plays the Lamp Oil, and keeps the Flare
    make(Choice::path(BOSS_COLUMN));
    REQUIRE(run.state().phase == RunPhase::Fight);
    const std::vector<int> supplies = run.fight()->state().supplies;
    REQUIRE(supplies.size() == 2);
    make(Choice::play(handPlaceOf(*run.fight(), supplies[0]), NO_TARGET));
    fight();
    REQUIRE(run.state().phase == RunPhase::Reward);
    CHECK(run.state().pack == std::vector<std::string>{"flare"});
    make(Choice::skipCards());
    make(Choice::path(BOSS_COLUMN));
    REQUIRE(run.state().phase == RunPhase::Fight);
    CHECK(run.fight()->state().hand[0].id == "flare");

    // Saved after any choice and loaded, it's the run it was then
    const Record whole = run.record();
    REQUIRE(hashes.size() == whole.choices.size() + 1);
    for (std::size_t made = 0; made <= whole.choices.size(); ++made)
    {
        CAPTURE(made);
        Record cut = whole;
        cut.choices.resize(made);
        const std::optional<Record> loaded = Record::fromText(cut.toText());
        REQUIRE(loaded.has_value());
        Run again(suppliesCatalog(), setup);
        REQUIRE(replay(again, *loaded));
        CHECK(again.hash() == hashes[made]);
    }
}
