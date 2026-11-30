// Chapter 16's tests of the run's View, and of the lamplight on the map: it
// shows the kinds of the places in the next three levels below the hero,
// and the boss's, and every passage, but no encounter, and the Brass
// Compass's MapSight shows two levels more, while it isn't broken. The View
// shows the rest of the run as it is
#include <cstddef>   // std::size_t, for places in the map
#include <vector>    // std::vector, for the map and the finds
#include "doctest/doctest.h"
#include "Chapter16Helpers.h"

using namespace rules;
using P = PlaceKind;

// Checks that the run's View shows every place of its map where it is, and
// where it leads, with its kind on every level down to this one, and on the
// boss's, and on no other
static void checkSight(const Run& run, int deepest)
{
    const std::vector<Place>& places = run.state().map.places;
    const std::vector<PlaceView> seen = run.view().map;
    REQUIRE(seen.size() == places.size());
    for (std::size_t place = 0; place < places.size(); ++place)
    {
        const Place& real = places[place];
        CAPTURE(real.level);
        CAPTURE(real.column);
        CHECK(seen[place].level == real.level);
        CHECK(seen[place].column == real.column);
        CHECK(seen[place].next == real.next);
        if (real.level <= deepest || real.kind == P::Boss)
        {
            CHECK(seen[place].kind == real.kind);
        }
        else
        {
            CHECK_FALSE(seen[place].kind.has_value());
        }
    }
}

// A find of the lamplight's that can break: its MapSight shows two levels
// more, and it keeps the hero alive once
static FindDef crackedCompass()
{
    FindDef find;
    find.id = "cracked_compass";
    find.name = "Cracked Compass";
    find.text = "The map shows 2 more levels ahead, until it breaks";
    find.perks = {Perk{PerkKind::MapSight, 2}, Perk{PerkKind::SurviveOnce}};
    return find;
}

TEST_CASE("Above the map, the lamplight shows the next three levels' kinds")
{
    const Catalog catalog = chapter16Catalog();
    const RunSetup setup =
        newRun(catalog, RunTuning{}, starterDeck(), 50, RUN_SEED, 0);
    Run run(catalog, setup);
    CHECK(run.view().sight == 3);
    checkSight(run, 3);
}

TEST_CASE("The lamplight goes down the map with the hero")
{
    const Catalog catalog = chapter16Catalog();
    const RunSetup setup = runSetupWith(lineMap({P::Camp, P::Camp}));
    Run run(catalog, setup);
    choose(run, Choice::path(BOSS_COLUMN));
    checkSight(run, 4);
    choose(run, Choice::rest());
    checkSight(run, 4);
    choose(run, Choice::path(BOSS_COLUMN));
    checkSight(run, 5);
    CHECK(run.view().sight == 3);

    // and a test that starts the hero lower sees lower
    RunSetup low = setup;
    low.level = 9;
    low.column = BOSS_COLUMN;
    Run deep(catalog, low);
    checkSight(deep, LEVELS);
}

TEST_CASE("The tuning's mapSight, and each MapSight perk, say how far it shows")
{
    const Catalog catalog = chapter16Catalog();
    RunSetup setup =
        newRun(catalog, RunTuning{}, starterDeck(), 50, RUN_SEED, 0);
    setup.tuning.mapSight = 5;
    Run far(catalog, setup);
    CHECK(far.view().sight == 5);
    checkSight(far, 5);
    setup.tuning.mapSight = 0;
    Run blind(catalog, setup);
    CHECK(blind.view().sight == 0);
    checkSight(blind, 0);

    // The Brass Compass shows two levels more, and two of them four
    setup.tuning.mapSight = 3;
    setup.finds = {"brass_compass"};
    Run compass(catalog, setup);
    CHECK(compass.view().sight == 5);
    checkSight(compass, 5);
    setup.finds = {"brass_compass", "glowstone", "brass_compass"};
    Run two(catalog, setup);
    CHECK(two.view().sight == 7);
    checkSight(two, 7);
}

TEST_CASE("A broken find's MapSight no longer lights the map")
{
    // The moth's dive breaks the Cracked Compass, which keeps the hero at 1
    Catalog catalog = chapter16Catalog();
    catalog.finds["cracked_compass"] = crackedCompass();
    RunSetup setup = runSetupWith(lineMap());
    setup.map.places[0].encounter = "upper_moth";
    setup.finds = {"cracked_compass"};
    Run run(catalog, setup);
    CHECK(run.view().sight == 5);
    choose(run, Choice::path(BOSS_COLUMN));
    CHECK(run.view().sight == 5);
    choose(run, Choice::setHealth(1, NO_TARGET));
    choose(run, Choice::endTurn());
    choose(run, Choice::play(3, NO_TARGET));
    choose(run, Choice::play(3, NO_TARGET));
    choose(run, Choice::play(3, 0));
    choose(run, Choice::play(3, 0));
    REQUIRE(run.state().phase == RunPhase::Reward);
    CHECK(run.state().finds ==
          std::vector<Find>{{"cracked_compass", true}});
    CHECK(run.view().sight == 3);
    checkSight(run, 4);
    checkRunEventsAddUp(run, setup);
}

TEST_CASE("The View shows the run as it is, in every phase")
{
    const Catalog catalog = withOnlyDiscovery(chapter16Catalog(), "old_camp");
    RunSetup setup = runSetupWith(
        lineMap({P::Fight, P::Trader, P::Discovery, P::Camp}));
    setup.finds = {"glowstone"};
    setup.silver = 300;
    Run run(catalog, setup);

    // Checks that the View has the state's numbers, deck, finds and place,
    // and its offer, wares and discovery
    const auto checkView = [&run]()
    {
        const RunState& state = run.state();
        const RunView view = run.view();
        CHECK(view.phase == state.phase);
        CHECK(view.health == state.health);
        CHECK(view.maxHealth == state.maxHealth);
        CHECK(view.silver == state.silver);
        CHECK(view.lamp == state.lamp);
        CHECK(view.deck == state.deck);
        CHECK(view.finds == state.finds);
        CHECK(view.level == state.level);
        CHECK(view.column == state.column);
        CHECK(view.offer == state.offer);
        CHECK(view.stock == state.stock);
        CHECK(view.discovery == state.discovery);
    };
    checkView();
    choose(run, Choice::path(BOSS_COLUMN));
    checkView();

    // In a fight, the View is the run's, and the fight has its own
    choose(run, Choice::setHealth(20, NO_TARGET));
    CHECK(run.view().health == 50);
    CHECK(run.view().phase == RunPhase::Fight);
    CHECK(run.fight()->view().health == 20);
    choose(run, Choice::play(0, 0));
    CHECK(run.view().phase == RunPhase::Reward);
    CHECK(run.view().offer.size() == 3);
    checkView();
    choose(run, Choice::takeCard(0));
    checkView();
    choose(run, Choice::path(BOSS_COLUMN));
    CHECK(run.view().stock.cards.size() == 5);
    checkView();
    choose(run, Choice::buyCard(1));
    checkView();
    choose(run, Choice::moveOn());
    choose(run, Choice::path(BOSS_COLUMN));
    CHECK(run.view().discovery == "old_camp");
    checkView();
    choose(run, Choice::option(0));
    checkView();
    choose(run, Choice::path(BOSS_COLUMN));
    CHECK(run.view().phase == RunPhase::Camp);
    checkView();
    checkRunEventsAddUp(run, setup);
}
