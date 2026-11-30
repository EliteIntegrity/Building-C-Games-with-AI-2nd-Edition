// Chapter 16's tests of the places on the way down: camps, the trader,
// caches and discoveries, and what the lamplight shows of the map
#include <cstddef>   // std::size_t, for places in lists
#include <set>       // std::set, for checking offers are all different
#include <string>    // std::string, for ids
#include <vector>    // std::vector, for decks and offers
#include "doctest/doctest.h"
#include "TestHelpers.h"

using namespace rules;

// A run of the test catalog's, on this map
static RunSetup onMap(const Map& map)
{
    RunSetup setup;
    setup.seed = 1;
    setup.tuning = runTuning();
    setup.map = map;
    return setup;
}

// The test catalog, with only this one of its discoveries
static Catalog onlyDiscovery(const std::string& id)
{
    Catalog catalog = runCatalog();
    DiscoveryDef kept = catalog.discoveries.at(id);
    catalog.discoveries.clear();
    catalog.discoveries[id] = kept;
    return catalog;
}

// Camps

TEST_CASE("A camp's rest heals 15, but never past full")
{
    Catalog catalog = onlyDiscovery("cut");
    Run run(catalog, onMap(line({PlaceKind::Discovery, PlaceKind::Camp})));
    REQUIRE(run.apply(Choice::path(0)));
    REQUIRE(run.apply(Choice::pick(0)));
    CHECK(run.state().health == 30);
    REQUIRE(run.apply(Choice::path(1)));
    REQUIRE(run.state().phase == RunPhase::Camp);
    REQUIRE(run.apply(Choice::rest()));
    CHECK(run.state().health == 45);
    CHECK(run.state().phase == RunPhase::Path);

    Run full(catalog, onMap(line({PlaceKind::Camp})));
    REQUIRE(full.apply(Choice::path(0)));
    REQUIRE(full.apply(Choice::rest()));
    CHECK(full.state().health == 50);
}

TEST_CASE("A camp's trim raises the lamp's level by 1, up to 10")
{
    Catalog catalog = runCatalog();
    Run run(catalog, onMap(line({PlaceKind::Camp})));
    REQUIRE(run.apply(Choice::path(0)));
    REQUIRE(run.apply(Choice::trim()));
    CHECK(run.state().lamp == 7);
    const Event* changed = lastEvent(run, EventKind::LampChanged);
    REQUIRE(changed != nullptr);
    CHECK(changed->amount == 7);

    RunSetup bright = onMap(line({PlaceKind::Camp}));
    bright.tuning.startingLamp = 10;
    Run full(catalog, bright);
    REQUIRE(full.apply(Choice::path(0)));
    CHECK_FALSE(full.canApply(Choice::trim()));
}

TEST_CASE("A camp mends a card into its mended form, if it has one")
{
    Catalog catalog = runCatalog();
    RunSetup setup = onMap(line({PlaceKind::Camp}));
    setup.tuning.startingDeck = {"jab", "brace"};
    Run run(catalog, setup);
    REQUIRE(run.apply(Choice::path(0)));
    CHECK_FALSE(run.canApply(Choice::mend(0)));
    CHECK_FALSE(run.canApply(Choice::mend(2)));
    REQUIRE(run.apply(Choice::mend(1)));
    CHECK(run.state().deck ==
          std::vector<std::string>{"jab", "brace_mended"});
    const Event* mended = lastEvent(run, EventKind::CardMended);
    REQUIRE(mended != nullptr);
    CHECK(mended->id == "brace_mended");
    CHECK(run.state().phase == RunPhase::Path);
}

// The trader

