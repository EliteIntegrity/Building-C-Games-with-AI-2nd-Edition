// Chapter 16's tests of the trader: five cards and two finds, laid out from
// the place's rewards stream, each at the tuning's price and sold once; and
// leaving a card behind, which can be bought once a visit. Each is paid for
// with silver, which the hero must have, and moving on leaves the trader
#include <cstdint>   // std::uint32_t, for seeds
#include <string>    // std::string, for ids and events
#include <vector>    // std::vector, for wares, decks and events
#include "doctest/doctest.h"
#include "Chapter16Helpers.h"

using namespace rules;
using P = PlaceKind;

// The tuning's price for a card of this one's rarity
static int priceOf(const Catalog& catalog, const std::string& id,
                   const RunTuning& tuning)
{
    switch (catalog.cards.at(id).rarity)
    {
    case Rarity::Common:
        return tuning.commonPrice;
    case Rarity::Uncommon:
        return tuning.uncommonPrice;
    case Rarity::Rare:
        return tuning.rarePrice;
    default:
        return -1;
    }
}

// The ids of these wares, in order
static std::vector<std::string> idsOf(const std::vector<Ware>& wares)
{
    std::vector<std::string> ids;
    for (const Ware& ware : wares)
    {
        ids.push_back(ware.id);
    }
    return ids;
}

// Takes the run down to the trader on the level below it
static void toTrader(Run& run)
{
    CHECK(chosen(run, Choice::path(BOSS_COLUMN)) ==
          std::vector<std::string>{"Moved 2"});
    REQUIRE(run.state().phase == RunPhase::Trader);
}

TEST_CASE("A trader lays out five cards and two finds, from its stream")
{
    const Catalog catalog = chapter16Catalog();
    RunSetup setup = runSetupWith(lineMap({P::Trader}));
    setup.finds = {"glowstone"};
    for (std::uint32_t seed = 1; seed <= 20; ++seed)
    {
        CAPTURE(seed);
        setup.seed = seed;
        Run run(catalog, setup);
        toTrader(run);

        // First the cards, as an offer is made, and then the finds, each a
        // find at random, but not one already laid out
        Rng stream = rewardsStream(seed, 1, BOSS_COLUMN);
        const std::vector<std::string> cards =
            offerFrom(stream, catalog, RarityWeights{}, 5);
        std::vector<std::string> held = {"glowstone"};
        std::vector<std::string> finds;
        for (int find = 0; find < 2; ++find)
        {
            finds.push_back(findFrom(stream, catalog, held));
            held.push_back(finds.back());
        }

        const Stock& stock = run.state().stock;
        CHECK(idsOf(stock.cards) == cards);
        for (const Ware& ware : stock.cards)
        {
            CHECK(ware.price == priceOf(catalog, ware.id, setup.tuning));
            CHECK_FALSE(ware.sold);
        }
        CHECK(idsOf(stock.finds) == finds);
        for (const Ware& ware : stock.finds)
        {
            CHECK(ware.price == 120);
            CHECK_FALSE(ware.sold);
        }
        CHECK(stock.leavePrice == 60);
        CHECK_FALSE(stock.left);
        CHECK(run.view().stock == stock);
    }
}

TEST_CASE("Buying a card pays its price, adds it to the deck, and sells it")
{
    const Catalog catalog = chapter16Catalog();
    RunSetup setup = runSetupWith(lineMap({P::Trader}));
    setup.silver = 500;
    Run run(catalog, setup);
    toTrader(run);
    REQUIRE(run.state().stock.cards.size() == 5);
    const Ware ware = run.state().stock.cards[2];
    CHECK(chosen(run, Choice::buyCard(2)) ==
          std::vector<std::string>{
              "SilverChanged -" + std::to_string(ware.price),
              "CardGained " + ware.id});
    CHECK(run.state().silver == 500 - ware.price);
    CHECK(run.state().deck.back() == ware.id);
    CHECK(run.state().stock.cards[2].sold);
    CHECK(run.state().phase == RunPhase::Trader);

    // It's sold once, and there's no sixth
    CHECK(refuses(run, Choice::buyCard(2)));
    CHECK(refuses(run, Choice::buyCard(5)));
    CHECK(refuses(run, Choice::buyCard(-1)));
    CHECK(run.canApply(Choice::buyCard(0)));
    checkRunEventsAddUp(run, setup);
}

TEST_CASE("Buying a find pays its price, and the hero gains it")
{
    const Catalog catalog = chapter16Catalog();
    RunSetup setup = runSetupWith(lineMap({P::Trader}));
    setup.silver = 500;
    Run run(catalog, setup);
    toTrader(run);
    REQUIRE(run.state().stock.finds.size() == 2);
    const std::string find = run.state().stock.finds[1].id;
    CHECK(chosen(run, Choice::buyFind(1)) ==
          std::vector<std::string>{"SilverChanged -120",
                                   "FindGained " + find});
    CHECK(run.state().silver == 380);
    CHECK(run.state().finds == std::vector<Find>{{find}});
    CHECK(run.state().stock.finds[1].sold);
    CHECK(refuses(run, Choice::buyFind(1)));
    CHECK(refuses(run, Choice::buyFind(2)));
    CHECK(run.canApply(Choice::buyFind(0)));
    checkRunEventsAddUp(run, setup);
}

