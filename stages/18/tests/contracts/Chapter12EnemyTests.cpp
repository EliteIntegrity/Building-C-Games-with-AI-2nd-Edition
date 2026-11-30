// Chapter 12's tests of the two new enemies in the data, as the design gives
// them: the Tunnel Worm, which hits hard and then burrows behind a big
// Guard, in turn, and the Swarm Mother, which calls two Drip Bats every
// third turn. Both are tougher enemies, so both choose some moves by chance.
// And how an intention shows an attack that lands more than once, as the
// Worm's Lash does
#include <cstddef>   // std::size_t, for counting turns
#include <optional>  // std::nullopt, for what an intention leaves out
#include <string>    // std::string, for ids and events as text
#include <vector>    // std::vector, for decks, plans and events
#include "doctest/doctest.h"
#include "Chapter12Helpers.h"

using namespace rules;
using Plans = std::vector<std::string>;
using Texts = std::vector<std::string>;

// The move with this id in the enemy's moves, which the test fails without
static const MoveDef& moveIn(const EnemyDef& enemy, const std::string& id)
{
    const MoveDef* move = enemy.findMove(id);
    REQUIRE_MESSAGE(move != nullptr, enemy.id, " has no move ", id);
    return *move;
}

TEST_CASE("The Tunnel Worm hits hard, then burrows behind a big Guard")
{
    const Catalog catalog = starterCatalog();
    const EnemyDef* worm = catalog.findEnemy("tunnel_worm");
    REQUIRE(worm != nullptr);
    CHECK(worm->name == "Tunnel Worm");
    CHECK(worm->health == 30);
    REQUIRE(worm->moves.size() == 3);
    CHECK(worm->moves[0].id == "crush");
    CHECK(worm->moves[1].id == "lash");
    CHECK(worm->moves[2].id == "burrow");
    CHECK(moveIn(*worm, "crush").name == "Crush");
    CHECK(moveIn(*worm, "crush").kind == MoveKind::Attack);
    CHECK(effectsText(moveIn(*worm, "crush").effects) ==
          "damage 12 x1 at hero");
    CHECK(moveIn(*worm, "lash").name == "Lash");
    CHECK(moveIn(*worm, "lash").kind == MoveKind::Attack);
    CHECK(effectsText(moveIn(*worm, "lash").effects) == "damage 6 x2 at hero");
    CHECK(moveIn(*worm, "burrow").name == "Burrow");
    CHECK(moveIn(*worm, "burrow").kind == MoveKind::Guard);
    CHECK(effectsText(moveIn(*worm, "burrow").effects) ==
          "guard 14 x1 at self");

    // Its strike is Crush or Lash by chance, Crush twice as often, and the
    // first time it plans below half health, it lashes out with a Crush
    CHECK(chancesText(worm->chances) == "strike: crush 2, lash 1");
    CHECK(worm->pattern == std::vector<std::string>{"strike", "burrow"});
    CHECK(rulesText(worm->rules) == "health_below_half crush");
    CHECK(worm->rules ==
          std::vector<RuleDef>{{When::HealthBelowHalf, "crush"}});
    CHECK(worm->triggers.empty());
}

TEST_CASE("The Tunnel Worm's strikes come by chance, from the fight's seed")
{
    // From seed 0, its strikes pick places 0, 0, 1 and 0: Crush, Crush,
    // Lash and Crush, with a Burrow after each. The Bright shows each in
    // full, the Dim only its kind, and the Dark only that it will move
    const Catalog catalog = starterCatalog();
    const FightSetup setup = setupWith(copies("brace", 40), {"tunnel_worm"});
    Fight fight(catalog, setup);
    const Plans plans = {"crush", "burrow", "crush", "burrow", "lash",
                         "burrow", "crush"};
    const std::vector<Intention> seen = {
        {.kind = MoveKind::Attack, .amount = 12, .move = "crush"},
        {.kind = MoveKind::Guard, .amount = 14, .move = "burrow"},
        {.kind = MoveKind::Attack, .amount = 12, .move = "crush"},
        {MoveKind::Guard, std::nullopt},
        {MoveKind::Attack, std::nullopt}, {MoveKind::Guard, std::nullopt},
        {.acts = true}};
    const std::vector<std::vector<int>> damage = {{12}, {}, {12}, {},
                                                  {6, 6}, {}};
    for (std::size_t turn = 0; turn < plans.size(); ++turn)
    {
        CAPTURE(turn);
        CHECK(plansOf(fight) == Plans{plans[turn]});
        CHECK(fight.seenIntention(0) == seen[turn]);
        if (turn < damage.size())
        {
            CHECK(amountsOf(choose(fight, Choice::endTurn()),
                            EventKind::Damaged) == damage[turn]);
        }
    }
    CHECK(fight.state().health == 14);
    CHECK(fight.state().enemies[0].guard == 14);
    CHECK(fight.state().fightStream.used() == 4);
    checkEventsAddUp(fight, setup);

    // From seed 42, its strikes pick 1, 1 and 0: Lash, Lash and Crush
    FightSetup other = setup;
    other.seed = 42;
    Fight lashing(catalog, other);
    Plans lashed;
    for (int turn = 0; turn < 5; ++turn)
    {
        lashed.push_back(lashing.state().enemies[0].planned);
        REQUIRE(lashing.apply(Choice::endTurn()));
    }
    CHECK(lashed == Plans{"lash", "burrow", "lash", "burrow", "crush"});
}

