// Chapter 16's tests of camps and caches. At a camp the hero chooses one:
// rest, which heals 15, up to their most health; mend a card, which becomes
// its mended form; or trim the lamp, which raises its level by 1, up to 10,
// so each fight after starts brighter. A cache is a find the hero hasn't
// got, from the place's rewards stream
#include <algorithm> // std::min, for what a rest heals
#include <cstdint>   // std::uint32_t, for seeds
#include <string>    // std::string, for ids
#include <utility>   // std::pair, for healths and what a rest makes
#include <vector>    // std::vector, for decks, finds and events
#include "doctest/doctest.h"
#include "Chapter16Helpers.h"

using namespace rules;
using P = PlaceKind;

// Takes the run down to the camp on the level below it
static void toCamp(Run& run)
{
    choose(run, Choice::path(BOSS_COLUMN));
    REQUIRE(run.state().phase == RunPhase::Camp);
}

TEST_CASE("A rest at a camp heals 15, up to the most health")
{
    const Catalog catalog = chapter16Catalog();
    RunSetup setup = runSetupWith(lineMap({P::Camp}));
    const std::vector<std::pair<int, std::vector<std::string>>> rests = {
        {30, {"HealthChanged 15"}},
        {40, {"HealthChanged 10"}},
        {50, {}}};
    for (const auto& rest : rests)
    {
        CAPTURE(rest.first);
        setup.health = rest.first;
        Run run(catalog, setup);
        toCamp(run);
        CHECK(chosen(run, Choice::rest()) == rest.second);
        CHECK(run.state().health == std::min(rest.first + 15, 50));
        CHECK(run.state().phase == RunPhase::Map);
        checkRunEventsAddUp(run, setup);
    }

    // The tuning says how much
    setup.health = 10;
    setup.tuning.restHeal = 20;
    Run run(catalog, setup);
    toCamp(run);
    CHECK(chosen(run, Choice::rest()) ==
          std::vector<std::string>{"HealthChanged 20"});
    CHECK(run.state().health == 30);
}

TEST_CASE("Trimming the lamp at a camp raises its level by 1, up to 10")
{
    const Catalog catalog = chapter16Catalog();
    RunSetup setup = runSetupWith(lineMap({P::Camp}));
    Run run(catalog, setup);
    toCamp(run);
    CHECK(chosen(run, Choice::trim()) ==
          std::vector<std::string>{"LampChanged 1"});
    CHECK(run.state().lamp == 7);
    CHECK(run.view().lamp == 7);
    CHECK(run.state().phase == RunPhase::Map);

    // so the next fight starts brighter
    choose(run, Choice::path(BOSS_COLUMN));
    REQUIRE(run.fight() != nullptr);
    CHECK(run.fight()->state().light == 7);
    checkRunEventsAddUp(run, setup);

    // but never above 10, and at 10 the camp refuses a trim, which would
    // raise nothing, so its one choice is never wasted
    setup.lamp = MAX_LIGHT;
    Run full(catalog, setup);
    toCamp(full);
    CHECK(refuses(full, Choice::trim()));
    CHECK(full.canApply(Choice::rest()));
    CHECK(full.state().phase == RunPhase::Camp);
    setup.lamp = 9;
    setup.tuning.trim = 3;
    Run nearly(catalog, setup);
    toCamp(nearly);
    CHECK(chosen(nearly, Choice::trim()) ==
          std::vector<std::string>{"LampChanged 1"});
    CHECK(nearly.state().lamp == MAX_LIGHT);
}

TEST_CASE("Mending a card at a camp makes it its mended form, in its place")
{
    const Catalog catalog = chapter16Catalog();
    const RunSetup setup = runSetupWith(lineMap({P::Camp}));
    Run run(catalog, setup);
    toCamp(run);
    CHECK(chosen(run, Choice::mend(4)) ==
          std::vector<std::string>{"CardMended 4 firm_brace"});
    std::vector<std::string> deck = starterDeck();
    deck[4] = "firm_brace";
    CHECK(run.state().deck == deck);
    CHECK(run.view().deck == deck);
    CHECK(run.state().phase == RunPhase::Map);

    // and the next fight has the mended form, where the card was
    choose(run, Choice::path(BOSS_COLUMN));
    REQUIRE(run.fight() != nullptr);
    CHECK(fightDeck(*run.fight()) == deck);
    REQUIRE_FALSE(run.fight()->state().hand.empty());
    CHECK(run.fight()->state().hand.back().id == "firm_brace");
    checkRunEventsAddUp(run, setup);

    Run swing(catalog, setup);
    toCamp(swing);
    CHECK(chosen(swing, Choice::mend(0)) ==
          std::vector<std::string>{"CardMended 0 sharp_swing"});
    Run wick(catalog, setup);
    toCamp(wick);
    CHECK(chosen(wick, Choice::mend(9)) ==
          std::vector<std::string>{"CardMended 9 bright_wick"});
}

