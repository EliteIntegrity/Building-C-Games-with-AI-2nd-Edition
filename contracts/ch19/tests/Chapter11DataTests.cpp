// Chapter 11's tests of what the data files hold: the eight finds and the
// Drip Bats' frenzy in a fight, then the loader reading the new fields and
// refusing what the format doesn't allow
#include "doctest/doctest.h"
#include "TestHelpers.h"
#include "content/Load.h"

using namespace rules;

// Finds, from the data files

TEST_CASE("Spare Wick starts each fight with 2 more Light")
{
    Catalog catalog = starterCatalog();
    FightSetup setup = setupWith(copies("brace", 10), {"pale_crawler"});
    setup.finds = {"spare_wick"};
    Fight fight(catalog, setup);
    CHECK(fight.state().light == 8);
    const Event* woke = lastEvent(fight, EventKind::FindWoke);
    REQUIRE(woke != nullptr);
    CHECK(woke->id == "spare_wick");
}

TEST_CASE("Old Helmet's Guard lasts through the first turn")
{
    Catalog catalog = starterCatalog();
    FightSetup setup = setupWith(copies("brace", 10), {"pale_crawler"});
    setup.finds = {"old_helmet"};
    Fight fight(catalog, setup);
    CHECK(fight.state().guard == 6);
    REQUIRE(fight.apply(Choice::endTurn()));
    CHECK(fight.state().health == 50);
}

TEST_CASE("Water Flask heals after a won fight, up to full health")
{
    Catalog catalog = testCatalog();
    FightSetup setup = setupWith(copies("pick_swing", 10));
    setup.finds = {"water_flask"};
    setup.health = 40;
    Fight fight(catalog, setup);
    for (int i = 0; i < 3; ++i)
    {
        REQUIRE(fight.apply(Choice::play(0, 0)));
    }
    REQUIRE(fight.apply(Choice::endTurn()));
    REQUIRE(fight.apply(Choice::play(0, 0)));
    CHECK(fight.state().won);
    CHECK(fight.state().health == 44);
}

TEST_CASE("Canary Cage shows intentions in full in the Dim")
{
    Catalog catalog = starterCatalog();
    FightSetup setup = setupWith(copies("brace", 10), {"pale_crawler"});
    setup.light = 3;
    setup.finds = {"canary_cage"};
    Fight fight(catalog, setup);
    CHECK(fight.visibility() == Visibility::Dim);
    Intention seen = fight.view().enemies[0].intention;
    CHECK(seen.seen == Visibility::Bright);
    CHECK(seen.amount == 6);
}

TEST_CASE("Glowstone gives Guard when the Light becomes 3, and only then")
{
    Catalog catalog = testCatalog();
    FightSetup setup = setupWith(copies("brace", 10));
    setup.light = 4;
    setup.finds = {"glowstone"};
    Fight fight(catalog, setup);
    CHECK(fight.state().guard == 0);
    REQUIRE(fight.apply(Choice::endTurn()));
    CHECK(fight.state().light == 3);
    CHECK(fight.state().guard == 5);
    REQUIRE(fight.apply(Choice::endTurn()));
    CHECK(fight.state().light == 2);
    CHECK(fight.state().guard == 0);
}

TEST_CASE("Lucky Carabiner saves the hero once, and then breaks")
{
    Catalog catalog = starterCatalog();
    FightSetup setup = setupWith(copies("brace", 10), {"pale_crawler"});
    setup.health = 6;
    setup.finds = {"lucky_carabiner"};
    Fight fight(catalog, setup);
    REQUIRE(fight.apply(Choice::endTurn()));
    CHECK(fight.state().health == 1);
    CHECK_FALSE(fight.state().over);
    CHECK(fight.state().finds.empty());
    CHECK(lastEvent(fight, EventKind::FindBroke) != nullptr);
    REQUIRE(fight.apply(Choice::endTurn()));
    CHECK(fight.state().over);
    CHECK_FALSE(fight.state().won);
}

// Enemies' triggers, from the data files

TEST_CASE("When one Drip Bat dies, the other gains 2 Might")
{
    Catalog catalog = testCatalog();
    Fight fight(catalog, setupWith(copies("pick_swing", 10),
                                   {"drip_bat", "drip_bat"}));
    REQUIRE(fight.apply(Choice::play(0, 0)));
    REQUIRE(fight.apply(Choice::play(0, 0)));
    CHECK(fight.state().enemies[0].health == 0);
    CHECK(pointsOf(fight.view().enemies[1].statuses, Status::Might) == 2);
    REQUIRE(fight.apply(Choice::endTurn()));
    CHECK(fight.state().health == 45);
}

// The data files

