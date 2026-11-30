// Chapter 16's tests of the real data in data/: it has a fight and a hard
// fight in every zone, a boss and discoveries, the starting cards have their
// mended forms, the run's numbers are the design's, and a run from it starts
// as the design says, keeps the map's rules, and plays to its end and back.
// The run builder writes encounters.json, discoveries.json and the starting
// cards' mended forms, so these wait for them
#include <cstdint>   // std::uint32_t, for seeds
#include <optional>  // std::optional, for a run's saved record
#include <string>    // std::string, for ids
#include <vector>    // std::vector, for kinds and problems
#include "content/Load.h"
#include "doctest/doctest.h"
#include "Chapter16Helpers.h"

using namespace rules;

// The real data, which must have no problems
static const content::Content& real()
{
    const content::Content& data = realData();
    REQUIRE(data.problems == std::vector<content::Problem>{});
    return data;
}

// A run of the real data as the game starts one, from this seed
static RunSetup realRun(std::uint32_t seed)
{
    const content::Content& data = real();
    return newRun(data.catalog, data.tuning.run, data.tuning.startingDeck,
                  data.tuning.startingHealth, seed, data.fingerprint);
}

TEST_CASE("The real data has every zone's fights and hard fights, and a boss")
{
    const Catalog& catalog = real().catalog;
    for (const Zone zone : {Zone::Upper, Zone::Flooded, Zone::Deep})
    {
        for (const PlaceKind kind : {PlaceKind::Fight, PlaceKind::HardFight})
        {
            CAPTURE(static_cast<int>(zone));
            CAPTURE(kind);
            int found = 0;
            for (const auto& entry : catalog.encounters)
            {
                found += entry.second.zone == zone &&
                                 entry.second.kind == kind
                             ? 1
                             : 0;
            }
            CHECK(found > 0);
        }
    }
    int bosses = 0;
    for (const auto& entry : catalog.encounters)
    {
        if (entry.second.kind == PlaceKind::Boss)
        {
            ++bosses;
            CHECK(entry.second.zone == Zone::Deep);
        }
    }
    CHECK(bosses > 0);
    CHECK_FALSE(catalog.discoveries.empty());
}

TEST_CASE("Each of the starting cards has a mended form of its own kind")
{
    const Catalog& catalog = real().catalog;
    for (const std::string id : {"pick_swing", "brace", "trim_the_wick"})
    {
        CAPTURE(id);
        const CardDef& card = catalog.cards.at(id);
        REQUIRE_FALSE(card.mended.empty());
        const CardDef* mended = catalog.findCard(card.mended);
        REQUIRE(mended != nullptr);
        CHECK(mended->rarity == Rarity::Mended);
        CHECK(mended->kind == card.kind);
        CHECK(mended->mended.empty());
    }
}

TEST_CASE("The real run's numbers are the design's, where it gives them")
{
    const RunTuning& run = real().tuning.run;
    CHECK(run.lamp == 6);
    CHECK(run.restHeal == 15);
    CHECK(run.trim == 1);
    CHECK(run.rewardCards == 3);
    CHECK(run.traderCards == 5);
    CHECK(run.traderFinds == 2);
    CHECK(run.mapSight == 3);
}

TEST_CASE("A run of the real data starts as the design says, on a good map")
{
    const content::Content& data = real();
    const RunSetup setup = realRun(7);
    REQUIRE(checkRunSetup(data.catalog, setup) == "");
    CHECK(setup.health == 50);
    CHECK(setup.maxHealth == 50);
    CHECK(setup.lamp == 6);
    CHECK(setup.deck == data.tuning.startingDeck);
    CHECK(setup.finds.empty());
    CHECK(setup.fingerprint == data.fingerprint);
    Run run(data.catalog, setup);
    CHECK(run.state().phase == RunPhase::Map);
    CHECK(run.view().sight == 3);

    // and its maps keep the rules, for every seed
    for (std::uint32_t seed = 1; seed <= 200; ++seed)
    {
        CAPTURE(seed);
        CHECK(mapProblems(realRun(seed).map, data.catalog) ==
              std::vector<std::string>{});
    }
}

TEST_CASE("A run of the real data plays to its end, and replays to its hash")
{
    const content::Content& data = real();
    for (std::uint32_t seed = 1; seed <= 5; ++seed)
    {
        CAPTURE(seed);
        const RunSetup setup = realRun(seed);
        REQUIRE(checkRunSetup(data.catalog, setup) == "");
        Run run(data.catalog, setup);
        playRunSimply(run);
        const RunPhase phase = run.state().phase;
        CHECK((phase == RunPhase::Won || phase == RunPhase::Lost));
        checkRunEventsAddUp(run, setup);

        const std::optional<Record> saved =
            Record::fromText(run.record().toText());
        REQUIRE(saved.has_value());
        Run loaded(data.catalog, setup);
        CHECK(replay(loaded, *saved));
        CHECK(loaded.hash() == run.hash());
    }
}