TEST_CASE("An intention shows how many times an attack's hit lands")
{
    // An attack whose number shows lands once unless it says otherwise, and
    // an intention that shows no number, or a Guard's, has no hits
    CHECK(Intention{MoveKind::Attack, 6}.hits == 1);
    CHECK(Intention{MoveKind::Attack, 6, 2}.hits == 2);
    CHECK(Intention{MoveKind::Attack, 6, 2} != Intention{MoveKind::Attack, 6});
    CHECK_FALSE(Intention{MoveKind::Attack, std::nullopt}.hits.has_value());
    CHECK_FALSE(Intention{MoveKind::Guard, 14}.hits.has_value());
    CHECK_FALSE(Intention{.acts = true}.hits.has_value());

    // From seed 42, the Tunnel Worm lashes first. The Bright shows its 6
    // and that it lands twice, and so it does
    const Catalog catalog = starterCatalog();
    FightSetup setup =
        setupWithFinds(copies("brace", 10), {"tunnel_worm"}, {});
    setup.seed = 42;
    Fight bright(catalog, setup);
    REQUIRE(plansOf(bright) == Plans{"lash"});
    const Intention lash{.kind = MoveKind::Attack,
                         .amount = 6,
                         .hits = 2,
                         .move = "lash"};
    CHECK(bright.seenIntention(0) == lash);
    CHECK(bright.view().enemies[0].intention == lash);
    CHECK(amountsOf(choose(bright, Choice::endTurn()), EventKind::Damaged) ==
          std::vector<int>{6, 6});

    // The Dim shows only that it attacks, unless the Canary Cage shows it
    // in full, hits and all. The Dark shows only that it acts
    setup.light = 2;
    CHECK(Fight(catalog, setup).seenIntention(0) ==
          Intention{MoveKind::Attack, std::nullopt});
    setup.finds = {"canary_cage"};
    CHECK(Fight(catalog, setup).seenIntention(0) == lash);
    setup.finds.clear();
    setup.light = 0;
    CHECK(Fight(catalog, setup).seenIntention(0) == Intention{.acts = true});

    // From seed 0, it crushes first, which lands once
    setup.light = 6;
    setup.seed = 0;
    Fight crushing(catalog, setup);
    REQUIRE(plansOf(crushing) == Plans{"crush"});
    CHECK(crushing.seenIntention(0) == Intention{.kind = MoveKind::Attack,
                                                 .amount = 12,
                                                 .hits = 1,
                                                 .move = "crush"});
}

