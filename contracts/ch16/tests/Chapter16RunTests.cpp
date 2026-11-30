// Chapter 16's tests of a run: starting it, its fights and rewards, the
// boss, records, and what each phase takes
#include <cstddef>   // std::size_t, for places in lists
#include <cstdint>   // std::uint32_t, for run seeds
#include <set>       // std::set, for checking cards and fights differ
#include <string>    // std::string, for ids and text
#include <vector>    // std::vector, for decks and maps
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

// The rarities that are offered as rewards
static bool offeredRarity(const Catalog& catalog, const std::string& id)
{
    const CardDef* card = catalog.findCard(id);
    return card != nullptr && (card->rarity == Rarity::Common ||
                               card->rarity == Rarity::Uncommon ||
                               card->rarity == Rarity::Rare);
}

TEST_CASE("A run starts above its seed's map, with the starting deck")
{
    Catalog catalog = runCatalog();
    RunSetup setup;
    setup.seed = 42;
    setup.tuning = runTuning();
    Run run(catalog, setup);
    const RunState& state = run.state();
    CHECK(state.place == -1);
    CHECK(state.phase == RunPhase::Path);
    CHECK(state.health == 50);
    CHECK(state.maxHealth == 50);
    CHECK(state.silver == 0);
    CHECK(state.lamp == 6);
    CHECK(state.deck == starterDeck());
    CHECK(state.map == makeMap(42, setup.tuning.places));
    for (int i = 0; i < static_cast<int>(state.map.places.size()); ++i)
    {
        bool top = state.map.places[static_cast<std::size_t>(i)].level == 1;
        CHECK(run.canApply(Choice::path(i)) == top);
    }
}

TEST_CASE("A fight starts with the run's deck, health, finds and lamp")
{
    Catalog catalog = runCatalog();
    // Numbers that differ from a fight's own starting ones, so a fight
    // that isn't given them shows it
    RunSetup setup = onMap(line({PlaceKind::Fight}));
    setup.tuning.startingHealth = 40;
    setup.tuning.startingLamp = 4;
    setup.finds = {"spare_wick"};
    Run run(catalog, setup);
    REQUIRE(run.apply(Choice::path(0)));
    CHECK(lastEvent(run, EventKind::Entered) != nullptr);
    REQUIRE(run.state().phase == RunPhase::Fight);
    REQUIRE(run.fight() != nullptr);
    const FightState& fight = run.fight()->state();
    CHECK(fight.health == 40);
    CHECK(fight.maxHealth == 40);
    CHECK(fight.light == 6);
    CHECK(fight.finds == std::vector<std::string>{"spare_wick"});
    CHECK(fight.hand.size() + fight.drawPile.size() == starterDeck().size());
    REQUIRE(fight.enemies.size() == 1);
    CHECK(fight.enemies[0].id == "rat");
}

TEST_CASE("A won fight pays silver, and offers three cards, or none")
{
    Catalog catalog = runCatalog();
    for (bool pick : {true, false})
    {
        Run run(catalog, onMap(line({PlaceKind::Fight})));
        REQUIRE(run.apply(Choice::path(0)));
        winFight(run);
        const RunState& state = run.state();
        REQUIRE(state.phase == RunPhase::Reward);
        CHECK(state.silver >= 10);
        CHECK(state.silver <= 20);
        REQUIRE(state.cardsOffered.size() == 3);
        std::set<std::string> different(state.cardsOffered.begin(),
                                        state.cardsOffered.end());
        CHECK(different.size() == 3);
        for (const std::string& id : state.cardsOffered)
        {
            CHECK(offeredRarity(catalog, id));
        }

        const std::string second = state.cardsOffered[1];
        REQUIRE(run.apply(pick ? Choice::pick(1) : Choice::skip()));
        std::vector<std::string> deck = starterDeck();
        if (pick)
        {
            deck.push_back(second);
        }
        CHECK(run.state().deck == deck);
        CHECK(run.state().phase == RunPhase::Path);
    }
}

