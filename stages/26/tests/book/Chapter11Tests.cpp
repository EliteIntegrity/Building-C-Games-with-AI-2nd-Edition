// Chapter 11's tests: statuses, conditions, Gear, finds and their
// hooks, each in a fight
#include <algorithm>   // std::count, for counting cards in the hand
#include "doctest/doctest.h"
#include "TestHelpers.h"

using namespace rules;

// Ours reads someone's points of a status as statuses[Status::Might], where
// the book's reads them with pointsOf(statuses, Status::Might)

// The cards, enemies and finds these tests need, made in code so each test
// shows exactly what it plays. The data's own finds come from the files
static Catalog statusCatalog()
{
    Catalog catalog = testCatalog();
    auto add = [&](CardDef card) { catalog.cards[card.id] = card; };

    add({.id = "chisel", .name = "Chisel", .kind = CardKind::Attack,
         .cost = 1,
         .effects = {{.kind = EffectKind::Damage, .amount = 3},
                     {.kind = EffectKind::ApplyStatus, .amount = 3,
                      .status = Status::Bleed}}});
    add({.id = "rally", .name = "Rally", .kind = CardKind::Skill, .cost = 0,
         .effects = {{.kind = EffectKind::ApplyStatus, .amount = 2,
                      .target = Target::Self, .status = Status::Might}}});
    add({.id = "plant_feet", .name = "Plant Feet", .kind = CardKind::Skill,
         .cost = 0,
         .effects = {{.kind = EffectKind::ApplyStatus, .amount = 1,
                      .target = Target::Self, .status = Status::Footing}}});
    add({.id = "rattle", .name = "Rattle", .kind = CardKind::Skill,
         .cost = 0,
         .effects = {{.kind = EffectKind::ApplyStatus, .amount = 2,
                      .status = Status::Shaken}}});
    add({.id = "expose", .name = "Expose", .kind = CardKind::Skill,
         .cost = 0,
         .effects = {{.kind = EffectKind::ApplyStatus, .amount = 1,
                      .status = Status::Exposed}}});
    add({.id = "expose_all", .name = "Expose All", .kind = CardKind::Skill,
         .cost = 0,
         .effects = {{.kind = EffectKind::ApplyStatus, .amount = 1,
                      .target = Target::AllEnemies,
                      .status = Status::Exposed}}});
    add({.id = "bloodletting", .name = "Bloodletting",
         .kind = CardKind::Skill, .cost = 0,
         .effects = {{.kind = EffectKind::ApplyStatus, .amount = 4,
                      .target = Target::Self, .status = Status::Bleed}}});
    add({.id = "blind_swing", .name = "Blind Swing",
         .kind = CardKind::Attack, .cost = 1,
         .effects = {{.kind = EffectKind::Damage, .amount = 5,
                      .condition = Condition::NotDark},
                     {.kind = EffectKind::Damage, .amount = 12,
                      .condition = Condition::InDark}}});
    add({.id = "lamp_oil", .name = "Lamp Oil", .kind = CardKind::Skill,
         .cost = 1,
         .effects = {{.kind = EffectKind::ChangeLight, .amount = 3,
                      .target = Target::Self}},
         .usedUp = true});
    add({.id = "chalk", .name = "Chalk the Wall", .kind = CardKind::Skill,
         .cost = 0,
         .effects = {{.kind = EffectKind::Guard, .amount = 2,
                      .target = Target::Self}},
         .kept = true});
    add({.id = "belay_rig", .name = "Belay Rig", .kind = CardKind::Gear,
         .cost = 2,
         .triggers = {{.moment = Moment::TurnStart,
                       .effects = {{.kind = EffectKind::Guard, .amount = 3,
                                    .target = Target::Self}}}}});
    add({.id = "night_eyes", .name = "Night Eyes", .kind = CardKind::Gear,
         .cost = 2,
         .perks = {{.kind = PerkKind::IgnoreDarkDamage},
                   {.kind = PerkKind::DarkHitsHarder, .amount = 2}}});
    add({.id = "spare_copy", .name = "Spare Copy", .kind = CardKind::Skill,
         .cost = 0,
         .effects = {{.kind = EffectKind::AddCard, .amount = 1,
                      .target = Target::Self, .card = "pick_swing"},
                     {.kind = EffectKind::AddCard, .amount = 1,
                      .target = Target::Self, .card = "brace",
                      .pile = Pile::DiscardPile}}});
    add({.id = "salve", .name = "Salve", .kind = CardKind::Skill, .cost = 0,
         .effects = {{.kind = EffectKind::Heal, .amount = 5,
                      .target = Target::Self}}});
    add({.id = "tally", .name = "Tally Stick", .kind = CardKind::Gear,
         .cost = 0,
         .triggers = {{.moment = Moment::CardPlayed,
                       .effects = {{.kind = EffectKind::Guard, .amount = 1,
                                    .target = Target::Self}}}}});

    EnemyDef biter{.id = "biter", .name = "Biter", .health = 30};
    biter.moves = {{.id = "bite", .name = "Bite", .kind = MoveKind::Attack,
                    .effects = {{.kind = EffectKind::Damage, .amount = 3,
                                 .target = Target::Hero}}}};
    biter.pattern = {"bite"};
    catalog.enemies[biter.id] = biter;

    EnemyDef glowworm{.id = "glowworm", .name = "Glowworm", .health = 30};
    glowworm.triggers = {{.moment = Moment::Hurt,
                          .effects = {{.kind = EffectKind::ChangeLight,
                                       .amount = 1,
                                       .target = Target::Self}}}};
    catalog.enemies[glowworm.id] = glowworm;

    catalog.finds["rope_coil"] = {
        .id = "rope_coil", .name = "Rope Coil",
        .triggers = {{.moment = Moment::TurnEnd,
                      .effects = {{.kind = EffectKind::Guard, .amount = 2,
                                   .target = Target::Self}}}}};
    catalog.finds["bruise_charm"] = {
        .id = "bruise_charm", .name = "Bruise Charm",
        .triggers = {{.moment = Moment::Hurt,
                      .effects = {{.kind = EffectKind::ApplyStatus,
                                   .amount = 1, .target = Target::Self,
                                   .status = Status::Might}}}}};
    return catalog;
}