TEST_CASE("Only a card with a mended form can be mended, and only once")
{
    // Heavy Hit has none, and Sharp Swing is a mended card already
    const Catalog catalog = chapter16Catalog();
    RunSetup setup = runSetupWith(lineMap({P::Camp}));
    setup.deck = {"heavy_hit", "sharp_swing", "brace"};
    Run run(catalog, setup);
    toCamp(run);
    CHECK(refuses(run, Choice::mend(0)));
    CHECK(refuses(run, Choice::mend(1)));
    CHECK(refuses(run, Choice::mend(3)));
    CHECK(refuses(run, Choice::mend(-1)));
    CHECK(run.canApply(Choice::mend(2)));

    // A deck with nothing to mend can still rest or trim
    setup.deck = {"heavy_hit", "sharp_swing"};
    Run plain(catalog, setup);
    toCamp(plain);
    CHECK(refuses(plain, Choice::mend(0)));
    CHECK(plain.canApply(Choice::rest()));
    CHECK(plain.canApply(Choice::trim()));
}

TEST_CASE("A camp gives one of its three, and then it's back to the map")
{
    const Catalog catalog = chapter16Catalog();
    const RunSetup setup = runSetupWith(lineMap({P::Camp, P::Camp}));
    Run run(catalog, setup);
    toCamp(run);
    choose(run, Choice::rest());
    CHECK(refuses(run, Choice::rest()));
    CHECK(refuses(run, Choice::trim()));
    CHECK(refuses(run, Choice::mend(0)));

    // The next camp is another
    choose(run, Choice::path(BOSS_COLUMN));
    CHECK(run.state().phase == RunPhase::Camp);
    choose(run, Choice::trim());
    CHECK(run.state().lamp == 7);
    checkRunEventsAddUp(run, setup);
}

TEST_CASE("A cache is a find the hero hasn't got, or silver if there's none")
{
    const Catalog catalog = chapter16Catalog();
    RunSetup setup = runSetupWith(lineMap({P::Cache}));
    setup.finds = {"old_helmet"};
    for (std::uint32_t seed = 1; seed <= 20; ++seed)
    {
        CAPTURE(seed);
        setup.seed = seed;
        Run run(catalog, setup);
        Rng stream = rewardsStream(seed, 1, BOSS_COLUMN);
        const std::string find = findFrom(stream, catalog, {"old_helmet"});
        CHECK(chosen(run, Choice::path(BOSS_COLUMN)) ==
              std::vector<std::string>{"Moved 2", "FindGained " + find});
        CHECK(find != "old_helmet");
        CHECK(run.state().finds ==
              std::vector<Find>{{"old_helmet"}, {find}});
        CHECK(run.view().finds == run.state().finds);
        CHECK(run.state().phase == RunPhase::Map);
        checkRunEventsAddUp(run, setup);
    }

    // The one left, and with every find there is, 50 silver instead
    setup.finds = findsBut(catalog, {"water_flask"});
    Run last(catalog, setup);
    CHECK(chosen(last, Choice::path(BOSS_COLUMN)) ==
          std::vector<std::string>{"Moved 2", "FindGained water_flask"});
    setup.finds = findsBut(catalog, {});
    Run none(catalog, setup);
    CHECK(chosen(none, Choice::path(BOSS_COLUMN)) ==
          std::vector<std::string>{"Moved 2", "SilverChanged 50"});
    CHECK(none.state().finds.size() == setup.finds.size());
    CHECK(none.state().silver == setup.silver + 50);
    CHECK(none.state().phase == RunPhase::Map);
    checkRunEventsAddUp(none, setup);
}