TEST_CASE("The trader offers five cards and two finds, at the tuning's prices")
{
    Catalog catalog = runCatalog();
    RunSetup setup = onMap(line({PlaceKind::Trader}));
    setup.tuning.startingSilver = 1000;
    Run run(catalog, setup);
    REQUIRE(run.apply(Choice::path(0)));
    REQUIRE(run.state().phase == RunPhase::Trader);
    const RunView view = run.view();
    REQUIRE(view.cardsOffered.size() == 5);
    REQUIRE(view.cardPrices.size() == 5);
    std::set<std::string> cards(view.cardsOffered.begin(),
                                view.cardsOffered.end());
    CHECK(cards.size() == 5);
    for (std::size_t i = 0; i < 5; ++i)
    {
        Rarity rarity = catalog.findCard(view.cardsOffered[i])->rarity;
        int price = rarity == Rarity::Common     ? 50
                    : rarity == Rarity::Uncommon ? 75
                    : rarity == Rarity::Rare     ? 150
                                                 : -1;
        CHECK(view.cardPrices[i] == price);
    }
    REQUIRE(view.findsOffered.size() == 2);
    CHECK(view.findsOffered[0] != view.findsOffered[1]);
    CHECK(view.findPrices == std::vector<int>{150, 150});
    CHECK(view.removePrice == 75);
}

TEST_CASE("Buying takes the silver, and takes what's bought off the offer")
{
    Catalog catalog = runCatalog();
    RunSetup setup = onMap(line({PlaceKind::Trader}));
    setup.tuning.startingSilver = 1000;
    Run run(catalog, setup);
    REQUIRE(run.apply(Choice::path(0)));
    const RunView before = run.view();
    REQUIRE(run.apply(Choice::buyCard(0)));
    CHECK(run.state().silver == 1000 - before.cardPrices[0]);
    CHECK(run.state().deck.back() == before.cardsOffered[0]);
    CHECK(run.state().cardsOffered.size() == 4);

    REQUIRE(run.apply(Choice::buyFind(1)));
    CHECK(run.state().silver == 1000 - before.cardPrices[0] - 150);
    CHECK(run.state().finds ==
          std::vector<std::string>{before.findsOffered[1]});
    CHECK(run.state().findsOffered ==
          std::vector<std::string>{before.findsOffered[0]});
}

TEST_CASE("A card can be left behind once at each trader, for its price")
{
    Catalog catalog = runCatalog();
    RunSetup setup = onMap(line({PlaceKind::Trader}));
    setup.tuning.startingSilver = 1000;
    Run run(catalog, setup);
    REQUIRE(run.apply(Choice::path(0)));
    CHECK_FALSE(run.canApply(Choice::remove(10)));
    REQUIRE(run.apply(Choice::remove(0)));
    CHECK(run.state().silver == 925);
    CHECK(run.state().deck.size() == starterDeck().size() - 1);
    CHECK(run.state().removedHere);
    CHECK(run.view().removePrice == 0);
    CHECK_FALSE(run.canApply(Choice::remove(0)));

    REQUIRE(run.apply(Choice::leave()));
    CHECK(run.state().phase == RunPhase::Path);
}

TEST_CASE("The trader refuses what the caver can't pay for")
{
    Catalog catalog = runCatalog();
    Run run(catalog, onMap(line({PlaceKind::Trader})));
    REQUIRE(run.apply(Choice::path(0)));
    CHECK_FALSE(run.canApply(Choice::buyCard(0)));
    CHECK_FALSE(run.canApply(Choice::buyFind(0)));
    CHECK_FALSE(run.canApply(Choice::remove(0)));
    CHECK(run.canApply(Choice::leave()));
}

// Caches

TEST_CASE("A cache gives a find the hero hasn't got, or silver for all")
{
    Catalog catalog = runCatalog();
    Run run(catalog, onMap(line({PlaceKind::Cache})));
    REQUIRE(run.apply(Choice::path(0)));
    REQUIRE(run.state().finds.size() == 1);
    CHECK(lastEvent(run, EventKind::FindGained) != nullptr);
    CHECK(run.state().phase == RunPhase::Path);

    Catalog empty = runCatalog();
    empty.finds.clear();
    Run silver(empty, onMap(line({PlaceKind::Cache})));
    REQUIRE(silver.apply(Choice::path(0)));
    CHECK(silver.state().finds.empty());
    CHECK(silver.state().silver == 50);
}

// Discoveries