TEST_CASE("Health, and a find that broke, carry over from a fight")
{
    Catalog catalog = runCatalog();
    for (auto& [id, encounter] : catalog.encounters)
    {
        encounter.enemies = {"biter"};
    }
    // Every hand is five Pick Swings, so the 30-health biter falls on the
    // second turn, after one bite that only the carabiner survives
    RunSetup setup = onMap(line({PlaceKind::Fight}));
    setup.tuning.startingHealth = 3;
    setup.tuning.startingDeck = copies("pick_swing", 10);
    setup.finds = {"lucky_carabiner"};
    Run run(catalog, setup);
    REQUIRE(run.apply(Choice::path(0)));
    winFight(run);
    REQUIRE(run.state().phase == RunPhase::Reward);
    REQUIRE(run.fight() != nullptr);
    CHECK(run.state().health == run.fight()->state().health);
    CHECK(run.state().health == 1);
    CHECK(run.state().finds.empty());
}

TEST_CASE("A lost fight ends the run")
{
    Catalog catalog = runCatalog();
    for (auto& [id, encounter] : catalog.encounters)
    {
        encounter.enemies = {"biter"};
    }
    RunSetup setup = onMap(line({PlaceKind::Fight}));
    setup.tuning.startingHealth = 3;
    Run run(catalog, setup);
    REQUIRE(run.apply(Choice::path(0)));
    REQUIRE(run.apply(Choice::endTurn()));
    CHECK(run.state().phase == RunPhase::Over);
    CHECK_FALSE(run.state().won);
    CHECK(lastEvent(run, EventKind::RunLost) != nullptr);
    CHECK_FALSE(run.canApply(Choice::path(1)));
}

TEST_CASE("A hard fight pays more, and gives a find the hero hasn't got")
{
    Catalog catalog = runCatalog();
    RunSetup setup = onMap(line({PlaceKind::HardFight}));
    setup.finds = {"spare_wick"};
    Run run(catalog, setup);
    REQUIRE(run.apply(Choice::path(0)));
    winFight(run);
    const RunState& state = run.state();
    CHECK(state.silver >= 25);
    CHECK(state.silver <= 35);
    REQUIRE(state.finds.size() == 2);
    CHECK(state.finds[1] != "spare_wick");
    CHECK(catalog.findFind(state.finds[1]) != nullptr);
}

TEST_CASE("Beating the boss wins the run")
{
    Catalog catalog = runCatalog();
    Run run(catalog, onMap(line({PlaceKind::Fight})));
    REQUIRE(run.apply(Choice::path(0)));
    winFight(run);
    REQUIRE(run.apply(Choice::skip()));
    REQUIRE(run.apply(Choice::path(1)));
    winFight(run);
    CHECK(run.state().phase == RunPhase::Over);
    CHECK(run.state().won);
    CHECK(lastEvent(run, EventKind::RunWon) != nullptr);
}

TEST_CASE("Each phase takes its own choices, and no others")
{
    Catalog catalog = runCatalog();
    Run run(catalog, onMap(line({PlaceKind::Fight})));
    CHECK_FALSE(run.canApply(Choice::rest()));
    CHECK_FALSE(run.canApply(Choice::pick(0)));
    CHECK_FALSE(run.canApply(Choice::endTurn()));
    CHECK_FALSE(run.canApply(Choice::path(1)));

    REQUIRE(run.apply(Choice::path(0)));
    CHECK(run.canApply(Choice::endTurn()));
    CHECK_FALSE(run.canApply(Choice::path(1)));
    CHECK_FALSE(run.canApply(Choice::skip()));

    winFight(run);
    CHECK_FALSE(run.canApply(Choice::path(1)));
    CHECK_FALSE(run.canApply(Choice::endTurn()));
    CHECK_FALSE(run.canApply(Choice::pick(3)));
    CHECK(run.canApply(Choice::pick(2)));
}

TEST_CASE("A run's record says so, and replays to the same run")
{
    Catalog catalog = runCatalog();
    RunSetup setup;
    setup.seed = 7;
    setup.tuning = runTuning();
    Run run(catalog, setup);
    int first = 0;
    while (run.state().map.places[static_cast<std::size_t>(first)].level !=
           1)
    {
        ++first;
    }
    REQUIRE(run.apply(Choice::path(first)));
    winFight(run);
    REQUIRE(run.apply(Choice::pick(0)));

    Record record{RULES_VERSION, run.seed(), run.choices(), true};
    const std::string text = toText(record);
    CHECK(text.rfind("record 1 seed 7 run\n", 0) == 0);
    CHECK(text.find("\npick 0\n") != std::string::npos);
    Record read;
    REQUIRE(fromText(text, read));
    CHECK(read.run);

    Run again(catalog, setup);
    REQUIRE(replay(again, read));
    CHECK(again.hash() == run.hash());
    record.run = false;
    Run notARun(catalog, setup);
    CHECK_FALSE(replay(notARun, record));
}

