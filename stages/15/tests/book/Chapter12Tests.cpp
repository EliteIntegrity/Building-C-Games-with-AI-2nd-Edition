// Chapter 12's tests: enemies that choose by chance, react by rules, and
// call others into the fight
#include <cstddef>   // std::size_t, for an arrival's place among the enemies
#include <cstdint>   // std::uint32_t, for seeds
#include <set>       // std::set, for the different plans seeds give
#include <string>    // std::string, for plans
#include <vector>    // std::vector, for weights and piles
#include "doctest/doctest.h"
#include "TestHelpers.h"

using namespace rules;

// Ours reads someone's points of a status as statuses[Status::Might], where
// the book's reads them with pointsOf(statuses, Status::Might)

// A move with one effect
static MoveDef moveOf(const std::string& id, MoveKind kind, Effect effect)
{
    return {.id = id, .name = id, .kind = kind, .effects = {effect}};
}

// The enemies, the card and the finds these tests need, made in code so
// each test shows exactly what it fights
static Catalog smartCatalog()
{
    Catalog catalog = testCatalog();
    auto add = [&](EnemyDef enemy) { catalog.enemies[enemy.id] = enemy; };
    const Effect bite{.kind = EffectKind::Damage, .amount = 3,
                      .target = Target::Hero};
    const Effect call{.kind = EffectKind::Summon, .amount = 2,
                      .target = Target::Self, .enemy = "drip_bat"};
    auto guard = [](int amount)
    {
        return Effect{.kind = EffectKind::Guard, .amount = amount,
                      .target = Target::Self};
    };

    add({.id = "gambler", .name = "Gambler", .health = 40,
         .moves = {moveOf("bite", MoveKind::Attack, bite),
                   moveOf("hide", MoveKind::Guard, guard(5))},
         .pattern = {"bite_or_hide"},
         .chances = {{.id = "bite_or_hide",
                      .picks = {{.move = "bite"}, {.move = "hide"}}}}});
    add({.id = "coward", .name = "Coward", .health = 20,
         .moves = {moveOf("bite", MoveKind::Attack, bite),
                   moveOf("jab", MoveKind::Attack,
                          {.kind = EffectKind::Damage, .amount = 2,
                           .target = Target::Hero}),
                   moveOf("cower", MoveKind::Guard, guard(9))},
         .pattern = {"bite", "jab"},
         .rules = {{.when = When::HealthBelowHalf, .move = "cower"}}});
    add({.id = "loner", .name = "Loner", .health = 20,
         .moves = {moveOf("bite", MoveKind::Attack, bite),
                   moveOf("howl", MoveKind::Trick,
                          {.kind = EffectKind::ApplyStatus, .amount = 3,
                           .target = Target::Self,
                           .status = Status::Might})},
         .pattern = {"bite"},
         .rules = {{.when = When::Alone, .move = "howl"}}});
    add({.id = "night_hunter", .name = "Night Hunter", .health = 20,
         .moves = {moveOf("bite", MoveKind::Attack, bite),
                   moveOf("pounce", MoveKind::Attack,
                          {.kind = EffectKind::Damage, .amount = 9,
                           .target = Target::Hero})},
         .pattern = {"bite"},
         .rules = {{.when = When::InDark, .move = "pounce"}}});
    add({.id = "mother", .name = "Mother", .health = 30,
         .moves = {moveOf("call", MoveKind::Trick, call),
                   moveOf("watch", MoveKind::Guard, guard(2))},
         .pattern = {"call", "watch"}});
    add({.id = "brood", .name = "Brood", .health = 30,
         .moves = {moveOf("call", MoveKind::Trick, call)},
         .pattern = {"call"}});
    add({.id = "hive", .name = "Hive", .health = 30,
         .moves = {moveOf("watch", MoveKind::Guard, guard(2))},
         .pattern = {"watch"},
         .triggers = {{.moment = Moment::Hurt,
                       .effects = {{.kind = EffectKind::Summon,
                                    .amount = 1, .target = Target::Self,
                                    .enemy = "drip_bat"}}}}});

    auto heal = [](int amount)
    {
        return Effect{.kind = EffectKind::Heal, .amount = amount,
                      .target = Target::Self};
    };
    catalog.finds["bandage"] = {
        .id = "bandage", .name = "Bandage",
        .triggers = {{.moment = Moment::Hurt, .effects = {heal(3)}}}};
    catalog.finds["trophy"] = {
        .id = "trophy", .name = "Trophy",
        .triggers = {{.moment = Moment::EnemyDied, .effects = {heal(3)}}}};

    catalog.cards["snuff"] = {
        .id = "snuff", .name = "Snuff", .kind = CardKind::Skill, .cost = 0,
        .effects = {{.kind = EffectKind::SetLight, .amount = 0,
                     .target = Target::Self}}};
    return catalog;
}