TEST_CASE("A discovery offers its options, and does what the chosen one says")
{
    Catalog catalog = onlyDiscovery("fork");
    Run run(catalog, onMap(line({PlaceKind::Discovery})));
    REQUIRE(run.apply(Choice::path(0)));
    REQUIRE(run.state().phase == RunPhase::Discovery);
    CHECK(run.state().discovery == "fork");
    CHECK(run.view().optionsOpen == std::vector<bool>{true, true, false});
    CHECK_FALSE(run.canApply(Choice::pick(2)));
    REQUIRE(run.apply(Choice::pick(1)));
    CHECK(run.state().health == 44);
    CHECK(run.state().deck.back() == "jab");
    CHECK(lastEvent(run, EventKind::HealthLost) != nullptr);
    CHECK(run.state().phase == RunPhase::Path);
}

TEST_CASE("Paying silver at a discovery takes it, and gives what it bought")
{
    Catalog catalog = onlyDiscovery("fork");
    RunSetup setup = onMap(line({PlaceKind::Discovery}));
    setup.tuning.startingSilver = 100;
    Run run(catalog, setup);
    REQUIRE(run.apply(Choice::path(0)));
    REQUIRE(run.apply(Choice::pick(2)));
    CHECK(run.state().silver == 0);
    CHECK(run.state().finds.size() == 1);
}

TEST_CASE("A discovery's choice of a card waits for the caver to make it")
{
    Catalog catalog = onlyDiscovery("chooser");
    for (int option = 0; option < 3; ++option)
    {
        CAPTURE(option);
        Run run(catalog, onMap(line({PlaceKind::Discovery})));
        REQUIRE(run.apply(Choice::path(0)));
        REQUIRE(run.apply(Choice::pick(option)));
        const std::size_t cards = run.state().deck.size();
        if (option == 0)
        {
            REQUIRE(run.state().phase == RunPhase::Reward);
            CHECK(run.state().cardsOffered.size() == 3);
            REQUIRE(run.apply(Choice::pick(0)));
            CHECK(run.state().deck.size() == cards + 1);
        }
        else if (option == 1)
        {
            REQUIRE(run.state().phase == RunPhase::Remove);
            REQUIRE(run.apply(Choice::remove(0)));
            CHECK(run.state().deck.size() == cards - 1);
        }
        else
        {
            REQUIRE(run.state().phase == RunPhase::Mend);
            int brace = 0;
            while (run.state().deck[static_cast<std::size_t>(brace)] !=
                   "brace")
            {
                ++brace;
            }
            REQUIRE(run.apply(Choice::mend(brace)));
            CHECK(run.state().deck[static_cast<std::size_t>(brace)] ==
                  "brace_mended");
        }
        CHECK(run.state().phase == RunPhase::Path);
    }
}

// The lamplight

TEST_CASE("The map shows each place's kind only as far as the light reaches")
{
    Catalog catalog = runCatalog();
    RunSetup setup;
    setup.seed = 3;
    setup.tuning = runTuning();
    Run run(catalog, setup);
    const RunView view = run.view();
    CHECK(view.sight == SIGHT);
    REQUIRE(view.map.places.size() == run.state().map.places.size());
    for (std::size_t i = 0; i < view.map.places.size(); ++i)
    {
        const Place& seen = view.map.places[i];
        const Place& real = run.state().map.places[i];
        CHECK(seen.below == real.below);
        CHECK(seen.kind == (real.level <= SIGHT ? real.kind
                                                : PlaceKind::Unknown));
    }

    setup.finds = {"brass_compass"};
    Run compass(catalog, setup);
    CHECK(compass.view().sight == SIGHT + 2);
}

TEST_CASE("Reaching a place wakes a find's place_entered trigger")
{
    Catalog catalog = onlyDiscovery("cut");
    RunSetup setup = onMap(line({PlaceKind::Discovery, PlaceKind::Cache}));
    setup.finds = {"warm_stone"};
    Run run(catalog, setup);
    REQUIRE(run.apply(Choice::path(0)));
    CHECK(run.state().health == 50);
    REQUIRE(run.apply(Choice::pick(0)));
    CHECK(run.state().health == 30);
    REQUIRE(run.apply(Choice::path(1)));
    CHECK(run.state().health == 32);
}
