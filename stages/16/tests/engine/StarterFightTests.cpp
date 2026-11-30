// Our own tests of the fights the game plays until runs arrive, which the
// game and the runner both make with rules::starterFight(): each foe's
// name and enemies, each deck's name and cards, the names of the files
// their records are saved in, the setup a fight starts from, and that the
// fight against the Pale Crawler is the one the golden record was made
// from. The contracts make their own setups, so only these would see
// starterFight() drift from them
#include <cstdint>   // std::uint32_t, for a seed
#include <optional>  // std::optional, for the golden record
#include <string>    // std::string and std::stoull, for names and the hash
#include <vector>    // std::vector, for decks and enemies
#include "content/Load.h"
#include "doctest/doctest.h"
#include "rules/StarterFight.h"
#include "../contracts/TestHelpers.h"

using namespace rules;

TEST_CASE("Each foe has its own short name, which finds the foe again")
{
    // The game names its record files with them, and the runner is told
    // them, as AGENTS.md says
    CHECK(foeName(Foe::PaleCrawler) == "crawler");
    CHECK(foeName(Foe::DripBats) == "bats");
    CHECK(foeName(Foe::TunnelWorm) == "worm");
    CHECK(foeName(Foe::SwarmMother) == "mother");

    // So no two foes share a name
    for (const Foe foe : FOES)
    {
        const std::string name = foeName(foe);
        CAPTURE(name);
        CHECK(foeNamed(name) == foe);
    }

    // Nothing else names a foe: not an empty name, another case, or an
    // enemy's id
    const std::vector<std::string> others = {"", "Bats", "drip_bat"};
    for (const std::string& other : others)
    {
        CAPTURE(other);
        CHECK_FALSE(foeNamed(other).has_value());
    }
}

TEST_CASE("Each foe's fight is against its enemies, from left to right")
{
    CHECK(foeEnemies(Foe::PaleCrawler) ==
          std::vector<std::string>{"pale_crawler"});
    CHECK(foeEnemies(Foe::DripBats) ==
          std::vector<std::string>{"drip_bat", "drip_bat"});
    CHECK(foeEnemies(Foe::TunnelWorm) ==
          std::vector<std::string>{"tunnel_worm"});
    CHECK(foeEnemies(Foe::SwarmMother) ==
          std::vector<std::string>{"swarm_mother"});
}

TEST_CASE("A record file's name says whom its fight was against")
{
    // The game names the file after the foe and the seed
    CHECK(recordFileName(Foe::PaleCrawler, 7) == "crawler-7.txt");
    CHECK(recordFileName(Foe::DripBats, 4294967295u) ==
          "bats-4294967295.txt");

    // and the runner finds the foe again from the part before the first
    // dash, so a copy, as Windows names one, finds it too
    for (const Foe foe : FOES)
    {
        const std::string file = recordFileName(foe, 12345);
        CAPTURE(file);
        CHECK(foeOfRecordFile(file) == foe);
    }
    CHECK(foeOfRecordFile("bats-7 - Copy.txt") == Foe::DripBats);

    // A name that starts with no foe's names none, as the golden record's
    // doesn't
    const std::vector<std::string> others = {
        "first_fight.txt", "bats.txt", "Bats-7.txt", "drip_bat-7.txt",
        "-7.txt", ""};
    for (const std::string& other : others)
    {
        CAPTURE(other);
        CHECK_FALSE(foeOfRecordFile(other).has_value());
    }
}

TEST_CASE("starterFight() keeps what it's given, and leaves the Light at 6")
{
    // A deck, a health and a seed that aren't FightSetup's own, so each
    // must come from what starterFight() was given
    const std::vector<std::string> deck = {"heavy_hit", "rummage", "brace"};
    constexpr int HEALTH = 37;
    constexpr std::uint32_t SEED = 12345;
    for (const Foe foe : FOES)
    {
        const std::string name = foeName(foe);
        CAPTURE(name);
        const FightSetup setup = starterFight(foe, deck, HEALTH, SEED);
        CHECK(setup.enemies == foeEnemies(foe));
        CHECK(setup.deck == deck);
        CHECK(setup.health == HEALTH);
        CHECK(setup.maxHealth == HEALTH);
        CHECK(setup.seed == SEED);

        // The Light a run starts with, and the deck shuffled
        CHECK(setup.light == 6);
        CHECK(setup.shuffleDeck);
    }
}

