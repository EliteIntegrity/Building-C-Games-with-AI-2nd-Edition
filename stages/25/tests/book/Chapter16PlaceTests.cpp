// Chapter 16's tests of the places on the way down: camps, the trader,
// caches and discoveries, and what the lamplight shows of the map
#include <cstddef>   // std::size_t, for places in lists
#include <optional>  // std::optional, for a place's kind as the View has it
#include <set>       // std::set, for checking offers are all different
#include <string>    // std::string, for ids
#include <vector>    // std::vector, for decks and offers
#include "doctest/doctest.h"
#include "TestHelpers.h"

using namespace rules;

// Ours says these in other words, as Chapter16RunTests.cpp says at its top.
// Here too, our trader keeps its wares in its Stock, each with its price
// and marked sold once it's bought, where the book's has lists of what's
// still offered and their prices, which offered() and prices() make from
// ours; and our choices at a discovery are option(), with the card
// leaving or mended, where the book's are pick(), and at a trader
// leaveCard() and moveOn(), where the book's are remove() and leave()

// A run of the test catalog's, on this map
static RunSetup onMap(const Map& map)
{
    return setupOn(map, 1);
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
    REQUIRE(run.apply(Choice::path(LINE_COLUMN)));
    REQUIRE(run.apply(Choice::option(0)));
    CHECK(run.state().health == 30);
    REQUIRE(run.apply(Choice::path(LINE_COLUMN)));
    REQUIRE(run.state().phase == RunPhase::Camp);
    REQUIRE(run.apply(Choice::rest()));
    CHECK(run.state().health == 45);
    CHECK(run.state().phase == RunPhase::Map);

    Run full(catalog, onMap(line({PlaceKind::Camp})));
    REQUIRE(full.apply(Choice::path(LINE_COLUMN)));
    REQUIRE(full.apply(Choice::rest()));
    CHECK(full.state().health == 50);
}

// The book's camp refuses a trim with the lamp at 10, and so, from the
// second check of Chapter 16, does ours. Our LampChanged carries the
// change, where the book's carries the level now
TEST_CASE("A camp's trim raises the lamp's level by 1, up to 10")
{
    Catalog catalog = runCatalog();
    Run run(catalog, onMap(line({PlaceKind::Camp})));
    REQUIRE(run.apply(Choice::path(LINE_COLUMN)));
    REQUIRE(run.apply(Choice::trim()));
    CHECK(run.state().lamp == 7);
    const Event* changed = lastEvent(run, EventKind::LampChanged);
    REQUIRE(changed != nullptr);
    CHECK(changed->amount == 1);   // the change, not the level now

    RunSetup bright = onMap(line({PlaceKind::Camp}));
    bright.lamp = 10;
    Run full(catalog, bright);
    REQUIRE(full.apply(Choice::path(LINE_COLUMN)));
    CHECK_FALSE(full.canApply(Choice::trim()));
}

TEST_CASE("A camp mends a card into its mended form, if it has one")
{
    Catalog catalog = runCatalog();
    RunSetup setup = onMap(line({PlaceKind::Camp}));
    setup.deck = {"jab", "brace"};
    Run run(catalog, setup);
    REQUIRE(run.apply(Choice::path(LINE_COLUMN)));
    CHECK_FALSE(run.canApply(Choice::mend(0)));
    CHECK_FALSE(run.canApply(Choice::mend(2)));
    REQUIRE(run.apply(Choice::mend(1)));
    CHECK(run.state().deck ==
          std::vector<std::string>{"jab", "brace_mended"});
    const Event* mended = lastEvent(run, EventKind::CardMended);
    REQUIRE(mended != nullptr);
    CHECK(mended->id == "brace_mended");
    CHECK(run.state().phase == RunPhase::Map);
}

// The trader

TEST_CASE("The trader offers five cards and two finds, at the tuning's prices")
{
    Catalog catalog = runCatalog();
    RunSetup setup = onMap(line({PlaceKind::Trader}));
    setup.silver = 1000;
    Run run(catalog, setup);
    REQUIRE(run.apply(Choice::path(LINE_COLUMN)));
    REQUIRE(run.state().phase == RunPhase::Trader);
    const RunView view = run.view();
    const std::vector<std::string> cardsOffered = offered(view.stock.cards);
    const std::vector<int> cardPrices = prices(view.stock.cards);
    REQUIRE(cardsOffered.size() == 5);
    REQUIRE(cardPrices.size() == 5);
    std::set<std::string> cards(cardsOffered.begin(), cardsOffered.end());
    CHECK(cards.size() == 5);
    for (std::size_t i = 0; i < 5; ++i)
    {
        Rarity rarity = catalog.findCard(cardsOffered[i])->rarity;
        int price = rarity == Rarity::Common     ? 50
                    : rarity == Rarity::Uncommon ? 75
                    : rarity == Rarity::Rare     ? 150
                                                 : -1;
        CHECK(cardPrices[i] == price);
    }
    const std::vector<std::string> findsOffered = offered(view.stock.finds);
    REQUIRE(findsOffered.size() == 2);
    CHECK(findsOffered[0] != findsOffered[1]);
    CHECK(prices(view.stock.finds) == std::vector<int>{150, 150});
    CHECK(removePrice(view.stock) == 75);
}

