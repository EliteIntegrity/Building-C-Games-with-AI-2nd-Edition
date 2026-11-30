// Chapter 21's data tests: what the catch-up review found in the loader, as
// the owner decided it. A field written twice, a trigger at a moment its
// owner never reaches, a mended form two cards share or that isn't named
// after its card, and a text's 1 that only a left-out times allows are all
// refused
#include <string>   // std::string, for the JSON
#include "doctest/doctest.h"
#include "content/Load.h"

// A jab to start with, a rat to fight, and a deck of the jab
static const std::string JAB = R"(
  { "id": "jab", "name": "Jab", "kind": "attack", "rarity": "common",
    "cost": 1, "text": "Deal 1 damage.",
    "effects": [ { "do": "damage", "amount": 1 } ] })";

static const std::string RAT = R"(
  { "id": "rat", "name": "Rat", "health": 5,
    "moves": [ { "id": "bite", "name": "Bite", "kind": "attack",
                 "effects": [ { "do": "damage", "amount": 1 } ] } ],
    "pattern": [ "bite" ] })";

static const std::string DECK =
    R"({ "startingHealth": 30, "startingDeck": [ "jab" ] })";

// Loads these cards, enemies and finds, each the inside of its file's list
static content::Content loadWith(const std::string& cards,
                                 const std::string& enemies = RAT,
                                 const std::string& finds = "")
{
    return content::loadText(R"({ "cards": [ )" + cards + " ] }",
                             R"({ "enemies": [ )" + enemies + " ] }", DECK,
                             R"({ "finds": [ )" + finds + " ] }");
}

TEST_CASE("A field written twice is refused")
{
    CHECK(loadWith(JAB).problems.empty());
    CHECK_FALSE(loadWith(R"(
      { "id": "jab", "name": "Jab", "kind": "attack", "rarity": "common",
        "cost": 1, "cost": 2, "text": "Deal 1 damage.",
        "effects": [ { "do": "damage", "amount": 1 } ] })")
                    .problems.empty());
}

// Gear that gains 3 Guard at this moment
static std::string gearAt(const std::string& moment)
{
    return R"(
      { "id": "rig", "name": "Rig", "kind": "gear", "rarity": "common",
        "cost": 1, "text": "Gain 3 Guard.",
        "triggers": [ { "when": ")" + moment + R"(",
                        "effects": [ { "do": "guard", "amount": 3 } ] } ] })";
}

// A find that does this, as it does it, each time the run reaches a place
static std::string findDoing(const std::string& effect,
                             const std::string& text)
{
    return R"(
      { "id": "stone", "name": "Stone", "text": ")" + text + R"(",
        "triggers": [ { "when": "place_entered",
                        "effects": [ )" + effect + " ] } ] }";
}

TEST_CASE("A trigger at a moment its owner never reaches is refused")
{
    CHECK(loadWith(JAB + "," + gearAt("turn_start")).problems.empty());
    CHECK_FALSE(loadWith(JAB + "," + gearAt("fight_start")).problems.empty());
    CHECK_FALSE(
        loadWith(JAB + "," + gearAt("place_entered")).problems.empty());

    const std::string ratAt = R"(
      { "id": "rat", "name": "Rat", "health": 5,
        "moves": [ { "id": "bite", "name": "Bite", "kind": "attack",
                     "effects": [ { "do": "damage", "amount": 1 } ] } ],
        "pattern": [ "bite" ],
        "triggers": [ { "when": "MOMENT",
                        "effects": [ { "do": "guard", "amount": 2 } ] } ] })";
    std::string hurt = ratAt;
    hurt.replace(hurt.find("MOMENT"), 6, "hurt");
    std::string placed = ratAt;
    placed.replace(placed.find("MOMENT"), 6, "place_entered");
    CHECK(loadWith(JAB, hurt).problems.empty());
    CHECK_FALSE(loadWith(JAB, placed).problems.empty());

    CHECK(loadWith(JAB, RAT,
                   findDoing(R"({ "do": "heal", "amount": 2 })",
                             "Heal 2 at each place."))
              .problems.empty());
    CHECK_FALSE(loadWith(JAB, RAT,
                         findDoing(R"({ "do": "guard", "amount": 2 })",
                                   "Gain 2 Guard at each place."))
                    .problems.empty());
}

// The jab's mended form, by this id
static std::string mendedJab(const std::string& id)
{
    return R"(
      { "id": ")" + id + R"(", "name": "Jab Mended", "kind": "attack",
        "rarity": "mended", "cost": 1, "text": "Deal 2 damage.",
        "effects": [ { "do": "damage", "amount": 2 } ] })";
}

// A card with this id that names this mended form
static std::string mendable(const std::string& id, const std::string& form)
{
    return R"(
      { "id": ")" + id + R"(", "name": "Card", "kind": "attack",
        "rarity": "common", "cost": 1, "text": "Deal 1 damage.",
        "effects": [ { "do": "damage", "amount": 1 } ],
        "mended": ")" + form + R"(" })";
}

TEST_CASE("A mended form is named after its card, and no two cards share "
          "one")
{
    CHECK(loadWith(mendable("jab", "jab_mended") + "," +
                   mendedJab("jab_mended"))
              .problems.empty());
    CHECK_FALSE(loadWith(mendable("jab", "jab_plus") + "," +
                         mendedJab("jab_plus"))
                    .problems.empty());
    CHECK_FALSE(loadWith(mendable("jab", "jab_mended") + "," +
                         mendable("kick", "jab_mended") + "," +
                         mendedJab("jab_mended"))
                    .problems.empty());
}

// A card that deals this, with this text
static std::string dealing(const std::string& damage, const std::string& text)
{
    return R"(
      { "id": "jab", "name": "Jab", "kind": "attack", "rarity": "common",
        "cost": 1, "text": ")" + text + R"(",
        "effects": [ )" + damage + " ] }";
}

TEST_CASE("A damage effect's times counts in its text only above 1")
{
    CHECK(loadWith(dealing(R"({ "do": "damage", "amount": 2, "times": 3 })",
                           "Deal 2 damage 3 times."))
              .problems.empty());
    CHECK(loadWith(dealing(R"({ "do": "damage", "amount": 1 })",
                           "Deal 1 damage."))
              .problems.empty());
    CHECK_FALSE(loadWith(dealing(R"({ "do": "damage", "amount": 5 })",
                                 "Deal 5 damage. Gain 1 Light."))
                    .problems.empty());
}
