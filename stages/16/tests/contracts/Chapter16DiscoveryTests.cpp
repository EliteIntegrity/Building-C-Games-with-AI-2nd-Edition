// Chapter 16's tests of discoveries: which one a place comes upon, from its
// discoveries stream, and what each outcome of its options does: heal, lose
// health, gain or pay silver, gain a find, add a card, offer cards, leave a
// card behind, mend one and trim the lamp. The discoveries are
// chapter16Catalog()'s, each alone in the catalog, so the place comes upon
// it, as Chapter16Helpers.h lists them
#include <cstddef>   // std::size_t, for places in lists
#include <cstdint>   // std::uint32_t, for seeds
#include <string>    // std::string, for ids and events
#include <vector>    // std::vector, for decks, finds and events
#include "doctest/doctest.h"
#include "Chapter16Helpers.h"

using namespace rules;
using P = PlaceKind;

// Takes the run down to the discovery on the level below it, which must be
// this one
static void toDiscovery(Run& run, const std::string& id)
{
    CHECK(chosen(run, Choice::path(BOSS_COLUMN)) ==
          std::vector<std::string>{"Moved 2", "Discovered " + id});
    REQUIRE(run.state().phase == RunPhase::Discovery);
    REQUIRE(run.state().discovery == id);
}

// The events of a run from this setup that comes upon this discovery,
// alone in chapter16Catalog(), and takes this option there
static std::vector<std::string> optionTaken(const RunSetup& setup,
                                            const std::string& id,
                                            const Choice& option)
{
    const Catalog catalog = withOnlyDiscovery(chapter16Catalog(), id);
    Run run(catalog, setup);
    toDiscovery(run, id);
    const std::vector<std::string> events = chosen(run, option);
    checkRunEventsAddUp(run, setup);
    return events;
}

TEST_CASE("A discovery is picked from those not met, with its place's stream")
{
    const Catalog catalog = chapter16Catalog();
    std::vector<std::string> ids;
    for (const auto& entry : catalog.discoveries)
    {
        ids.push_back(entry.first);
    }
    RunSetup setup = runSetupWith(lineMap({P::Discovery}));
    for (std::uint32_t seed = 1; seed <= 20; ++seed)
    {
        CAPTURE(seed);
        setup.seed = seed;
        Run run(catalog, setup);
        Rng stream = discoveriesStream(seed, 1, BOSS_COLUMN);
        const std::string id =
            ids[static_cast<std::size_t>(stream.range(0, 5))];
        toDiscovery(run, id);
        CHECK(run.state().discoveries == std::vector<std::string>{id});
        CHECK(run.view().discovery == id);
        CHECK(run.view().phase == RunPhase::Discovery);
    }
}

TEST_CASE("Once every discovery has been met, any may come again")
{
    Catalog catalog = chapter16Catalog();
    const DiscoveryDef camp = catalog.discoveries.at("old_camp");
    const DiscoveryDef water = catalog.discoveries.at("still_water");
    catalog.discoveries = {{camp.id, camp}, {water.id, water}};
    const RunSetup setup =
        runSetupWith(lineMap({P::Discovery, P::Discovery, P::Discovery}));
    Run run(catalog, setup);

    // The second is the one not met yet, and the third either
    Rng first = discoveriesStream(RUN_SEED, 1, BOSS_COLUMN);
    const int one = first.range(0, 1);
    const std::vector<std::string> ids = {"old_camp", "still_water"};
    toDiscovery(run, ids[static_cast<std::size_t>(one)]);
    choose(run, Choice::option(1));
    toDiscovery(run, ids[static_cast<std::size_t>(1 - one)]);
    choose(run, Choice::option(1));
    Rng third = discoveriesStream(RUN_SEED, 3, BOSS_COLUMN);
    const std::string again = ids[static_cast<std::size_t>(third.range(0, 1))];
    toDiscovery(run, again);
    CHECK(run.state().discoveries ==
          std::vector<std::string>{ids[static_cast<std::size_t>(one)],
                                   ids[static_cast<std::size_t>(1 - one)],
                                   again});
    checkRunEventsAddUp(run, setup);
}

TEST_CASE("After an option, the discovery is gone, and it's back to the map")
{
    const Catalog catalog = withOnlyDiscovery(chapter16Catalog(), "old_camp");
    const RunSetup setup = runSetupWith(lineMap({P::Discovery}));
    Run run(catalog, setup);
    toDiscovery(run, "old_camp");
    CHECK(refuses(run, Choice::option(2)));
    CHECK(refuses(run, Choice::option(-1)));
    choose(run, Choice::option(1));
    CHECK(run.state().phase == RunPhase::Map);
    CHECK(run.state().discovery.empty());
    CHECK(run.view().discovery.empty());
    CHECK(run.state().discoveries == std::vector<std::string>{"old_camp"});
    CHECK(refuses(run, Choice::option(0)));
    checkRunEventsAddUp(run, setup);
}