TEST_CASE("The data's finds load, each with a trigger or a perk")
{
    content::Content loaded = content::loadFolder(DATA_DIR);
    CHECK(loaded.problems.empty());
    for (const char* id : {"spare_wick", "canary_cage", "old_helmet",
                           "climbing_gloves", "glowstone", "water_flask",
                           "lucky_carabiner", "brass_compass"})
    {
        const FindDef* find = loaded.catalog.findFind(id);
        REQUIRE_MESSAGE(find != nullptr, id);
        CHECK(find->triggers.size() + find->perks.size() > 0);
    }
}

TEST_CASE("A setup can only bring finds the catalog has")
{
    Catalog catalog = starterCatalog();
    FightSetup setup = firstFight();
    setup.finds = {"spare_wick"};
    CHECK(checkSetup(catalog, setup).empty());
    setup.finds = {"lost_map"};
    CHECK_FALSE(checkSetup(catalog, setup).empty());
}

static const std::string NO_ENEMIES = R"({ "enemies": [
  { "id": "rat", "name": "Rat", "health": 5,
    "moves": [ { "id": "nip", "name": "Nip", "kind": "attack",
                 "effects": [ { "do": "damage", "amount": 1 } ] } ],
    "pattern": [ "nip" ] } ] })";

static const std::string ONE_CARD_DECK =
    R"({ "startingHealth": 30, "startingDeck": [ "jab" ] })";

// Loads one card's JSON, with a rat and a deck of it, and returns what the
// loader thought
static content::Content loadCard(const std::string& card)
{
    return content::loadText(R"({ "cards": [ )" + card + " ] }",
                             NO_ENEMIES, ONE_CARD_DECK);
}

TEST_CASE("A card's statuses, conditions and flags load from the JSON")
{
    content::Content loaded = loadCard(R"({ "id": "jab", "name": "Jab",
      "kind": "attack", "rarity": "common", "cost": 1, "usedUp": true,
      "text": "Apply 2 Shaken. If the Light is 3 or less, deal 4 damage.",
      "effects": [
        { "do": "apply_status", "status": "shaken", "amount": 2 },
        { "do": "damage", "amount": 4, "if": "light_at_most",
          "light": 3 } ] })");
    REQUIRE(loaded.problems.empty());
    const CardDef* jab = loaded.catalog.findCard("jab");
    REQUIRE(jab != nullptr);
    CHECK(jab->usedUp);
    CHECK_FALSE(jab->kept);
    REQUIRE(jab->effects.size() == 2);
    CHECK(jab->effects[0].kind == EffectKind::ApplyStatus);
    CHECK(jab->effects[0].status == Status::Shaken);
    CHECK(jab->effects[0].target == Target::Chosen);
    CHECK(jab->effects[1].condition == Condition::LightAtMost);
    CHECK(jab->effects[1].conditionAmount == 3);
}

TEST_CASE("Gear loads with its triggers and perks")
{
    content::Content loaded = loadCard(R"({ "id": "jab", "name": "Jab",
      "kind": "gear", "rarity": "common", "cost": 1,
      "text": "Each turn, gain 3 Guard. Hit 2 harder in the Dark.",
      "triggers": [ { "when": "turn_start",
        "effects": [ { "do": "guard", "amount": 3 } ] } ],
      "perks": [ { "perk": "dark_hits_harder", "amount": 2 } ] })");
    REQUIRE(loaded.problems.empty());
    const CardDef* jab = loaded.catalog.findCard("jab");
    REQUIRE(jab != nullptr);
    CHECK(jab->effects.empty());
    REQUIRE(jab->triggers.size() == 1);
    CHECK(jab->triggers[0].moment == Moment::TurnStart);
    REQUIRE(jab->triggers[0].effects.size() == 1);
    CHECK(jab->triggers[0].effects[0].target == Target::Self);
    REQUIRE(jab->perks.size() == 1);
    CHECK(jab->perks[0].kind == PerkKind::DarkHitsHarder);
    CHECK(jab->perks[0].amount == 2);
}

TEST_CASE("A status the format doesn't know is refused")
{
    content::Content loaded = loadCard(R"({ "id": "jab", "name": "Jab",
      "kind": "attack", "rarity": "common", "cost": 1,
      "text": "Apply 2 Fury.",
      "effects": [ { "do": "apply_status", "status": "fury",
                     "amount": 2 } ] })");
    CHECK_FALSE(loaded.problems.empty());
}

TEST_CASE("A Light condition needs its amount of Light")
{
    content::Content loaded = loadCard(R"({ "id": "jab", "name": "Jab",
      "kind": "attack", "rarity": "common", "cost": 1,
      "text": "Deal 3 damage.",
      "effects": [ { "do": "damage", "amount": 3,
                     "if": "light_at_least" } ] })");
    CHECK_FALSE(loaded.problems.empty());
}