// Plays the first card in the hand with this id, on this enemy if it
// needs one. Fails the test if it can't
static void playCard(Fight& fight, const std::string& id,
                     int target = NO_TARGET)
{
    const std::vector<Card>& hand = fight.state().hand;
    for (int place = 0; place < static_cast<int>(hand.size()); ++place)
    {
        if (hand[place].id == id)
        {
            REQUIRE(fight.apply(Choice::play(place, target)));
            return;
        }
    }
    FAIL("There's no " << id << " in the hand");
}

// A setup with these cards first in the deck, then Braces
static FightSetup handOf(std::vector<std::string> cards,
                         std::vector<std::string> enemies = {"dummy"})
{
    for (const std::string& id : copies("brace", 10))
    {
        cards.push_back(id);
    }
    return setupWith(cards, enemies);
}

// Statuses

TEST_CASE("Might adds 1 damage to each hit for each point")
{
    Catalog catalog = statusCatalog();
    Fight fight(catalog, handOf({"rally", "pick_swing"}));
    playCard(fight, "rally");
    CHECK(fight.view().statuses[Status::Might] == 2);
    playCard(fight, "pick_swing", 0);
    CHECK(fight.state().enemies[0].health == 13);
}

TEST_CASE("Footing adds 1 to each Guard gained for each point")
{
    Catalog catalog = statusCatalog();
    Fight fight(catalog, handOf({"plant_feet", "brace"}));
    playCard(fight, "plant_feet");
    playCard(fight, "brace");
    CHECK(fight.state().guard == 5);
}

TEST_CASE("Shaken takes 2 off each hit, and wears off a turn at a time")
{
    Catalog catalog = statusCatalog();
    Fight fight(catalog, handOf({"rattle"}, {"biter"}));
    playCard(fight, "rattle", 0);
    CHECK(fight.view().enemies[0].statuses[Status::Shaken] == 2);

    REQUIRE(fight.apply(Choice::endTurn()));
    CHECK(fight.state().health == 49);
    CHECK(fight.view().enemies[0].statuses[Status::Shaken] == 1);
    REQUIRE(fight.apply(Choice::endTurn()));
    CHECK(fight.state().health == 48);
    CHECK(fight.view().enemies[0].statuses[Status::Shaken] == 0);
    REQUIRE(fight.apply(Choice::endTurn()));
    CHECK(fight.state().health == 45);
}

TEST_CASE("Exposed adds 2 to each hit its holder takes")
{
    Catalog catalog = statusCatalog();
    Fight fight(catalog, handOf({"expose", "pick_swing", "pick_swing"}));
    playCard(fight, "expose", 0);
    playCard(fight, "pick_swing", 0);
    CHECK(fight.state().enemies[0].health == 13);
    REQUIRE(fight.apply(Choice::endTurn()));
    CHECK(fight.view().enemies[0].statuses[Status::Exposed] == 0);
}

