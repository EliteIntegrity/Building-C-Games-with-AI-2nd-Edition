// Our own tests of a rule the run took from the first build's after the
// second check of Chapter 16: arriving at a place wakes the PlaceEntered
// triggers of the hero's finds. The contract's camp and cache tests hold
// the other two it took, a trim refused at 10 and a cache's silver
#include <string>    // std::string, for ids
#include <vector>    // std::vector, for events and finds
#include "doctest/doctest.h"
#include "rules/Run.h"
#include "../contracts/Chapter16Helpers.h"

using namespace rules;

namespace
{

// chapter16Catalog() with the Warm Stone, a find that heals 2 at each place
// the hero arrives at, and a Dark Stone, which heals 5 only in the Dark
Catalog stonesCatalog()
{
    Catalog catalog = chapter16Catalog();
    FindDef warm;
    warm.id = "warm_stone";
    warm.name = "Warm Stone";
    warm.text = "Heal 2 health at each place you reach";
    warm.triggers = {Trigger{Moment::PlaceEntered,
                             {Effect{EffectKind::Heal, 2, 1, Target::Self}}}};
    catalog.finds[warm.id] = warm;
    FindDef dark = warm;
    dark.id = "dark_stone";
    dark.name = "Dark Stone";
    dark.text = "Heal 5 health at each place you reach, in the Dark";
    Effect inDark{EffectKind::Heal, 5, 1, Target::Self};
    inDark.condition = Condition::InDark;
    dark.triggers = {Trigger{Moment::PlaceEntered, {inDark}}};
    catalog.finds[dark.id] = dark;
    return catalog;
}

}

TEST_CASE("Arriving wakes the finds' place_entered triggers, before the place")
{
    // The Warm Stone wakes after Moved, and heals before the fight starts,
    // so the fight starts at the health it healed to
    const Catalog catalog = stonesCatalog();
    RunSetup setup = runSetupWith(lineMap());
    setup.health = 40;
    setup.finds = {"glowstone", "warm_stone"};
    Run run(catalog, setup);
    const std::vector<Event> made = choose(run, Choice::path(BOSS_COLUMN));
    REQUIRE(made.size() > 3);
    CHECK(made[0].kind == EventKind::Moved);
    CHECK(made[1].kind == EventKind::FindWoke);
    CHECK(made[1].amount == 1);
    CHECK(made[2].kind == EventKind::HealthChanged);
    CHECK(made[2].amount == 2);
    CHECK(made[3].kind == EventKind::FightStarted);
    REQUIRE(run.fight() != nullptr);
    CHECK(run.fight()->state().health == 42);
    checkRunEventsAddUp(run, setup);
}

TEST_CASE("A place_entered heal stops at the most health, and keeps its rules")
{
    const Catalog catalog = stonesCatalog();

    // At full health it wakes, but heals nothing, so there's no
    // HealthChanged, as for any heal at full health
    RunSetup setup = runSetupWith(lineMap({PlaceKind::Camp}));
    setup.finds = {"warm_stone"};
    Run full(catalog, setup);
    CHECK(chosen(full, Choice::path(BOSS_COLUMN)) ==
          std::vector<std::string>{"Moved 2"});
    CHECK(full.state().health == 50);

    // An effect whose condition doesn't hold, at the lamp's level, doesn't
    // act, and its find doesn't wake
    setup.health = 30;
    setup.finds = {"dark_stone"};
    Run lit(catalog, setup);
    const std::vector<Event> made = choose(lit, Choice::path(BOSS_COLUMN));
    CHECK(made.size() == 1);
    CHECK(lit.state().health == 30);
    setup.lamp = 0;
    Run dark(catalog, setup);
    CHECK(chosen(dark, Choice::path(BOSS_COLUMN)) ==
          std::vector<std::string>{"Moved 2", "HealthChanged 5"});
    checkRunEventsAddUp(dark, setup);
}