// The order of the fight's deck: its hand, then its draw pile
static std::vector<std::string> deckOrder(const Run& run)
{
    std::vector<std::string> order = idsOf(run.fight()->state().hand);
    for (const std::string& id : idsOf(run.fight()->state().drawPile))
    {
        order.push_back(id);
    }
    return order;
}

TEST_CASE("The same run seed meets the same fights, and each place its own")
{
    Catalog catalog = runCatalog();
    // Five fights side by side at the top, each leading to the boss
    Map map;
    for (int column = 0; column < COLUMNS; ++column)
    {
        map.places.push_back({PlaceKind::Fight, 1, column, {COLUMNS}});
    }
    map.places.push_back({PlaceKind::Boss, 2, 2, {}});

    std::set<std::vector<std::string>> byPlace;
    std::set<std::vector<std::string>> bySeed;
    for (int i = 0; i < COLUMNS; ++i)
    {
        RunSetup setup = onMap(map);
        Run one(catalog, setup);
        Run two(catalog, setup);
        REQUIRE(one.apply(Choice::path(i)));
        REQUIRE(two.apply(Choice::path(i)));
        CHECK(deckOrder(one) == deckOrder(two));
        byPlace.insert(deckOrder(one));

        setup.seed = static_cast<std::uint32_t>(100 + i);
        Run other(catalog, setup);
        REQUIRE(other.apply(Choice::path(0)));
        bySeed.insert(deckOrder(other));
    }
    // The ten starting cards can be shuffled 3,150 ways, so two fights
    // may match by chance, but all five only about once in 10^14
    CHECK(byPlace.size() > 1);
    CHECK(bySeed.size() > 1);
}

TEST_CASE("A card can be taken back in a run's fight, and nothing outside")
{
    Catalog catalog = runCatalog();
    RunSetup setup = onMap(line({PlaceKind::Fight}));
    setup.tuning.startingDeck = copies("brace", 10);
    Run run(catalog, setup);
    CHECK(run.canTakeBack() == TakeBack::NothingThisTurn);
    REQUIRE(run.apply(Choice::path(0)));
    const std::vector<Card>& hand = run.fight()->state().hand;
    int brace = 0;
    while (brace < static_cast<int>(hand.size()) &&
           hand[static_cast<std::size_t>(brace)].id != "brace")
    {
        ++brace;
    }
    REQUIRE(brace < static_cast<int>(hand.size()));
    REQUIRE(run.apply(Choice::play(brace)));
    const std::size_t made = run.choices().size();
    CHECK(run.canTakeBack() == TakeBack::Yes);
    REQUIRE(run.takeBack());
    CHECK(run.choices().size() == made - 1);
    CHECK(run.fight()->state().guard == 0);
}

TEST_CASE("The expedition log tells the seed, how far, the deck and finds")
{
    Catalog catalog = runCatalog();
    RunSetup setup = onMap(line({PlaceKind::Fight}));
    setup.seed = 4242;
    setup.finds = {"spare_wick"};
    Run run(catalog, setup);
    REQUIRE(run.apply(Choice::path(0)));
    winFight(run);
    const std::string log = expeditionLog(catalog, run);
    CHECK(log.find("4242") != std::string::npos);
    CHECK(log.find("Pick Swing") != std::string::npos);
    CHECK(log.find("Trim the Wick") != std::string::npos);
    CHECK(log.find("Spare Wick") != std::string::npos);
}

TEST_CASE("A run needs a fight and a hard fight in each zone, and a boss")
{
    Catalog catalog = runCatalog();
    CHECK(checkRun(catalog, runTuning()).empty());

    Catalog missing = catalog;
    for (auto entry = missing.encounters.begin();
         entry != missing.encounters.end();)
    {
        bool deepHard = entry->second.zone == Zone::Deep &&
                        entry->second.kind == PlaceKind::HardFight;
        entry = deepHard ? missing.encounters.erase(entry) : ++entry;
    }
    CHECK_FALSE(checkRun(missing, runTuning()).empty());

    Catalog noBoss = catalog;
    noBoss.encounters.erase("boss");
    CHECK_FALSE(checkRun(noBoss, runTuning()).empty());

    RunTuning noCards = runTuning();
    noCards.startingDeck.push_back("no_such_card");
    CHECK_FALSE(checkRun(catalog, noCards).empty());
}
