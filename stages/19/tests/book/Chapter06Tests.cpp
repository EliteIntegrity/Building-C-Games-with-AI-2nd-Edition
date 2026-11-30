// Chapter 6's tests: the first two cards, Stamina, targets and turns
#include "doctest/doctest.h"
#include "TestHelpers.h"

using namespace rules;

TEST_CASE("The starting cards are the ones in the design")
{
    Catalog catalog = starterCatalog();

    const CardDef* pick = catalog.findCard("pick_swing");
    REQUIRE(pick != nullptr);
    CHECK(pick->kind == CardKind::Attack);
    CHECK(pick->cost == 1);
    REQUIRE(pick->effects.size() == 1);
    CHECK(pick->effects[0].kind == EffectKind::Damage);
    CHECK(pick->effects[0].amount == 5);
    CHECK(pick->effects[0].target == Target::Chosen);

    const CardDef* brace = catalog.findCard("brace");
    REQUIRE(brace != nullptr);
    CHECK(brace->kind == CardKind::Skill);
    CHECK(brace->cost == 1);
    REQUIRE(brace->effects.size() == 1);
    CHECK(brace->effects[0].kind == EffectKind::Guard);
    CHECK(brace->effects[0].amount == 4);
    CHECK(brace->effects[0].target == Target::Self);
}

TEST_CASE("checkSetup() says what's wrong with a setup")
{
    Catalog catalog = testCatalog();
    CHECK(checkSetup(catalog, setupWith(copies("brace", 5))).empty());
    CHECK_FALSE(checkSetup(catalog, setupWith({"no_such_card"})).empty());
    CHECK_FALSE(checkSetup(catalog, setupWith({"brace"}, {})).empty());
    CHECK_FALSE(
        checkSetup(catalog, setupWith({"brace"}, {"no_such_enemy"})).empty());
}

TEST_CASE("Pick Swing deals 5 damage for 1 Stamina")
{
    Catalog catalog = testCatalog();
    Fight fight(catalog, setupWith(copies("pick_swing", 5)));

    REQUIRE(fight.apply(Choice::play(0, 0)));
    CHECK(fight.state().enemies[0].health == 15);
    CHECK(fight.state().stamina == 2);
    CHECK(fight.state().hand.size() == 4);
    CHECK(fight.state().discardPile.size() == 1);
}

TEST_CASE("Brace gives 4 Guard for 1 Stamina")
{
    Catalog catalog = testCatalog();
    Fight fight(catalog, setupWith(copies("brace", 5)));

    REQUIRE(fight.apply(Choice::play(0, NO_TARGET)));
    CHECK(fight.state().guard == 4);
    CHECK(fight.state().stamina == 2);
}

TEST_CASE("A card can't be played without enough Stamina")
{
    Catalog catalog = testCatalog();
    Fight fight(catalog, setupWith(copies("pick_swing", 5)));

    REQUIRE(fight.apply(Choice::play(0, 0)));
    REQUIRE(fight.apply(Choice::play(0, 0)));
    REQUIRE(fight.apply(Choice::play(0, 0)));
    CHECK(fight.state().stamina == 0);
    CHECK_FALSE(fight.canApply(Choice::play(0, 0)));
    CHECK_FALSE(fight.apply(Choice::play(0, 0)));
    CHECK(fight.state().enemies[0].health == 5);
    CHECK(fight.state().hand.size() == 2);
}

TEST_CASE("A refused choice changes nothing")
{
    Catalog catalog = testCatalog();
    Fight fight(catalog, setupWith(copies("pick_swing", 5)));
    std::string before = fight.state().describe();

    // an attack needs a target
    CHECK_FALSE(fight.apply(Choice::play(0, NO_TARGET)));
    CHECK_FALSE(fight.apply(Choice::play(7, 0)));   // there's no eighth card
    CHECK(fight.state().describe() == before);
}

TEST_CASE("An attack needs an enemy, and a skill takes no target")
{
    Catalog catalog = testCatalog();
    std::vector<std::string> deck = {"pick_swing", "brace", "pick_swing",
                                     "brace", "pick_swing"};
    Fight fight(catalog, setupWith(deck));

    CHECK_FALSE(fight.canApply(Choice::play(0, NO_TARGET)));
    CHECK_FALSE(fight.canApply(Choice::play(0, 1)));   // only enemy 0 exists
    CHECK(fight.canApply(Choice::play(0, 0)));
    CHECK_FALSE(fight.canApply(Choice::play(1, 0)));
    CHECK(fight.canApply(Choice::play(1, NO_TARGET)));
}

