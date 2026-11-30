// Chapter 16's tests of the rewards after a fight: the tuning's silver,
// a find after a hard fight, and an offer of cards, of which the hero takes
// one, or none. An offer holds different cards, each common, uncommon or
// rare, as the rarity weights say, drawn from the place's own rewards
// stream, so what came before never changes it
#include <algorithm>   // std::sort, for offers whose order is the stream's
#include <cstdint>     // std::uint32_t, for seeds
#include <map>         // std::map, for the finds a test keeps
#include <string>      // std::string, for ids
#include <vector>      // std::vector, for offers, decks and events
#include "doctest/doctest.h"
#include "Chapter16Helpers.h"

using namespace rules;
using P = PlaceKind;

// chapter16Catalog() with only six cards that may be offered, two of each
// rarity: Heavy Hit and Rummage, common; Double Hit and Sweep, uncommon; and
// Long Pick and Second Breath, rare
static Catalog rewardCatalog()
{
    Catalog catalog = withOnlyOffered(
        chapter16Catalog(), {"heavy_hit", "rummage", "double_hit", "sweep",
                             "long_pick", "second_breath"});
    catalog.cards.at("heavy_hit").rarity = Rarity::Common;
    catalog.cards.at("rummage").rarity = Rarity::Common;
    catalog.cards.at("double_hit").rarity = Rarity::Uncommon;
    catalog.cards.at("sweep").rarity = Rarity::Uncommon;
    return catalog;
}

// The ids, sorted
static std::vector<std::string> sortedIds(std::vector<std::string> ids)
{
    std::sort(ids.begin(), ids.end());
    return ids;
}

// The offer after the fight on level 1 of a line map, won with a Pick
// Swing, in a run from this setup and catalog
static std::vector<std::string> offerAfterFight(const Catalog& catalog,
                                                const RunSetup& setup)
{
    Run run(catalog, setup);
    choose(run, Choice::path(BOSS_COLUMN));
    choose(run, Choice::play(0, 0));
    CHECK(run.state().phase == RunPhase::Reward);
    return run.state().offer;
}

TEST_CASE("After a fight comes the tuning's silver, and an offer of cards")
{
    const Catalog catalog = chapter16Catalog();
    const RunSetup setup = runSetupWith(lineMap());
    Run run(catalog, setup);
    choose(run, Choice::path(BOSS_COLUMN));
    CHECK(chosen(run, Choice::play(0, 0)) ==
          std::vector<std::string>{"SilverChanged 15", "CardsOffered 3"});
    CHECK(run.state().silver == 65);
    CHECK(run.state().phase == RunPhase::Reward);
    CHECK(run.state().offer.size() == 3);
    CHECK(run.view().phase == RunPhase::Reward);
    CHECK(run.view().offer == run.state().offer);
    checkRunEventsAddUp(run, setup);

    // with the tuning's numbers
    RunSetup other = setup;
    other.tuning.fightSilver = 7;
    other.tuning.rewardCards = 5;
    Run more(catalog, other);
    choose(more, Choice::path(BOSS_COLUMN));
    CHECK(chosen(more, Choice::play(0, 0)) ==
          std::vector<std::string>{"SilverChanged 7", "CardsOffered 5"});
    CHECK(more.state().offer.size() == 5);

    // and none at all, with no silver
    other.tuning.fightSilver = 0;
    Run none(catalog, other);
    choose(none, Choice::path(BOSS_COLUMN));
    CHECK(chosen(none, Choice::play(0, 0)) ==
          std::vector<std::string>{"CardsOffered 5"});
    CHECK(none.state().silver == 50);
}

// chapter16Catalog() with only these of the real data's finds, so the
// finds the hero brings do nothing as a fight starts: Blasting Caps, which
// deals 4 to every enemy then, would win the hard fight against two husks,
// of 3 health each, before a card is played
static Catalog withOnlyFinds(Catalog catalog,
                             const std::vector<std::string>& ids)
{
    std::map<std::string, FindDef> kept;
    for (const std::string& id : ids)
    {
        kept[id] = catalog.finds.at(id);
    }
    catalog.finds = kept;
    return catalog;
}