TEST_CASE("Heal heals up to the most health, and LoseHealth can end the run")
{
    RunSetup setup = runSetupWith(lineMap({P::Discovery}));
    const Choice drink = Choice::option(1);
    setup.health = 35;
    CHECK(optionTaken(setup, "still_water", drink) ==
          std::vector<std::string>{"HealthChanged 10"});
    setup.health = 45;
    CHECK(optionTaken(setup, "still_water", drink) ==
          std::vector<std::string>{"HealthChanged 5"});
    setup.health = 50;
    CHECK(optionTaken(setup, "still_water", drink).empty());

    const Choice squeeze = Choice::option(0);
    CHECK(optionTaken(setup, "narrow_squeeze", squeeze) ==
          std::vector<std::string>{"HealthChanged -6"});
    setup.health = 4;
    CHECK(optionTaken(setup, "narrow_squeeze", squeeze) ==
          std::vector<std::string>{"HealthChanged -4", "RunLost"});
}

TEST_CASE("GainSilver gains, and PaySilver needs the silver it pays")
{
    RunSetup setup = runSetupWith(lineMap({P::Discovery}));
    CHECK(optionTaken(setup, "old_camp", Choice::option(1)) ==
          std::vector<std::string>{"SilverChanged 25"});

    // Paying the toll, the hero gains a Heavy Hit
    const Catalog catalog = withOnlyDiscovery(chapter16Catalog(), "toll_gate");
    Run run(catalog, setup);
    toDiscovery(run, "toll_gate");
    CHECK(chosen(run, Choice::option(0)) ==
          std::vector<std::string>{"SilverChanged -20",
                                   "CardGained heavy_hit"});
    CHECK(run.state().silver == 30);
    CHECK(run.state().deck.back() == "heavy_hit");

    // but not without 20 silver, though turning back is always there
    setup.silver = 19;
    Run poor(catalog, setup);
    toDiscovery(poor, "toll_gate");
    CHECK(refuses(poor, Choice::option(0)));
    CHECK(chosen(poor, Choice::option(1)).empty());
    CHECK(poor.state().silver == 19);
}

TEST_CASE("GainFind gains the find it names, or one the hero hasn't got")
{
    // At random, from the place's discoveries stream, after the number that
    // picked the discovery
    const Catalog catalog = withOnlyDiscovery(chapter16Catalog(), "old_camp");
    RunSetup setup = runSetupWith(lineMap({P::Discovery}));
    setup.finds = {"canary_cage"};
    for (std::uint32_t seed = 1; seed <= 10; ++seed)
    {
        CAPTURE(seed);
        setup.seed = seed;
        Rng stream = discoveriesStream(seed, 1, BOSS_COLUMN);
        stream.range(0, 0);
        const std::string find = findFrom(stream, catalog, {"canary_cage"});
        CHECK(optionTaken(setup, "old_camp", Choice::option(0)) ==
              std::vector<std::string>{"FindGained " + find});
    }
    setup.finds = findsBut(catalog, {});
    CHECK(optionTaken(setup, "old_camp", Choice::option(0)).empty());

    // The Old Helmet the shrine names, even when the hero has it already
    const Choice helmet = Choice::option(1);
    setup.finds = {};
    CHECK(optionTaken(setup, "lamp_shrine", helmet) ==
          std::vector<std::string>{"FindGained old_helmet"});
    setup.finds = {"old_helmet"};
    const Catalog shrine =
        withOnlyDiscovery(chapter16Catalog(), "lamp_shrine");
    Run run(shrine, setup);
    toDiscovery(run, "lamp_shrine");
    choose(run, helmet);
    CHECK(run.state().finds ==
          std::vector<Find>{{"old_helmet"}, {"old_helmet"}});
}

TEST_CASE("TrimLamp raises the lamp's level, up to 10, as the outcomes go on")
{
    RunSetup setup = runSetupWith(lineMap({P::Discovery}));
    const Choice trim = Choice::option(0);
    CHECK(optionTaken(setup, "lamp_shrine", trim) ==
          std::vector<std::string>{"LampChanged 2", "HealthChanged -3"});
    setup.lamp = 9;
    CHECK(optionTaken(setup, "lamp_shrine", trim) ==
          std::vector<std::string>{"LampChanged 1", "HealthChanged -3"});
    setup.lamp = MAX_LIGHT;
    CHECK(optionTaken(setup, "lamp_shrine", trim) ==
          std::vector<std::string>{"HealthChanged -3"});
}