TEST_CASE("A status for all enemies reaches every living one")
{
    Catalog catalog = statusCatalog();
    Fight fight(catalog, handOf({"expose_all"}, {"dummy", "dummy"}));
    playCard(fight, "expose_all");
    for (const EnemyView& enemy : fight.view().enemies)
    {
        CHECK(enemy.statuses[Status::Exposed] == 1);
    }
}

TEST_CASE("Bleed hurts at the end of its holder's turn, past Guard, then "
          "halves")
{
    Catalog catalog = statusCatalog();
    Fight fight(catalog, handOf({"bloodletting", "brace"}));
    playCard(fight, "bloodletting");
    playCard(fight, "brace");
    REQUIRE(fight.apply(Choice::endTurn()));
    CHECK(fight.state().health == 46);
    CHECK(fight.view().statuses[Status::Bleed] == 2);
    REQUIRE(fight.apply(Choice::endTurn()));
    CHECK(fight.state().health == 44);
    CHECK(fight.view().statuses[Status::Bleed] == 1);
}

TEST_CASE("An enemy bleeds at the end of its own turn")
{
    Catalog catalog = statusCatalog();
    Fight fight(catalog, handOf({"chisel"}));
    playCard(fight, "chisel", 0);
    CHECK(fight.state().enemies[0].health == 17);
    REQUIRE(fight.apply(Choice::endTurn()));
    CHECK(fight.state().enemies[0].health == 14);
    CHECK(fight.view().enemies[0].statuses[Status::Bleed] == 1);
}

TEST_CASE("A status change is logged, with who, which and the points now")
{
    Catalog catalog = statusCatalog();
    Fight fight(catalog, handOf({"rally"}));
    playCard(fight, "rally");
    const Event* changed = lastEvent(fight, EventKind::StatusChanged);
    REQUIRE(changed != nullptr);
    CHECK(changed->who == HERO);
    CHECK(changed->status == Status::Might);
    // Ours carries the change in points, where the book's carries the points
    // now. From none, both are 2, so this is as the book has it
    CHECK(changed->amount == 2);
}

// The lamp

TEST_CASE("In the Dark, every enemy hit deals 2 more")
{
    Catalog catalog = statusCatalog();
    FightSetup setup = handOf({}, {"biter"});
    setup.light = 0;
    Fight fight(catalog, setup);
    REQUIRE(fight.apply(Choice::endTurn()));
    CHECK(fight.state().health == 45);
}

TEST_CASE("A condition picks the effect: 5 damage, or 12 in the Dark")
{
    Catalog catalog = statusCatalog();
    FightSetup setup = handOf({"blind_swing"});
    Fight lit(catalog, setup);
    playCard(lit, "blind_swing", 0);
    CHECK(lit.state().enemies[0].health == 15);

    setup.light = 0;
    Fight dark(catalog, setup);
    playCard(dark, "blind_swing", 0);
    CHECK(dark.state().enemies[0].health == 8);
}

// Cards that leave and cards that stay

TEST_CASE("A card that's used up leaves the fight")
{
    Catalog catalog = statusCatalog();
    Fight fight(catalog, setupWith({"lamp_oil", "brace", "brace", "brace",
                                    "brace", "brace"}));
    playCard(fight, "lamp_oil");
    CHECK(fight.state().light == 9);
    CHECK(idsOf(fight.view().usedUpPile) ==
          std::vector<std::string>{"lamp_oil"});
    CHECK(lastEvent(fight, EventKind::UsedUp) != nullptr);
    for (int turn = 0; turn < 4; ++turn)
    {
        REQUIRE(fight.apply(Choice::endTurn()));
        for (const Card& card : fight.state().hand)
        {
            CHECK(card.id != "lamp_oil");
        }
    }
}

TEST_CASE("A kept card stays in the hand when the turn ends")
{
    Catalog catalog = statusCatalog();
    Fight fight(catalog, handOf({"chalk"}));
    REQUIRE(fight.apply(Choice::endTurn()));
    std::vector<std::string> hand = idsOf(fight.state().hand);
    CHECK(hand.size() == 6);
    CHECK(std::count(hand.begin(), hand.end(), "chalk") == 1);
}

// Gear