TEST_CASE("Gear needs a trigger or a perk, and a moment the format knows")
{
    content::Content none = loadCard(R"({ "id": "jab", "name": "Jab",
      "kind": "gear", "rarity": "common", "cost": 1,
      "text": "Nothing at all." })");
    CHECK_FALSE(none.problems.empty());

    content::Content odd = loadCard(R"({ "id": "jab", "name": "Jab",
      "kind": "gear", "rarity": "common", "cost": 1,
      "text": "Gain 3 Guard now and then.",
      "triggers": [ { "when": "sometimes",
        "effects": [ { "do": "guard", "amount": 3 } ] } ] })");
    CHECK_FALSE(odd.problems.empty());
}

TEST_CASE("Gear can't be used up, since it stays in play")
{
    content::Content loaded = loadCard(R"({ "id": "jab", "name": "Jab",
      "kind": "gear", "rarity": "common", "cost": 1, "usedUp": true,
      "text": "Each turn, gain 3 Guard.",
      "triggers": [ { "when": "turn_start",
        "effects": [ { "do": "guard", "amount": 3 } ] } ] })");
    CHECK_FALSE(loaded.problems.empty());
}

TEST_CASE("Only a find can survive a killing blow")
{
    content::Content loaded = loadCard(R"({ "id": "jab", "name": "Jab",
      "kind": "gear", "rarity": "common", "cost": 1,
      "text": "Survive on 1 health.",
      "perks": [ { "perk": "survive_once", "amount": 1 } ] })");
    CHECK_FALSE(loaded.problems.empty());
}

TEST_CASE("An effect can't have a field that what it does doesn't use")
{
    content::Content loaded = loadCard(R"({ "id": "jab", "name": "Jab",
      "kind": "attack", "rarity": "common", "cost": 1,
      "text": "Deal 3 damage.",
      "effects": [ { "do": "damage", "amount": 3,
                     "status": "bleed" } ] })");
    CHECK_FALSE(loaded.problems.empty());
}

TEST_CASE("A card can only add a card the data has")
{
    content::Content loaded = loadCard(R"({ "id": "jab", "name": "Jab",
      "kind": "skill", "rarity": "common", "cost": 1,
      "text": "Add 1 Ghost to your hand.",
      "effects": [ { "do": "add_card", "card": "ghost",
                     "amount": 1 } ] })");
    CHECK_FALSE(loaded.problems.empty());
}

static const std::string JAB = R"({ "cards": [
  { "id": "jab", "name": "Jab", "kind": "attack", "rarity": "common",
    "cost": 1, "text": "Deal 1 damage.",
    "effects": [ { "do": "damage", "amount": 1 } ] } ] })";

// Loads one find's JSON, with a jab, a rat and a deck of the jab, and
// returns what the loader thought
static content::Content loadFind(const std::string& find)
{
    return content::loadText(JAB, NO_ENEMIES, ONE_CARD_DECK,
                             R"({ "finds": [ )" + find + " ] }");
}

TEST_CASE("A trigger's damage must name its target, and can't choose one")
{
    content::Content unnamed = loadFind(R"({ "id": "ember", "name": "Ember",
      "text": "Each turn, deal 2 damage.",
      "triggers": [ { "when": "turn_start",
        "effects": [ { "do": "damage", "amount": 2 } ] } ] })");
    CHECK_FALSE(unnamed.problems.empty());

    content::Content chosen = loadFind(R"({ "id": "ember", "name": "Ember",
      "text": "Each turn, deal 2 damage.",
      "triggers": [ { "when": "turn_start",
        "effects": [ { "do": "damage", "amount": 2,
                       "target": "chosen" } ] } ] })");
    CHECK_FALSE(chosen.problems.empty());

    content::Content named = loadFind(R"({ "id": "ember", "name": "Ember",
      "text": "Each turn, deal 2 damage to every enemy.",
      "triggers": [ { "when": "turn_start",
        "effects": [ { "do": "damage", "amount": 2,
                       "target": "all_enemies" } ] } ] })");
    CHECK(named.problems.empty());
}

TEST_CASE("An enemy's statuses go to the hero, and its triggers' to itself")
{
    content::Content loaded = content::loadText(JAB, R"({ "enemies": [
      { "id": "spider", "name": "Spider", "health": 9,
        "moves": [ { "id": "bite", "name": "Bite", "kind": "trick",
          "effects": [ { "do": "apply_status", "status": "bleed",
                         "amount": 2 } ] } ],
        "pattern": [ "bite" ],
        "triggers": [ { "when": "hurt",
          "effects": [ { "do": "apply_status", "status": "might",
                         "amount": 1 } ] } ] } ] })", ONE_CARD_DECK);
    REQUIRE(loaded.problems.empty());
    const EnemyDef* spider = loaded.catalog.findEnemy("spider");
    REQUIRE(spider != nullptr);
    CHECK(spider->moves[0].effects[0].target == Target::Hero);
    REQUIRE(spider->triggers.size() == 1);
    CHECK(spider->triggers[0].moment == Moment::Hurt);
    CHECK(spider->triggers[0].effects[0].target == Target::Self);
}