// How many of the fight's enemies are alive
static int livingEnemies(const Fight& fight)
{
    int living = 0;
    for (const Enemy& enemy : fight.state().enemies)
    {
        living += enemy.health > 0 ? 1 : 0;
    }
    return living;
}

// Chance

// If yours differ, compare your Rng.cpp with the book's
TEST_CASE("pick() gives exactly these places")
{
    Rng rng(42);
    for (int place : {1, 3, 3, 2, 3, 2, 0, 2})
    {
        CHECK(rng.pick({1, 2, 3, 4}) == place);
    }
}

TEST_CASE("pick() follows its weights")
{
    Rng rng(7);
    int second = 0;
    for (int i = 0; i < 4000; ++i)
    {
        second += rng.pick({1, 3});
    }
    CHECK(second > 2800);
    CHECK(second < 3200);
}

TEST_CASE("A chance's move is planned as the turn starts, shown, and made")
{
    Catalog catalog = smartCatalog();
    FightSetup setup = setupWith(copies("brace", 10), {"gambler"});
    setup.seed = 7;
    Fight fight(catalog, setup);
    for (int turn = 0; turn < 6; ++turn)
    {
        const std::string planned = fight.state().enemies[0].planned;
        REQUIRE((planned == "bite" || planned == "hide"));
        bool bites = planned == "bite";
        CHECK(fight.seenIntention(0).kind ==
              (bites ? MoveKind::Attack : MoveKind::Guard));

        int health = fight.state().health;
        REQUIRE(fight.apply(Choice::endTurn()));
        CHECK(fight.state().health == (bites ? health - 3 : health));
        CHECK(fight.state().enemies[0].guard == (bites ? 0 : 5));
    }
}

TEST_CASE("The same seed plans the same moves, and other seeds don't")
{
    Catalog catalog = smartCatalog();
    auto plansFor = [&](std::uint32_t seed)
    {
        FightSetup setup = setupWith(copies("brace", 10), {"gambler"});
        setup.seed = seed;
        Fight fight(catalog, setup);
        std::string plans;
        for (int turn = 0; turn < 8; ++turn)
        {
            plans += fight.state().enemies[0].planned + " ";
            fight.apply(Choice::endTurn());
        }
        return plans;
    };
    CHECK(plansFor(1) == plansFor(1));
    std::set<std::string> different;
    for (std::uint32_t seed = 1; seed <= 10; ++seed)
    {
        different.insert(plansFor(seed));
    }
    CHECK(different.size() > 1);
}

TEST_CASE("A chance draws only from the Fights stream, never the shuffles")
{
    Catalog catalog = smartCatalog();
    FightSetup setup = firstFight(42);
    setup.enemies = {"gambler"};
    Fight chancy(catalog, setup);
    setup.enemies = {"dummy"};
    Fight steady(catalog, setup);
    for (int turn = 0; turn < 3; ++turn)
    {
        REQUIRE(chancy.apply(Choice::endTurn()));
        REQUIRE(steady.apply(Choice::endTurn()));
    }
    CHECK(chancy.state().hand == steady.state().hand);
    CHECK(chancy.state().drawPile == steady.state().drawPile);
}

// Rules

TEST_CASE("A plan holds all turn, and a rule acts once, at the next plan")
{
    Catalog catalog = smartCatalog();
    FightSetup setup = setupWith({"snuff", "brace", "brace", "brace", "brace",
                                  "brace", "brace", "brace"},
                                 {"night_hunter"});
    setup.light = 1;
    Fight fight(catalog, setup);
    CHECK(fight.state().enemies[0].planned == "bite");
    REQUIRE(fight.apply(Choice::play(0, NO_TARGET)));
    CHECK(fight.state().light == 0);
    CHECK(fight.state().enemies[0].planned == "bite");

    REQUIRE(fight.apply(Choice::endTurn()));
    CHECK(fight.state().health == 45);
    CHECK(fight.state().enemies[0].planned == "pounce");
    REQUIRE(fight.apply(Choice::endTurn()));
    CHECK(fight.state().health == 34);
    CHECK(fight.state().enemies[0].planned == "bite");
}