TEST_CASE("Nothing can be bought for more silver than the hero has")
{
    const Catalog catalog = chapter16Catalog();
    RunSetup setup = runSetupWith(lineMap({P::Trader}));
    setup.silver = 0;
    Run poor(catalog, setup);
    toTrader(poor);
    for (int place = 0; place < 5; ++place)
    {
        CHECK(refuses(poor, Choice::buyCard(place)));
    }
    CHECK(refuses(poor, Choice::buyFind(0)));
    CHECK(refuses(poor, Choice::leaveCard(0)));
    CHECK(poor.canApply(Choice::moveOn()));

    // With just the price, the hero spends every coin
    REQUIRE_FALSE(poor.state().stock.cards.empty());
    setup.silver = poor.state().stock.cards[0].price;
    Run exact(catalog, setup);
    toTrader(exact);
    choose(exact, Choice::buyCard(0));
    CHECK(exact.state().silver == 0);
    setup.silver = 119;
    Run shy(catalog, setup);
    toTrader(shy);
    CHECK(refuses(shy, Choice::buyFind(0)));
}

TEST_CASE("Leaving a card behind costs 60, once a visit, and never the last")
{
    const Catalog catalog = chapter16Catalog();
    RunSetup setup = runSetupWith(lineMap({P::Trader, P::Trader}));
    setup.silver = 500;
    Run run(catalog, setup);
    toTrader(run);
    CHECK(chosen(run, Choice::leaveCard(3)) ==
          std::vector<std::string>{"SilverChanged -60",
                                   "CardLeftBehind 3 pick_swing"});
    std::vector<std::string> deck = starterDeck();
    deck.erase(deck.begin() + 3);
    CHECK(run.state().deck == deck);
    CHECK(run.state().silver == 440);
    CHECK(run.state().stock.left);
    CHECK(refuses(run, Choice::leaveCard(0)));

    // but at the next trader, it can be bought again
    choose(run, Choice::moveOn());
    toTrader(run);
    CHECK_FALSE(run.state().stock.left);
    CHECK(chosen(run, Choice::leaveCard(8)) ==
          std::vector<std::string>{"SilverChanged -60",
                                   "CardLeftBehind 8 trim_the_wick"});
    checkRunEventsAddUp(run, setup);

    // It needs 60 silver, a card at the place, and another card
    setup.silver = 59;
    Run poor(catalog, setup);
    toTrader(poor);
    CHECK(refuses(poor, Choice::leaveCard(0)));
    setup.silver = 500;
    setup.deck = {"brace"};
    Run last(catalog, setup);
    toTrader(last);
    CHECK(refuses(last, Choice::leaveCard(0)));
    CHECK(refuses(last, Choice::leaveCard(1)));
}

TEST_CASE("Moving on leaves the trader, and its wares are gone")
{
    const Catalog catalog = chapter16Catalog();
    const RunSetup setup = runSetupWith(lineMap({P::Trader}));
    Run run(catalog, setup);
    toTrader(run);
    CHECK(chosen(run, Choice::moveOn()).empty());
    CHECK(run.state().phase == RunPhase::Map);
    CHECK(run.state().stock == Stock{});
    CHECK(run.view().stock == Stock{});
    CHECK(refuses(run, Choice::buyCard(0)));
    CHECK(refuses(run, Choice::moveOn()));
    checkRunEventsAddUp(run, setup);
}

TEST_CASE("The tuning says how many wares a trader has, and their prices")
{
    const Catalog catalog = chapter16Catalog();
    RunSetup setup = runSetupWith(lineMap({P::Trader}));
    setup.tuning.traderCards = 0;
    setup.tuning.traderFinds = 0;
    Run bare(catalog, setup);
    toTrader(bare);
    CHECK(bare.state().stock.cards.empty());
    CHECK(bare.state().stock.finds.empty());
    CHECK(bare.state().stock.leavePrice == 60);

    // A find it would lay out must be one the hero hasn't got
    setup.tuning.traderCards = 3;
    setup.tuning.traderFinds = 2;
    setup.finds = findsBut(catalog, {"spare_wick"});
    Run one(catalog, setup);
    toTrader(one);
    CHECK(one.state().stock.cards.size() == 3);
    CHECK(idsOf(one.state().stock.finds) ==
          std::vector<std::string>{"spare_wick"});

    // and with every price 0, buying costs nothing, and says so
    setup.finds = {};
    setup.tuning.commonPrice = 0;
    setup.tuning.uncommonPrice = 0;
    setup.tuning.rarePrice = 0;
    setup.tuning.findPrice = 0;
    setup.tuning.leavePrice = 0;
    setup.silver = 0;
    Run cheap(catalog, setup);
    toTrader(cheap);
    REQUIRE_FALSE(cheap.state().stock.cards.empty());
    const std::string card = cheap.state().stock.cards[0].id;
    CHECK(cheap.state().stock.cards[0].price == 0);
    CHECK(chosen(cheap, Choice::buyCard(0)) ==
          std::vector<std::string>{"CardGained " + card});
    CHECK(chosen(cheap, Choice::leaveCard(0)) ==
          std::vector<std::string>{"CardLeftBehind 0 pick_swing"});
    CHECK(cheap.state().silver == 0);
    checkRunEventsAddUp(cheap, setup);
}
