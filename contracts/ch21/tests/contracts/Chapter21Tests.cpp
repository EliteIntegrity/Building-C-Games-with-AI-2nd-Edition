// Chapter 21's tests: what the catch-up review found in the rules, as the
// owner decided it. An "or" pair gives one of its effects, never both; an
// intention shows the hit its move will make; a card that shows more of
// what the enemies will do stays played; and a find that broke is never
// found again in the same run. Then what Codex's review of Part 3 found: a
// discovery that names a find the caver has, or one that broke, gives the
// cache's silver instead
#include <algorithm>   // std::find, for looking through the finds
#include <iterator>    // std::next, for keeping one find in a catalog
#include <string>      // std::string, for ids
#include <vector>      // std::vector, for decks and finds
#include "doctest/doctest.h"
#include "TestHelpers.h"

using namespace rules;

// "Deal 5 damage, or 9 with at least 7 Light", as Lamplit Blow says, an
// enemy whose hurt raises the Light by 1, as the Glowworm Swarm's does,
// and an eel whose one attack lists its hit in the Dark first, as the
// loader allows. They're made in code, so each test shows what it plays
static Catalog reviewCatalog()
{
    Catalog catalog = testCatalog();
    catalog.cards["lamplit"] = {
        .id = "lamplit", .name = "Lamplit", .kind = CardKind::Attack,
        .cost = 1,
        .effects = {{.kind = EffectKind::Damage, .amount = 5,
                     .condition = Condition::LightAtMost,
                     .conditionAmount = 6},
                    {.kind = EffectKind::Damage, .amount = 9,
                     .condition = Condition::LightAtLeast,
                     .conditionAmount = 7}}};

    EnemyDef glowworm{.id = "glowworm", .name = "Glowworm", .health = 30};
    glowworm.triggers = {{.moment = Moment::Hurt,
                          .effects = {{.kind = EffectKind::ChangeLight,
                                       .amount = 1,
                                       .target = Target::Self}}}};
    catalog.enemies[glowworm.id] = glowworm;

    EnemyDef eel{.id = "eel", .name = "Eel", .health = 30};
    eel.moves = {{.id = "lash", .name = "Lash", .kind = MoveKind::Attack,
                  .effects = {{.kind = EffectKind::Damage, .amount = 14,
                               .target = Target::Hero,
                               .condition = Condition::InDark},
                              {.kind = EffectKind::Damage, .amount = 8,
                               .target = Target::Hero,
                               .condition = Condition::NotDark}}}};
    eel.pattern = {"lash"};
    catalog.enemies[eel.id] = eel;
    return catalog;
}

TEST_CASE("An \"or\" pair gives one effect, though a reaction changes the "
          "Light between them")
{
    // At 6 Light, the 5 holds and the 9 doesn't. The first hit makes the
    // glowworm raise the Light to 7, which mustn't let the 9 land too
    const Catalog catalog = reviewCatalog();
    FightSetup setup = setupWith(copies("lamplit", 5), {"glowworm"});
    setup.light = 6;
    Fight fight(catalog, setup);
    REQUIRE(fight.apply(Choice::play(0, 0)));
    CHECK(fight.state().enemies[0].health == 25);
    CHECK(fight.state().light == 7);
}

TEST_CASE("An intention shows the hit its move will make")
{
    const Catalog catalog = reviewCatalog();
    FightSetup setup = setupWith(copies("brace", 10), {"eel"});
    setup.light = 6;
    Fight fight(catalog, setup);
    CHECK(fight.seenIntention(0).amount == 8);
    const int before = fight.state().health;
    REQUIRE(fight.apply(Choice::endTurn()));
    CHECK(before - fight.state().health == 8);
}

TEST_CASE("A card that shows more of what the enemies will do stays played")
{
    // Bullseye Lens shows the Dim's intentions in full
    const Catalog catalog = testCatalog();
    FightSetup setup =
        setupWith(copies("bullseye_lens", 5), {"pale_crawler"});
    setup.light = 2;
    Fight fight(catalog, setup);
    REQUIRE(fight.seenIntention(0).seen == Visibility::Dim);
    REQUIRE(fight.apply(Choice::play(0)));
    REQUIRE(fight.seenIntention(0).seen == Visibility::Bright);
    CHECK(fight.canTakeBack() == TakeBack::ShowedMore);
    CHECK_FALSE(fight.takeBack());
}

