// Chapter 12's tests of taking a card back, which John asked for after his
// second playtest. A card played this turn comes back, unless playing it
// showed the player something they couldn't see before
#include <cstdint>   // std::uint64_t, for a fight's hash
#include <vector>    // std::vector, for the hand
#include "doctest/doctest.h"
#include "TestHelpers.h"

using namespace rules;

// The starting catalog, plus three free cards: one that hits a random
// enemy, one that raises the Light and one that puts the lamp out
static Catalog undoCatalog()
{
    Catalog catalog = testCatalog();
    auto addFree = [&](const char* id, Effect effect)
    {
        catalog.cards[id] = {.id = id, .name = id, .kind = CardKind::Skill,
                             .cost = 0, .effects = {effect}};
    };
    addFree("pebble", {.kind = EffectKind::Damage, .amount = 1,
                       .target = Target::RandomEnemy});
    addFree("oil", {.kind = EffectKind::ChangeLight, .amount = 1,
                    .target = Target::Self});
    addFree("snuff", {.kind = EffectKind::SetLight, .amount = 0,
                      .target = Target::Self});
    return catalog;
}

TEST_CASE("A card taken back leaves the fight as if it was never played")
{
    Catalog catalog = undoCatalog();
    FightSetup setup = setupWith(copies("brace", 10));
    Fight untouched(catalog, setup);
    Fight fight(catalog, setup);
    CHECK(fight.canTakeBack() == TakeBack::NothingThisTurn);
    REQUIRE(fight.apply(Choice::play(0)));
    CHECK(fight.state().guard == 4);
    CHECK(fight.canTakeBack() == TakeBack::Yes);

    REQUIRE(fight.takeBack());
    CHECK(fight.hash() == untouched.hash());
    CHECK(fight.choices().empty());
    CHECK(fight.events().size() == untouched.events().size());
    CHECK(fight.canTakeBack() == TakeBack::NothingThisTurn);
    CHECK_FALSE(fight.takeBack());
}

TEST_CASE("Cards come back one at a time, the latest first")
{
    Catalog catalog = undoCatalog();
    FightSetup setup = setupWith(copies("brace", 10));
    Fight once(catalog, setup);
    REQUIRE(once.apply(Choice::play(0)));

    Fight fight(catalog, setup);
    REQUIRE(fight.apply(Choice::play(0)));
    REQUIRE(fight.apply(Choice::play(0)));
    REQUIRE(fight.takeBack());
    CHECK(fight.hash() == once.hash());
    REQUIRE(fight.takeBack());
    CHECK(fight.choices().empty());
}

TEST_CASE("A shuffled fight comes back to the same shuffle")
{
    Catalog catalog = undoCatalog();
    Fight untouched(catalog, firstFight());
    Fight fight(catalog, firstFight());
    const std::vector<Card>& hand = fight.state().hand;
    int place = 0;
    while (hand[place].id == "trim_the_wick")
    {
        ++place;
    }
    int target = hand[place].id == "pick_swing" ? 0 : NO_TARGET;
    REQUIRE(fight.apply(Choice::play(place, target)));
    REQUIRE(fight.takeBack());
    CHECK(fight.hash() == untouched.hash());
}

TEST_CASE("A card that drew can't be taken back, nor any card before it")
{
    Catalog catalog = undoCatalog();
    Fight fight(catalog, setupWith({"brace", "trim_the_wick", "brace",
                                    "brace", "brace", "brace", "brace"}));
    REQUIRE(fight.apply(Choice::play(0)));
    REQUIRE(fight.apply(Choice::play(0)));
    CHECK(fight.canTakeBack() == TakeBack::DrewACard);
    std::uint64_t afterDrawing = fight.hash();
    CHECK_FALSE(fight.takeBack());
    CHECK(fight.hash() == afterDrawing);

    REQUIRE(fight.apply(Choice::play(0)));
    CHECK(fight.canTakeBack() == TakeBack::Yes);
    REQUIRE(fight.takeBack());
    CHECK(fight.hash() == afterDrawing);
    CHECK(fight.canTakeBack() == TakeBack::DrewACard);
}

TEST_CASE("A card that used chance can't be taken back")
{
    Catalog catalog = undoCatalog();
    Fight fight(catalog, setupWith(copies("pebble", 10), {"dummy", "dummy"}));
    REQUIRE(fight.apply(Choice::play(0)));
    CHECK(fight.canTakeBack() == TakeBack::UsedChance);
    CHECK_FALSE(fight.takeBack());
}

TEST_CASE("A card that raised the Light stays, and one that lowered it can go")
{
    Catalog catalog = undoCatalog();
    Fight fight(catalog, setupWith({"oil", "snuff", "brace", "brace",
                                    "brace", "brace"}));
    REQUIRE(fight.apply(Choice::play(0)));
    CHECK(fight.state().light == 7);
    CHECK(fight.canTakeBack() == TakeBack::RaisedLight);

    REQUIRE(fight.apply(Choice::play(0)));
    CHECK(fight.state().light == 0);
    CHECK(fight.canTakeBack() == TakeBack::Yes);
    REQUIRE(fight.takeBack());
    CHECK(fight.state().light == 7);
}

TEST_CASE("Ending a turn can't be taken back, nor any card before it")
{
    Catalog catalog = undoCatalog();
    Fight fight(catalog, setupWith(copies("brace", 10)));
    REQUIRE(fight.apply(Choice::play(0)));
    REQUIRE(fight.apply(Choice::endTurn()));
    CHECK(fight.canTakeBack() == TakeBack::NothingThisTurn);
    CHECK_FALSE(fight.takeBack());
    CHECK(fight.choices().size() == 2);
}

TEST_CASE("Nothing can be taken back once the fight is won")
{
    Catalog catalog = undoCatalog();
    Fight fight(catalog, setupWith(copies("pick_swing", 10)));
    for (int swing = 0; swing < 3; ++swing)
    {
        REQUIRE(fight.apply(Choice::play(0, 0)));
    }
    REQUIRE(fight.apply(Choice::endTurn()));
    REQUIRE(fight.apply(Choice::play(0, 0)));
    REQUIRE(fight.state().won);
    CHECK(fight.canTakeBack() == TakeBack::FightOver);
    CHECK_FALSE(fight.takeBack());
}