TEST_CASE("Gear goes into play, and its trigger acts each turn")
{
    Catalog catalog = statusCatalog();
    Fight fight(catalog, handOf({"belay_rig"}));
    playCard(fight, "belay_rig");
    CHECK(idsOf(fight.view().inPlay) ==
          std::vector<std::string>{"belay_rig"});
    CHECK(lastEvent(fight, EventKind::PutInPlay) != nullptr);
    CHECK(fight.state().guard == 0);
    REQUIRE(fight.apply(Choice::endTurn()));
    CHECK(fight.state().guard == 3);
}

TEST_CASE("Night Eyes stops the Dark's extra damage, and hits harder in it")
{
    Catalog catalog = statusCatalog();
    FightSetup setup = handOf({"night_eyes", "pick_swing"}, {"biter"});
    setup.light = 0;
    Fight fight(catalog, setup);
    playCard(fight, "night_eyes");
    playCard(fight, "pick_swing", 0);
    CHECK(fight.state().enemies[0].health == 23);
    REQUIRE(fight.apply(Choice::endTurn()));
    CHECK(fight.state().health == 47);
}

// Moments

TEST_CASE("Gear wakes for each card played after it, but not for itself")
{
    Catalog catalog = statusCatalog();
    Fight fight(catalog, handOf({"tally", "brace"}));
    playCard(fight, "tally");
    CHECK(fight.state().guard == 0);
    playCard(fight, "brace");
    CHECK(fight.state().guard == 5);
}

TEST_CASE("A turn's end comes before the enemies move")
{
    Catalog catalog = statusCatalog();
    FightSetup setup = handOf({}, {"biter"});
    setup.finds = {"rope_coil"};
    Fight fight(catalog, setup);
    REQUIRE(fight.apply(Choice::endTurn()));
    CHECK(fight.state().health == 49);
}

TEST_CASE("A find wakes when the hero is hurt, not when Guard takes it all")
{
    Catalog catalog = statusCatalog();
    FightSetup setup = handOf({"brace"}, {"biter"});
    setup.finds = {"bruise_charm"};
    Fight fight(catalog, setup);
    playCard(fight, "brace");
    REQUIRE(fight.apply(Choice::endTurn()));
    CHECK(fight.state().health == 50);
    CHECK(fight.view().statuses[Status::Might] == 0);
    REQUIRE(fight.apply(Choice::endTurn()));
    CHECK(fight.state().health == 47);
    CHECK(fight.view().statuses[Status::Might] == 1);
}

TEST_CASE("An enemy's trigger wakes when that enemy is hurt, and no other")
{
    Catalog catalog = statusCatalog();
    Fight fight(catalog, handOf({"pick_swing", "pick_swing"},
                                {"glowworm", "dummy"}));
    playCard(fight, "pick_swing", 1);
    CHECK(fight.state().light == 6);
    playCard(fight, "pick_swing", 0);
    CHECK(fight.state().light == 7);
}

// Intentions

TEST_CASE("An intention's number counts the enemy's own statuses")
{
    Catalog catalog = statusCatalog();
    Fight fight(catalog, handOf({"rattle", "pick_swing", "pick_swing"},
                                {"biter", "drip_bat", "drip_bat"}));
    CHECK(fight.seenIntention(0).amount == 3);
    playCard(fight, "rattle", 0);
    CHECK(fight.seenIntention(0).amount == 1);

    playCard(fight, "pick_swing", 1);
    playCard(fight, "pick_swing", 1);
    CHECK(fight.state().enemies[1].health == 0);
    CHECK(fight.seenIntention(2).amount == 5);
}

// Effects

TEST_CASE("Healing never goes above full health")
{
    Catalog catalog = statusCatalog();
    FightSetup setup = handOf({"salve"});
    setup.health = 48;
    Fight fight(catalog, setup);
    playCard(fight, "salve");
    CHECK(fight.state().health == 50);
    const Event* healed = lastEvent(fight, EventKind::Healed);
    REQUIRE(healed != nullptr);
    CHECK(healed->amount == 2);
}

TEST_CASE("Adding a card puts a new copy in the hand or the discard pile")
{
    Catalog catalog = statusCatalog();
    Fight fight(catalog, handOf({"spare_copy"}));
    playCard(fight, "spare_copy");
    const std::vector<Card>& hand = fight.state().hand;
    REQUIRE(!hand.empty());
    CHECK(hand.back().id == "pick_swing");
    // A number no card in the deck has. Ours numbers the deck's 11 cards
    // from 0, so 0 to 10, where the book's numbers them from 1, so 1 to 11
    CHECK(hand.back().number > 10);
    CHECK(idsOf(fight.state().discardPile) ==
          std::vector<std::string>{"brace", "spare_copy"});
    CHECK(lastEvent(fight, EventKind::CardAdded) != nullptr);
}