TEST_CASE("A find that broke is never found again in the same run")
{
    // The Lucky Carabiner is the only find, so a cache would give it again
    // if it could. The caver has 3 health, and the biter bites for 3
    Catalog catalog = runCatalog();
    for (auto& [id, encounter] : catalog.encounters)
    {
        encounter.enemies = {"biter"};
    }
    for (auto find = catalog.finds.begin(); find != catalog.finds.end();)
    {
        find = find->first == "lucky_carabiner" ? std::next(find)
                                                : catalog.finds.erase(find);
    }
    RunSetup setup;
    setup.seed = 1;
    setup.tuning = runTuning();
    setup.tuning.startingHealth = 3;
    setup.tuning.startingDeck = copies("pick_swing", 10);
    setup.map = line({PlaceKind::Fight, PlaceKind::Cache});
    setup.finds = {"lucky_carabiner"};
    Run run(catalog, setup);
    REQUIRE(run.apply(Choice::path(0)));
    winFight(run);
    REQUIRE(run.state().phase == RunPhase::Reward);
    REQUIRE(run.state().finds.empty());
    REQUIRE(run.apply(Choice::skip()));
    REQUIRE(run.apply(Choice::path(1)));
    const std::vector<std::string>& finds = run.state().finds;
    CHECK(std::find(finds.begin(), finds.end(), "lucky_carabiner") ==
          finds.end());
}

// The run's catalog with the biter in every fight, as above, and one
// discovery, whose first option gives the find named here
static Catalog namingCatalog(const std::string& find)
{
    Catalog catalog = runCatalog();
    for (auto& [id, encounter] : catalog.encounters)
    {
        encounter.enemies = {"biter"};
    }
    catalog.discoveries.clear();
    catalog.discoveries["cairn"] = {
        .id = "cairn", .name = "Cairn", .text = "A find left on a cairn.",
        .options = {{.text = "Take it",
                     .outcomes = {{.kind = OutcomeKind::GainFind,
                                   .id = find}}},
                    {.text = "Leave it",
                     .outcomes = {{.kind = OutcomeKind::GainSilver,
                                   .amount = 1}}}}};
    return catalog;
}

TEST_CASE("A discovery that names a find the caver has gives silver "
          "instead")
{
    const Catalog catalog = namingCatalog("warm_stone");
    RunSetup setup;
    setup.seed = 1;
    setup.tuning = runTuning();
    setup.map = line({PlaceKind::Discovery});
    setup.finds = {"warm_stone"};
    Run run(catalog, setup);
    REQUIRE(run.apply(Choice::path(0)));
    REQUIRE(run.state().phase == RunPhase::Discovery);
    const int silver = run.state().silver;
    REQUIRE(run.apply(Choice::pick(0)));
    CHECK(run.state().finds == std::vector<std::string>{"warm_stone"});
    CHECK(run.state().silver == silver + setup.tuning.cacheSilver);
}

TEST_CASE("A discovery that names a find that broke gives silver instead")
{
    // The caver has 3 health, and the biter bites for 3, so the Lucky
    // Carabiner breaks in the fight
    const Catalog catalog = namingCatalog("lucky_carabiner");
    RunSetup setup;
    setup.seed = 1;
    setup.tuning = runTuning();
    setup.tuning.startingHealth = 3;
    setup.tuning.startingDeck = copies("pick_swing", 10);
    setup.map = line({PlaceKind::Fight, PlaceKind::Discovery});
    setup.finds = {"lucky_carabiner"};
    Run run(catalog, setup);
    REQUIRE(run.apply(Choice::path(0)));
    winFight(run);
    REQUIRE(run.state().phase == RunPhase::Reward);
    REQUIRE(run.state().finds.empty());
    REQUIRE(run.apply(Choice::skip()));
    REQUIRE(run.apply(Choice::path(1)));
    REQUIRE(run.state().phase == RunPhase::Discovery);
    const int silver = run.state().silver;
    REQUIRE(run.apply(Choice::pick(0)));
    CHECK(run.state().finds.empty());
    CHECK(run.state().silver == silver + setup.tuning.cacheSilver);
}