// Ours keeps its own rule, that a rule's move takes its turn in the pattern,
// which then goes on, where the book's pattern waits for it. The design
// leaves it open, and the Tunnel Worm's numbers were tuned by playing it
// with ours. So this fails once, at its last check
TEST_CASE("Below half means below it, and the pattern waits for a rule" *
          doctest::expected_failures(1))
{
    Catalog catalog = smartCatalog();
    Fight fight(catalog, setupWith(copies("pick_swing", 15), {"coward"}));
    REQUIRE(fight.apply(Choice::play(0, 0)));
    REQUIRE(fight.apply(Choice::play(0, 0)));
    CHECK(fight.state().enemies[0].health == 10);
    REQUIRE(fight.apply(Choice::endTurn()));
    CHECK(fight.state().enemies[0].planned == "jab");

    REQUIRE(fight.apply(Choice::play(0, 0)));
    REQUIRE(fight.apply(Choice::endTurn()));
    CHECK(fight.state().enemies[0].planned == "cower");
    REQUIRE(fight.apply(Choice::endTurn()));
    CHECK(fight.state().enemies[0].guard == 9);
    CHECK(fight.state().enemies[0].planned == "bite");
}

// Our below half goes by half the most health, rounded down, as the book's
// does: ours took the book's rule once this test found the two differed
TEST_CASE("Half an odd health rounds down, as every half does")
{
    Catalog catalog = smartCatalog();
    EnemyDef shy = catalog.enemies.at("coward");
    shy.id = "shy";
    shy.health = 25;
    catalog.enemies[shy.id] = shy;
    catalog.cards["cleave"] = {
        .id = "cleave", .name = "Cleave", .kind = CardKind::Attack,
        .cost = 1, .effects = {{.kind = EffectKind::Damage, .amount = 13}}};
    std::vector<std::string> deck = copies("pick_swing", 9);
    deck.insert(deck.begin(), "cleave");

    Fight fight(catalog, setupWith(deck, {"shy"}));
    REQUIRE(fight.apply(Choice::play(0, 0)));
    CHECK(fight.state().enemies[0].health == 12);
    REQUIRE(fight.apply(Choice::endTurn()));
    CHECK(fight.state().enemies[0].planned == "jab");
    REQUIRE(fight.apply(Choice::play(0, 0)));
    REQUIRE(fight.apply(Choice::endTurn()));
    CHECK(fight.state().enemies[0].planned == "cower");
}

TEST_CASE("A rule for being alone acts once the others are gone")
{
    Catalog catalog = smartCatalog();
    Fight fight(catalog, setupWith(copies("pick_swing", 15),
                                   {"loner", "dummy"}));
    for (int swing = 0; swing < 3; ++swing)
    {
        REQUIRE(fight.apply(Choice::play(0, 1)));
    }
    REQUIRE(fight.apply(Choice::endTurn()));
    REQUIRE(fight.apply(Choice::play(0, 1)));
    CHECK(fight.state().enemies[1].health == 0);
    CHECK(fight.state().enemies[0].planned == "bite");

    REQUIRE(fight.apply(Choice::endTurn()));
    CHECK(fight.state().enemies[0].planned == "howl");
    REQUIRE(fight.apply(Choice::endTurn()));
    CHECK(fight.view().enemies[0].statuses[Status::Might] == 3);
    int health = fight.state().health;
    REQUIRE(fight.apply(Choice::endTurn()));
    CHECK(fight.state().health == health - 6);
}

// Calling enemies in

TEST_CASE("Called enemies join at the right, and act from the next turn")
{
    Catalog catalog = smartCatalog();
    Fight fight(catalog, setupWith(copies("brace", 10), {"mother"}));
    REQUIRE(fight.apply(Choice::endTurn()));
    const std::vector<Enemy>& enemies = fight.state().enemies;
    REQUIRE(enemies.size() == 3);
    CHECK(enemies[1].id == "drip_bat");
    CHECK(enemies[2].id == "drip_bat");
    CHECK(fight.state().health == 50);
    const Event* arrived = lastEvent(fight, EventKind::Arrived);
    REQUIRE(arrived != nullptr);
    CHECK(arrived->who == 2);
    // Ours names the enemy that arrived only by its place, in who, and the
    // View says which enemy is there, where the book's names it by its id
    CHECK(fight.view().enemies.at(static_cast<std::size_t>(arrived->who)).id ==
          "drip_bat");

    CHECK(fight.seenIntention(1).acts);
    CHECK(fight.seenIntention(1).kind == MoveKind::Attack);
    REQUIRE(fight.apply(Choice::endTurn()));
    CHECK(fight.state().health == 44);
}