TEST_CASE("Buying takes the silver, and takes what's bought off the offer")
{
    Catalog catalog = runCatalog();
    RunSetup setup = onMap(line({PlaceKind::Trader}));
    setup.silver = 1000;
    Run run(catalog, setup);
    REQUIRE(run.apply(Choice::path(LINE_COLUMN)));
    const RunView before = run.view();
    const std::vector<std::string> cardsBefore = offered(before.stock.cards);
    const std::vector<int> pricesBefore = prices(before.stock.cards);
    const std::vector<std::string> findsBefore = offered(before.stock.finds);
    REQUIRE(run.apply(Choice::buyCard(0)));
    CHECK(run.state().silver == 1000 - pricesBefore[0]);
    CHECK(run.state().deck.back() == cardsBefore[0]);
    CHECK(offered(run.state().stock.cards).size() == 4);

    REQUIRE(run.apply(Choice::buyFind(1)));
    CHECK(run.state().silver == 1000 - pricesBefore[0] - 150);
    CHECK(findsHeld(run.state().finds) ==
          std::vector<std::string>{findsBefore[1]});
    CHECK(offered(run.state().stock.finds) ==
          std::vector<std::string>{findsBefore[0]});
}

TEST_CASE("A card can be left behind once at each trader, for its price")
{
    Catalog catalog = runCatalog();
    RunSetup setup = onMap(line({PlaceKind::Trader}));
    setup.silver = 1000;
    Run run(catalog, setup);
    REQUIRE(run.apply(Choice::path(LINE_COLUMN)));
    CHECK_FALSE(run.canApply(Choice::leaveCard(10)));
    REQUIRE(run.apply(Choice::leaveCard(0)));
    CHECK(run.state().silver == 925);
    CHECK(run.state().deck.size() == starterDeck().size() - 1);
    CHECK(run.state().stock.left);
    CHECK(removePrice(run.view().stock) == 0);
    CHECK_FALSE(run.canApply(Choice::leaveCard(0)));

    REQUIRE(run.apply(Choice::moveOn()));
    CHECK(run.state().phase == RunPhase::Map);
}

TEST_CASE("The trader refuses what the caver can't pay for")
{
    Catalog catalog = runCatalog();
    Run run(catalog, onMap(line({PlaceKind::Trader})));
    REQUIRE(run.apply(Choice::path(LINE_COLUMN)));
    CHECK_FALSE(run.canApply(Choice::buyCard(0)));
    CHECK_FALSE(run.canApply(Choice::buyFind(0)));
    CHECK_FALSE(run.canApply(Choice::leaveCard(0)));
    CHECK(run.canApply(Choice::moveOn()));
}

// Caches

// With every find the catalog has already the hero's, the book's cache
// gives 50 silver instead, and so, from the second check of Chapter 16,
// does ours
TEST_CASE("A cache gives a find the hero hasn't got, or silver for all")
{
    Catalog catalog = runCatalog();
    Run run(catalog, onMap(line({PlaceKind::Cache})));
    REQUIRE(run.apply(Choice::path(LINE_COLUMN)));
    REQUIRE(findsHeld(run.state().finds).size() == 1);
    CHECK(lastEvent(run, EventKind::FindGained) != nullptr);
    CHECK(run.state().phase == RunPhase::Map);

    Catalog empty = runCatalog();
    empty.finds.clear();
    Run silver(empty, onMap(line({PlaceKind::Cache})));
    REQUIRE(silver.apply(Choice::path(LINE_COLUMN)));
    CHECK(findsHeld(silver.state().finds).empty());
    CHECK(silver.state().silver == 50);
}

// Discoveries

TEST_CASE("A discovery offers its options, and does what the chosen one says")
{
    Catalog catalog = onlyDiscovery("fork");
    Run run(catalog, onMap(line({PlaceKind::Discovery})));
    REQUIRE(run.apply(Choice::path(LINE_COLUMN)));
    REQUIRE(run.state().phase == RunPhase::Discovery);
    CHECK(run.state().discovery == "fork");
    CHECK(optionsOpen(catalog, run) == std::vector<bool>{true, true, false});
    CHECK_FALSE(run.canApply(Choice::option(2)));
    REQUIRE(run.apply(Choice::option(1)));
    CHECK(run.state().health == 44);
    CHECK(run.state().deck.back() == "jab");
    CHECK(lastEvent(run, EventKind::HealthChanged) != nullptr);
    CHECK(run.state().phase == RunPhase::Map);
}