TEST_CASE("Each deck has its own short name, which finds the deck again")
{
    // A saved fight names its deck with them
    CHECK(deckName(Deck::Starting) == "starting");
    CHECK(deckName(Deck::EveryCard) == "every_card");
    for (const Deck deck : DECKS)
    {
        const std::string name = deckName(deck);
        CAPTURE(name);
        CHECK(deckNamed(name) == deck);
    }
    for (const std::string other : {"", "Starting", "every", "all"})
    {
        CAPTURE(other);
        CHECK_FALSE(deckNamed(other).has_value());
    }
}

TEST_CASE("deckCards() is the starting deck, or one of every card by id")
{
    const Catalog catalog = testCatalog();
    const std::vector<std::string> starting = {"brace", "brace", "rummage"};
    CHECK(deckCards(Deck::Starting, catalog, starting) == starting);

    // Every card in the catalog, once, in its order, whatever the starting
    // deck holds
    std::vector<std::string> every;
    for (const auto& entry : catalog.cards)
    {
        every.push_back(entry.first);
    }
    CHECK(deckCards(Deck::EveryCard, catalog, starting) == every);
    CHECK(deckCards(Deck::EveryCard, catalog, {}) == every);
}

TEST_CASE("starterFight() from a start brings its deck and finds")
{
    const Catalog catalog = testCatalog();
    const std::vector<std::string> starting = {"brace", "pick_swing"};
    for (const Foe foe : FOES)
    {
        const std::string name = foeName(foe);
        CAPTURE(name);
        const FightStart start{foe, Deck::EveryCard, {"old_helmet"}};
        const FightSetup setup =
            starterFight(start, catalog, starting, 40, 99);
        CHECK(setup.enemies == foeEnemies(foe));
        CHECK(setup.deck == deckCards(Deck::EveryCard, catalog, starting));
        CHECK(setup.finds == std::vector<std::string>{"old_helmet"});
        CHECK(setup.health == 40);
        CHECK(setup.maxHealth == 40);
        CHECK(setup.seed == 99);
        CHECK(setup.light == 6);
        CHECK(setup.shuffleDeck);
    }

    // The start a FightStart has unless it's told otherwise is the one a
    // record on its own is replayed with: the Crawler, the starting deck,
    // and no finds
    const FightSetup plain = starterFight(FightStart{}, catalog, starting,
                                          50, FIRST_FIGHT_SEED);
    CHECK(plain.enemies == foeEnemies(Foe::PaleCrawler));
    CHECK(plain.deck == starting);
    CHECK(plain.finds.empty());
}

TEST_CASE("Every foe's fight can start with the real data")
{
    // As the game checks them before it offers them, with the deck and the
    // health from the data's tuning
    const content::Content& data = realData();
    REQUIRE(data.problems.empty());
    for (const Foe foe : FOES)
    {
        const std::string name = foeName(foe);
        CAPTURE(name);
        const FightSetup setup =
            starterFight(foe, data.tuning.startingDeck,
                         data.tuning.startingHealth, FIRST_FIGHT_SEED);
        CHECK(checkSetup(data.catalog, setup) == "");
    }
}

TEST_CASE("The game's fight against the Crawler is the golden record's")
{
    // Made as the game and the runner make it, from the data's tuning, with
    // the seed the golden record keeps
    const content::Content& data = realData();
    REQUIRE(data.problems.empty());
    const FightSetup setup =
        starterFight(Foe::PaleCrawler, data.tuning.startingDeck,
                     data.tuning.startingHealth, FIRST_FIGHT_SEED);

    // It's the first fight, which the golden record was made from
    const FightSetup first = firstFight();
    CHECK(setup.enemies == first.enemies);
    CHECK(setup.deck == first.deck);
    CHECK(setup.health == first.health);
    CHECK(setup.maxHealth == first.maxHealth);
    CHECK(setup.light == first.light);
    CHECK(setup.seed == first.seed);
    CHECK(setup.shuffleDeck == first.shuffleDeck);

    // So it replays the golden record to its hash, which is saved as 16
    // hexadecimal digits. That's the hash the runner prints for the record
    const std::string records = RECORDS_DIR;
    const std::optional<Record> golden =
        Record::fromText(readText(records + "/first_fight.txt"));
    REQUIRE(golden.has_value());
    Fight fight(data.catalog, setup);
    REQUIRE(replay(fight, *golden));
    CHECK(fight.state().won);
    const std::string saved = readText(records + "/first_fight.hash");
    REQUIRE(saved.size() >= 16);
    CHECK(fight.hash() == std::stoull(saved.substr(0, 16), nullptr, 16));
}