TEST_CASE("The Swarm Mother calls two Drip Bats every third turn")
{
    const Catalog catalog = starterCatalog();
    const EnemyDef* mother = catalog.findEnemy("swarm_mother");
    REQUIRE(mother != nullptr);
    CHECK(mother->name == "Swarm Mother");
    CHECK(mother->health == 50);
    REQUIRE(mother->moves.size() == 3);
    CHECK(mother->moves[0].id == "sting");
    CHECK(mother->moves[1].id == "shelter");
    CHECK(mother->moves[2].id == "call");
    CHECK(moveIn(*mother, "sting").name == "Sting");
    CHECK(moveIn(*mother, "sting").kind == MoveKind::Attack);
    CHECK(effectsText(moveIn(*mother, "sting").effects) ==
          "damage 8 x1 at hero");
    CHECK(moveIn(*mother, "shelter").name == "Shelter");
    CHECK(moveIn(*mother, "shelter").kind == MoveKind::Guard);
    CHECK(effectsText(moveIn(*mother, "shelter").effects) ==
          "guard 6 x1 at all_enemies");
    CHECK(moveIn(*mother, "call").name == "Call the Swarm");
    CHECK(moveIn(*mother, "call").kind == MoveKind::Trick);
    CHECK(effectsText(moveIn(*mother, "call").effects) ==
          "summon 2 x1 at self drip_bat");

    // Between its calls it stings or shelters by chance, stinging twice
    // as often
    CHECK(chancesText(mother->chances) == "brood: sting 2, shelter 1");
    CHECK(mother->pattern ==
          std::vector<std::string>{"brood", "brood", "call"});
    CHECK(mother->rules.empty());
    CHECK(mother->triggers.empty());
}

TEST_CASE("The Swarm Mother's calls bring Bats until five are alive")
{
    // From seed 0, at Light 10, so all is Bright, with 99 health to live
    // through nine turns. Its broods pick Sting, Sting, Shelter, Sting,
    // Sting and Sting. Each Bat swoops from the turn after it arrives
    const Catalog catalog = starterCatalog();
    FightSetup setup = setupWith(copies("brace", 50), {"swarm_mother"});
    setup.light = 10;
    setup.health = 99;
    setup.maxHealth = 99;
    Fight fight(catalog, setup);
    const Plans plans = {"sting", "sting", "call",  "shelter", "sting",
                         "call",  "sting", "sting", "call"};
    const std::vector<Texts> arrived = {
        {}, {}, {"Arrived @1 10", "Arrived @2 10"},
        {}, {}, {"Arrived @3 10", "Arrived @4 10"},
        {}, {}, {}};
    const std::vector<std::vector<int>> damage = {
        {8}, {8}, {}, {3, 3}, {8, 3, 3}, {3, 3},
        {8, 3, 3, 3, 3}, {8, 3, 3, 3, 3}, {3, 3, 3, 3}};
    for (std::size_t turn = 0; turn < plans.size(); ++turn)
    {
        CAPTURE(turn);
        CHECK(fight.state().enemies[0].planned == plans[turn]);
        const std::vector<Event> events = choose(fight, Choice::endTurn());
        CHECK(eventTexts(events, {EventKind::Arrived}) == arrived[turn]);
        CHECK(amountsOf(events, EventKind::Damaged) == damage[turn]);
    }
    CHECK(fight.state().enemies.size() == 5);
    CHECK(fight.state().health == 5);
    checkEventsAddUp(fight, setup);
}

TEST_CASE("The Bats the Swarm Mother calls are Drip Bats, frenzy and all")
{
    // Two Pick Swings kill the first Bat in the fourth turn, and the other
    // gains 2 Might, so its Swoop shows 5, which from Chapter 14 is the
    // Swoop's 3 and the 2 Might, and deals 5. The Mother's Shelter then
    // guards her and the Bat still alive
    const Catalog catalog = starterCatalog();
    FightSetup setup = setupWith(copies("pick_swing", 25), {"swarm_mother"});
    setup.light = 10;
    Fight fight(catalog, setup);
    endTurns(fight, 3);
    CHECK(plansOf(fight) == Plans{"shelter", "swoop", "swoop"});
    REQUIRE(fight.apply(Choice::play(0, 1)));
    CHECK(eventTexts(choose(fight, Choice::play(0, 1))) ==
          Texts{"Played @1 pick_swing#16", "StaminaChanged -1",
                "Damaged @1 5", "Died @1", "StatusChanged @2 might 2",
                "Discarded pick_swing#16"});
    CHECK(fight.seenIntention(2) ==
          Intention{.kind = MoveKind::Attack,
                    .amount = 5,
                    .parts = {basePart(3), statusPart(Status::Might, 2)},
                    .move = "swoop"});
    const std::vector<Event> events = choose(fight, Choice::endTurn());
    CHECK(whosOf(events, EventKind::GuardGained) == std::vector<int>{0, 2});
    CHECK(amountsOf(events, EventKind::Damaged) == std::vector<int>{5});
    CHECK(fight.state().health == 29);
    checkEventsAddUp(fight, setup);
}