TEST_CASE("MendCard and LeaveCard are taken with a card of the hero's choice")
{
    RunSetup setup = runSetupWith(lineMap({P::Discovery}));
    CHECK(optionTaken(setup, "still_water", Choice::option(0, 4)) ==
          std::vector<std::string>{"CardMended 4 firm_brace"});
    CHECK(optionTaken(setup, "narrow_squeeze", Choice::option(1, 2)) ==
          std::vector<std::string>{"CardLeftBehind 2 pick_swing"});

    // A card that can be mended, and one to leave, with another left
    setup.deck = {"heavy_hit", "brace"};
    const Catalog water =
        withOnlyDiscovery(chapter16Catalog(), "still_water");
    Run mending(water, setup);
    toDiscovery(mending, "still_water");
    CHECK(refuses(mending, Choice::option(0)));
    CHECK(refuses(mending, Choice::option(0, 0)));
    CHECK(refuses(mending, Choice::option(0, 2)));
    CHECK(mending.canApply(Choice::option(0, 1)));

    // An option with neither takes no card
    CHECK(refuses(mending, Choice::option(1, 0)));
    CHECK(mending.canApply(Choice::option(1)));

    setup.deck = {"brace"};
    const Catalog squeeze =
        withOnlyDiscovery(chapter16Catalog(), "narrow_squeeze");
    Run leaving(squeeze, setup);
    toDiscovery(leaving, "narrow_squeeze");
    CHECK(refuses(leaving, Choice::option(1)));
    CHECK(refuses(leaving, Choice::option(1, 0)));
    CHECK(leaving.canApply(Choice::option(0)));
}

TEST_CASE("PickCard offers cards, which the hero takes from once all is done")
{
    // The journal's page offers three, from the discovery's stream
    const Catalog catalog =
        withOnlyDiscovery(chapter16Catalog(), "journal_page");
    const RunSetup setup = runSetupWith(lineMap({P::Discovery}));
    Run run(catalog, setup);
    toDiscovery(run, "journal_page");
    CHECK(chosen(run, Choice::option(0)) ==
          std::vector<std::string>{"CardsOffered 3"});
    CHECK(run.state().phase == RunPhase::Reward);
    CHECK(run.state().discovery.empty());
    Rng stream = discoveriesStream(RUN_SEED, 1, BOSS_COLUMN);
    stream.range(0, 0);
    const std::vector<std::string> offer =
        offerFrom(stream, catalog, RarityWeights{}, 3);
    CHECK(run.state().offer == offer);
    CHECK(chosen(run, Choice::takeCard(2)) ==
          std::vector<std::string>{"CardGained " + offer[2]});
    CHECK(run.state().phase == RunPhase::Map);
    checkRunEventsAddUp(run, setup);

    // An option's other outcomes come first, and one that loses the run
    // leaves nothing to take
    Catalog pool = chapter16Catalog();
    DiscoveryDef deep;
    deep.id = "deep_pool";
    deep.name = "The Deep Pool";
    deep.text = "Something glints below";
    deep.options = {
        {"Dive", {{OutcomeKind::PickCard, 2}, {OutcomeKind::Heal, 5}}},
        {"Dive deep", {{OutcomeKind::PickCard, 2},
                       {OutcomeKind::LoseHealth, 50}}},
        {"Walk on", {}}};
    pool.discoveries = {{deep.id, deep}};
    RunSetup hurt = setup;
    hurt.health = 40;
    Run dive(pool, hurt);
    toDiscovery(dive, "deep_pool");
    CHECK(chosen(dive, Choice::option(0)) ==
          std::vector<std::string>{"CardsOffered 2", "HealthChanged 5"});
    CHECK(dive.state().phase == RunPhase::Reward);
    CHECK(dive.state().health == 45);

    Run drown(pool, hurt);
    toDiscovery(drown, "deep_pool");
    CHECK(chosen(drown, Choice::option(1)) ==
          std::vector<std::string>{"CardsOffered 2", "HealthChanged -40",
                                   "RunLost"});
    CHECK(drown.state().phase == RunPhase::Lost);
    CHECK(refuses(drown, Choice::takeCard(0)));
    checkRunEventsAddUp(drown, hurt);
}