TEST_CASE("A dead enemy can't be targeted")
{
    Catalog catalog = testCatalog();
    Fight fight(catalog,
                setupWith(copies("pick_swing", 10), {"dummy", "dummy"}));

    for (int i = 0; i < 3; ++i)
    {
        REQUIRE(fight.apply(Choice::play(0, 0)));
    }
    REQUIRE(fight.apply(Choice::endTurn()));
    REQUIRE(fight.apply(Choice::play(0, 0)));
    CHECK(fight.state().enemies[0].health == 0);
    CHECK_FALSE(fight.state().over);
    CHECK_FALSE(fight.canApply(Choice::play(0, 0)));
    CHECK(fight.canApply(Choice::play(0, 1)));
}

TEST_CASE("Guard runs out at the start of the next turn")
{
    Catalog catalog = testCatalog();
    Fight fight(catalog, setupWith(copies("brace", 10)));

    REQUIRE(fight.apply(Choice::play(0, NO_TARGET)));
    REQUIRE(fight.apply(Choice::endTurn()));
    CHECK(fight.state().guard == 0);
    const Event* lost = lastEvent(fight, EventKind::GuardLost);
    REQUIRE(lost != nullptr);
    CHECK(lost->who == HERO);
    CHECK(lost->amount == 4);
}

TEST_CASE("Each turn starts with 3 Stamina and 5 cards drawn")
{
    Catalog catalog = testCatalog();
    std::vector<std::string> deck = copies("pick_swing", 5);
    for (const std::string& id : copies("brace", 5))
    {
        deck.push_back(id);
    }
    Fight fight(catalog, setupWith(deck));
    CHECK(idsOf(fight.state().hand) == copies("pick_swing", 5));

    REQUIRE(fight.apply(Choice::play(0, 0)));
    REQUIRE(fight.apply(Choice::play(0, 0)));
    CHECK(fight.state().stamina == 1);

    REQUIRE(fight.apply(Choice::endTurn()));
    CHECK(fight.state().turn == 2);
    CHECK(fight.state().stamina == 3);
    CHECK(idsOf(fight.state().hand) == copies("brace", 5));
    CHECK(fight.state().discardPile.size() == 5);
    CHECK(fight.state().drawPile.empty());
}

TEST_CASE("Killing the last enemy wins the fight, and ends it")
{
    Catalog catalog = testCatalog();
    Fight fight(catalog, setupWith(copies("pick_swing", 10)));

    for (int i = 0; i < 3; ++i)
    {
        REQUIRE(fight.apply(Choice::play(0, 0)));
    }
    REQUIRE(fight.apply(Choice::endTurn()));
    REQUIRE(fight.apply(Choice::play(0, 0)));

    CHECK(fight.state().over);
    CHECK(fight.state().won);
    const Event* died = lastEvent(fight, EventKind::Died);
    REQUIRE(died != nullptr);
    CHECK(died->who == 0);
    CHECK(lastEvent(fight, EventKind::FightWon) != nullptr);
    CHECK_FALSE(fight.canApply(Choice::endTurn()));
}

TEST_CASE("A play is logged as events, in order")
{
    Catalog catalog = testCatalog();
    Fight fight(catalog, setupWith(copies("pick_swing", 5)));
    std::size_t before = fight.events().size();

    REQUIRE(fight.apply(Choice::play(0, 0)));
    const std::vector<Event>& events = fight.events();
    REQUIRE(events.size() == before + 4);
    CHECK(events[before].kind == EventKind::Played);
    CHECK(events[before].card.id == "pick_swing");
    CHECK(events[before + 1].kind == EventKind::StaminaChanged);
    CHECK(events[before + 1].amount == -1);   // the change, not the Stamina now
    CHECK(events[before + 2].kind == EventKind::Damaged);
    CHECK(events[before + 2].who == 0);
    CHECK(events[before + 2].amount == 5);
    CHECK(events[before + 2].blocked == 0);
    CHECK(events[before + 3].kind == EventKind::Discarded);
    CHECK(events[before + 3].card.id == "pick_swing");
}