TEST_CASE("After a hard fight come more silver, a find, and the offer")
{
    // The find is one the hero hasn't got, here the one left
    const Catalog catalog = withOnlyFinds(
        chapter16Catalog(), {"spare_wick", "old_helmet", "glowstone"});
    RunSetup setup = runSetupWith(lineMap({P::HardFight}));
    setup.finds = findsBut(catalog, {"glowstone"});
    Run run(catalog, setup);
    choose(run, Choice::path(BOSS_COLUMN));
    choose(run, Choice::play(0, 0));
    CHECK(chosen(run, Choice::play(0, 1)) ==
          std::vector<std::string>{"SilverChanged 30",
                                   "FindGained glowstone", "CardsOffered 3"});
    CHECK(run.state().silver == 80);
    REQUIRE_FALSE(run.state().finds.empty());
    CHECK(run.state().finds.back() == Find{"glowstone"});
    checkRunEventsAddUp(run, setup);

    // and with every find there is, there's none to gain
    setup.finds = findsBut(catalog, {});
    Run every(catalog, setup);
    choose(every, Choice::path(BOSS_COLUMN));
    choose(every, Choice::play(0, 0));
    CHECK(chosen(every, Choice::play(0, 1)) ==
          std::vector<std::string>{"SilverChanged 30", "CardsOffered 3"});
    CHECK(every.state().finds.size() == setup.finds.size());
}

TEST_CASE("TakeCard adds the card to the deck's end, and SkipCards none")
{
    const Catalog catalog = chapter16Catalog();
    const RunSetup setup = runSetupWith(lineMap());
    Run run(catalog, setup);
    choose(run, Choice::path(BOSS_COLUMN));
    choose(run, Choice::play(0, 0));
    const std::vector<std::string> offer = run.state().offer;
    REQUIRE(offer.size() == 3);
    CHECK(refuses(run, Choice::takeCard(3)));
    CHECK(refuses(run, Choice::takeCard(-1)));
    CHECK(chosen(run, Choice::takeCard(1)) ==
          std::vector<std::string>{"CardGained " + offer[1]});
    std::vector<std::string> deck = starterDeck();
    deck.push_back(offer[1]);
    CHECK(run.state().deck == deck);
    CHECK(run.state().phase == RunPhase::Map);
    CHECK(run.state().offer.empty());
    CHECK(run.view().offer.empty());

    // The offer is gone, and the card is in the next fight's deck
    CHECK(refuses(run, Choice::takeCard(0)));
    CHECK(refuses(run, Choice::skipCards()));
    choose(run, Choice::path(BOSS_COLUMN));
    REQUIRE(run.fight() != nullptr);
    CHECK(fightDeck(*run.fight()) == deck);
    checkRunEventsAddUp(run, setup);

    Run skipped(catalog, setup);
    choose(skipped, Choice::path(BOSS_COLUMN));
    choose(skipped, Choice::play(0, 0));
    CHECK(chosen(skipped, Choice::skipCards()).empty());
    CHECK(skipped.state().deck == starterDeck());
    CHECK(skipped.state().phase == RunPhase::Map);
    CHECK(skipped.state().offer.empty());
    checkRunEventsAddUp(skipped, setup);
}

TEST_CASE("An offer is of different cards, each common, uncommon or rare")
{
    // Never a starter card or a mended one
    const Catalog catalog = chapter16Catalog();
    RunSetup setup = runSetupWith(lineMap());
    for (std::uint32_t seed = 1; seed <= 50; ++seed)
    {
        CAPTURE(seed);
        setup.seed = seed;
        const std::vector<std::string> offer =
            offerAfterFight(catalog, setup);
        REQUIRE(offer.size() == 3);
        CHECK(offer[0] != offer[1]);
        CHECK(offer[0] != offer[2]);
        CHECK(offer[1] != offer[2]);
        for (const std::string& id : offer)
        {
            CAPTURE(id);
            const CardDef* card = catalog.findCard(id);
            REQUIRE(card != nullptr);
            CHECK((card->rarity == Rarity::Common ||
                   card->rarity == Rarity::Uncommon ||
                   card->rarity == Rarity::Rare));
        }
    }
}