TEST_CASE("Paying silver at a discovery takes it, and gives what it bought")
{
    Catalog catalog = onlyDiscovery("fork");
    RunSetup setup = onMap(line({PlaceKind::Discovery}));
    setup.silver = 100;
    Run run(catalog, setup);
    REQUIRE(run.apply(Choice::path(LINE_COLUMN)));
    REQUIRE(run.apply(Choice::option(2)));
    CHECK(run.state().silver == 0);
    CHECK(findsHeld(run.state().finds).size() == 1);
}

// Not comparable, so skipped. Our discovery takes the card an option
// leaves behind or mends with the option itself, as Choice::option(option,
// card), so a run has no Remove or Mend phase that waits for the card, and
// the book's remove() and mend() after pick() are our one option(). Run
// with --no-skip, it fails on just that: the second and third options are
// refused with no card. The lines of the book's that ours has no way to say
// are left as comments
TEST_CASE("A discovery's choice of a card waits for the caver to make it" *
          doctest::skip())
{
    Catalog catalog = onlyDiscovery("chooser");
    for (int option = 0; option < 3; ++option)
    {
        CAPTURE(option);
        Run run(catalog, onMap(line({PlaceKind::Discovery})));
        REQUIRE(run.apply(Choice::path(LINE_COLUMN)));
        REQUIRE(run.apply(Choice::option(option)));
        const std::size_t cards = run.state().deck.size();
        if (option == 0)
        {
            REQUIRE(run.state().phase == RunPhase::Reward);
            CHECK(run.state().offer.size() == 3);
            REQUIRE(run.apply(Choice::takeCard(0)));
            CHECK(run.state().deck.size() == cards + 1);
        }
        else if (option == 1)
        {
            // REQUIRE(run.state().phase == RunPhase::Remove);
            // REQUIRE(run.apply(Choice::remove(0)));
            CHECK(run.state().deck.size() == cards - 1);
        }
        else
        {
            // REQUIRE(run.state().phase == RunPhase::Mend);
            int brace = 0;
            while (run.state().deck[static_cast<std::size_t>(brace)] !=
                   "brace")
            {
                ++brace;
            }
            // REQUIRE(run.apply(Choice::mend(brace)));
            CHECK(run.state().deck[static_cast<std::size_t>(brace)] ==
                  "brace_mended");
        }
        CHECK(run.state().phase == RunPhase::Map);
    }
}

// The lamplight

// A different rule, so this fails once, for the boss: the book's map shows
// every place below the lamplight as Unknown, the boss's among them, and
// ours always shows the boss's. Our View says a place's kind is unknown
// by leaving it out, where the book's says Unknown, and its sight is how
// many levels below the hero's show, the tuning's mapSight and the finds'
// MapSight perks, where the book's is the deepest level that shows, SIGHT,
// the same above the map, which here is the tuning's. Ours calls a place's
// passages next, where the book's calls them below
TEST_CASE("The map shows each place's kind only as far as the light reaches"
          * doctest::expected_failures(1))
{
    Catalog catalog = runCatalog();
    RunSetup setup = runSetup(catalog, 3);
    const int sight = setup.tuning.mapSight;
    Run run(catalog, setup);
    const RunView view = run.view();
    CHECK(view.sight == sight);
    REQUIRE(view.map.size() == run.state().map.places.size());
    for (std::size_t i = 0; i < view.map.size(); ++i)
    {
        const PlaceView& seen = view.map[i];
        const Place& real = run.state().map.places[i];
        CHECK(seen.next == real.next);
        CHECK(seen.kind == (real.level <= sight
                                ? std::optional<PlaceKind>(real.kind)
                                : std::nullopt));
    }

    setup.finds = {"brass_compass"};
    Run compass(catalog, setup);
    CHECK(compass.view().sight == sight + 2);
}

// From the second check of Chapter 16, our run wakes a find's
// place_entered trigger as the hero arrives, as the book's does, so the
// Warm Stone heals
TEST_CASE("Reaching a place wakes a find's place_entered trigger")
{
    Catalog catalog = onlyDiscovery("cut");
    RunSetup setup = onMap(line({PlaceKind::Discovery, PlaceKind::Cache}));
    setup.finds = {"warm_stone"};
    Run run(catalog, setup);
    REQUIRE(run.apply(Choice::path(LINE_COLUMN)));
    CHECK(run.state().health == 50);
    REQUIRE(run.apply(Choice::option(0)));
    CHECK(run.state().health == 30);
    REQUIRE(run.apply(Choice::path(LINE_COLUMN)));
    CHECK(run.state().health == 32);
}