TEST_CASE("An enemy called in mid-turn shows no move until the next turn")
{
    Catalog catalog = smartCatalog();
    Fight fight(catalog, setupWith(copies("pick_swing", 10), {"hive"}));
    REQUIRE(fight.apply(Choice::play(0, 0)));
    REQUIRE(fight.state().enemies.size() == 2);
    CHECK(fight.state().enemies[1].planned.empty());
    CHECK_FALSE(fight.seenIntention(1).acts);
    CHECK(fight.seenIntention(0).acts);

    REQUIRE(fight.apply(Choice::endTurn()));
    CHECK(fight.state().health == 50);
    CHECK(fight.seenIntention(1).acts);
    REQUIRE(fight.apply(Choice::endTurn()));
    CHECK(fight.state().health == 47);
}

TEST_CASE("A fight never holds more than five living enemies")
{
    Catalog catalog = smartCatalog();
    Fight fight(catalog, setupWith(copies("brace", 15), {"brood"}));
    REQUIRE(fight.apply(Choice::endTurn()));
    CHECK(livingEnemies(fight) == 3);
    REQUIRE(fight.apply(Choice::endTurn()));
    CHECK(livingEnemies(fight) == 5);
    REQUIRE(fight.apply(Choice::endTurn()));
    CHECK(livingEnemies(fight) == MOST_ENEMIES);
    CHECK(fight.state().enemies.size() == 5);
}

TEST_CASE("A dead enemy won't act, and shows it whatever the Light")
{
    Catalog catalog = smartCatalog();
    for (int light : {6, 0})
    {
        FightSetup setup = setupWith(copies("pick_swing", 10),
                                     {"drip_bat", "drip_bat"});
        setup.light = light;
        Fight fight(catalog, setup);
        CHECK(fight.seenIntention(0).acts);
        REQUIRE(fight.apply(Choice::play(0, 0)));
        REQUIRE(fight.apply(Choice::play(0, 0)));
        CHECK(fight.state().enemies[0].planned.empty());
        CHECK_FALSE(fight.seenIntention(0).acts);
        CHECK(fight.seenIntention(1).acts);
    }
}

TEST_CASE("A setup can bring at most five enemies")
{
    Catalog catalog = smartCatalog();
    FightSetup setup = setupWith(copies("brace", 10),
                                 std::vector<std::string>(5, "dummy"));
    CHECK(checkSetup(catalog, setup).empty());
    setup.enemies.push_back("dummy");
    CHECK_FALSE(checkSetup(catalog, setup).empty());
}

// Deaths

TEST_CASE("A killing blow wakes no hurt, so nothing can undo it")
{
    Catalog catalog = smartCatalog();
    FightSetup setup = setupWith(copies("brace", 10), {"coward"});
    setup.health = 3;
    setup.finds = {"bandage"};
    Fight fight(catalog, setup);
    REQUIRE(fight.apply(Choice::endTurn()));
    CHECK(fight.state().health == 0);
    CHECK(fight.state().over);
    CHECK_FALSE(fight.state().won);
}

// Ours keeps its own rule, that the last enemy's death wakes what answers
// it, as every death does, where the book's lets nothing answer it, since
// the fight is won. The design leaves it open, and ours wins a fight only
// once the step the last death came in is done, as Chapter 11's contract
// has it. So this fails once, at its last check, as the Trophy heals 3
TEST_CASE("The last enemy's death ends the fight before anything answers" *
          doctest::expected_failures(1))
{
    Catalog catalog = smartCatalog();
    FightSetup setup = setupWith(copies("pick_swing", 10),
                                 {"drip_bat", "drip_bat"});
    setup.health = 40;
    setup.finds = {"trophy"};
    Fight fight(catalog, setup);
    REQUIRE(fight.apply(Choice::play(0, 0)));
    REQUIRE(fight.apply(Choice::play(0, 0)));
    CHECK(fight.state().health == 43);
    REQUIRE(fight.apply(Choice::play(0, 1)));
    REQUIRE(fight.apply(Choice::endTurn()));

    int health = fight.state().health;
    REQUIRE(fight.apply(Choice::play(0, 1)));
    CHECK(fight.state().won);
    CHECK(fight.state().health == health);
}