TEST_CASE("The rarity weights decide the rarities offered")
{
    // With only one rarity weighted, its two cards are all there are, so
    // the offer holds fewer than three
    const Catalog catalog = rewardCatalog();
    RunSetup setup = runSetupWith(lineMap());
    setup.tuning.rarities = RarityWeights{0, 0, 1};
    CHECK(sortedIds(offerAfterFight(catalog, setup)) ==
          std::vector<std::string>{"long_pick", "second_breath"});
    setup.tuning.rarities = RarityWeights{1, 0, 0};
    CHECK(sortedIds(offerAfterFight(catalog, setup)) ==
          std::vector<std::string>{"heavy_hit", "rummage"});
    setup.tuning.rarities = RarityWeights{0, 5, 0};
    CHECK(sortedIds(offerAfterFight(catalog, setup)) ==
          std::vector<std::string>{"double_hit", "sweep"});

    // and with two, their four, three of them
    setup.tuning.rarities = RarityWeights{1, 0, 1};
    const std::vector<std::string> two = offerAfterFight(catalog, setup);
    CHECK(two.size() == 3);
    for (const std::string& id : two)
    {
        CHECK(catalog.cards.at(id).rarity != Rarity::Uncommon);
    }

    // With every weight 0, no card is offered, and it's back to the map
    setup.tuning.rarities = RarityWeights{0, 0, 0};
    Run run(catalog, setup);
    choose(run, Choice::path(BOSS_COLUMN));
    CHECK(chosen(run, Choice::play(0, 0)) ==
          std::vector<std::string>{"SilverChanged 15"});
    CHECK(run.state().phase == RunPhase::Map);
    CHECK(run.state().offer.empty());

    // and so it is with no card to offer
    const Catalog bare = withOnlyOffered(chapter16Catalog(), {});
    Run nothing(bare, runSetupWith(lineMap()));
    choose(nothing, Choice::path(BOSS_COLUMN));
    CHECK(chosen(nothing, Choice::play(0, 0)) ==
          std::vector<std::string>{"SilverChanged 15"});
    CHECK(nothing.state().phase == RunPhase::Map);
}

TEST_CASE("An offer is drawn from its place's rewards stream, as Run.h says")
{
    const Catalog catalog = rewardCatalog();
    RunSetup setup = runSetupWith(lineMap({P::Fight, P::HardFight}));
    for (std::uint32_t seed = 1; seed <= 20; ++seed)
    {
        CAPTURE(seed);
        setup.seed = seed;
        Run run(catalog, setup);
        choose(run, Choice::path(BOSS_COLUMN));
        choose(run, Choice::play(0, 0));
        Rng first = rewardsStream(seed, 1, BOSS_COLUMN);
        CHECK(run.state().offer ==
              offerFrom(first, catalog, RarityWeights{}, 3));

        // After a hard fight, the find comes from it first
        choose(run, Choice::skipCards());
        choose(run, Choice::path(BOSS_COLUMN));
        choose(run, Choice::play(0, 0));
        choose(run, Choice::play(0, 1));
        Rng second = rewardsStream(seed, 2, BOSS_COLUMN);
        const std::string find = findFrom(second, catalog, {});
        REQUIRE_FALSE(run.state().finds.empty());
        CHECK(run.state().finds.back().id == find);
        CHECK(run.state().offer ==
              offerFrom(second, catalog, RarityWeights{}, 3));
    }
}

TEST_CASE("The same place offers the same cards, whatever came before")
{
    // One run goes down the fork's left, takes a card and loses health, and
    // the other goes down its right, and takes none, but at the place below
    // both, the offer is the same
    const Catalog catalog = chapter16Catalog();
    const RunSetup setup = runSetupWith(forkMap());
    Run left(catalog, setup);
    choose(left, Choice::path(1));
    choose(left, Choice::setHealth(20, NO_TARGET));
    choose(left, Choice::play(0, 0));
    choose(left, Choice::takeCard(2));
    choose(left, Choice::path(BOSS_COLUMN));
    choose(left, Choice::play(0, 0));

    Run right(catalog, setup);
    choose(right, Choice::path(3));
    choose(right, Choice::play(0, 0));
    choose(right, Choice::skipCards());
    choose(right, Choice::path(BOSS_COLUMN));
    choose(right, Choice::play(0, 0));

    REQUIRE(left.state().phase == RunPhase::Reward);
    REQUIRE(right.state().phase == RunPhase::Reward);
    CHECK(left.state().offer == right.state().offer);
    CHECK(left.state().deck != right.state().deck);
    checkRunEventsAddUp(left, setup);
    checkRunEventsAddUp(right, setup);
}
