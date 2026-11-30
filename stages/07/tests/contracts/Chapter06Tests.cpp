// Chapter 6's tests: Pick Swing and Brace, and everything a card needs:
// Stamina, Guard, the hand and the piles, targets, and winning the fight.
// The tests across turns are in Chapter06TurnTests.cpp
#include <cstddef>   // std::size_t, for counting
#include <string>    // std::string, for ids and describe()
#include <utility>   // std::swap, to change the order of things
#include <vector>    // std::vector, for decks, piles and events
#include "doctest/doctest.h"
#include "TestHelpers.h"

using namespace rules;

TEST_CASE("The starting catalog has Pick Swing and Brace")
{
    const Catalog catalog = starterCatalog();

    const CardDef* swing = catalog.findCard("pick_swing");
    REQUIRE(swing != nullptr);
    CHECK(swing->id == "pick_swing");
    CHECK(swing->name == "Pick Swing");
    CHECK(swing->text == "Deal 5 damage");
    CHECK(swing->kind == CardKind::Attack);
    CHECK(swing->rarity == Rarity::Starter);
    CHECK(swing->cost == 1);
    REQUIRE(swing->effects.size() == 1);
    CHECK(swing->effects[0].kind == EffectKind::Damage);
    CHECK(swing->effects[0].amount == 5);
    CHECK(swing->effects[0].times == 1);
    CHECK(swing->effects[0].target == Target::Chosen);

    const CardDef* brace = catalog.findCard("brace");
    REQUIRE(brace != nullptr);
    CHECK(brace->id == "brace");
    CHECK(brace->name == "Brace");
    CHECK(brace->text == "Gain 4 Guard");
    CHECK(brace->kind == CardKind::Skill);
    CHECK(brace->rarity == Rarity::Starter);
    CHECK(brace->cost == 1);
    REQUIRE(brace->effects.size() == 1);
    CHECK(brace->effects[0].kind == EffectKind::Guard);
    CHECK(brace->effects[0].amount == 4);
    CHECK(brace->effects[0].times == 1);
    CHECK(brace->effects[0].target == Target::Self);

    // The cards and the enemies are kept apart
    CHECK(catalog.findCard("no_such_card") == nullptr);
    CHECK(catalog.findCard("pale_crawler") == nullptr);
    CHECK(catalog.findEnemy("pick_swing") == nullptr);
}

TEST_CASE("needsTarget() is true when an effect aims at the chosen enemy")
{
    const Catalog catalog = testCatalog();
    CHECK(needsTarget(catalog.cards.at("pick_swing")));
    CHECK_FALSE(needsTarget(catalog.cards.at("brace")));

    // It goes by the effects, not by the card's kind, so Shield Enemy, a
    // Skill, needs one, and an Attack with no effects doesn't
    CHECK(needsTarget(catalog.cards.at("shield_enemy")));
    CardDef aimless;
    aimless.kind = CardKind::Attack;
    CHECK_FALSE(needsTarget(aimless));

    CardDef both;
    both.kind = CardKind::Skill;
    both.effects = {Effect{EffectKind::Guard, 4, 1, Target::Self},
                    Effect{EffectKind::Damage, 2, 1, Target::Chosen}};
    CHECK(needsTarget(both));
}

TEST_CASE("checkSetup() names a card the catalog doesn't have")
{
    const Catalog catalog = testCatalog();
    CHECK(checkSetup(catalog, setupWith(mixedDeck(),{"dummy"})).empty());

    const FightSetup unknown =
        setupWith({"pick_swing", "no_such_card"}, {"dummy"});
    CHECK_FALSE(checkSetup(catalog, unknown).empty());

    // An enemy isn't a card, and a card isn't an enemy
    CHECK_FALSE(checkSetup(catalog, setupWith({"dummy"}, {"dummy"})).empty());
    CHECK_FALSE(checkSetup(catalog, setupWith({}, {"brace"})).empty());
}

TEST_CASE("The first turn gives 3 Stamina and draws the deck's first 5 cards")
{
    CHECK(STAMINA_PER_TURN == 3);
    CHECK(HAND_SIZE == 5);

    const Catalog catalog = testCatalog();
    Fight fight(catalog, setupWith(mixedDeck(),{"dummy"}));
    const FightState& state = fight.state();
    CHECK(state.stamina == 3);
    CHECK(state.guard == 0);
    REQUIRE(state.enemies.size() == 1);
    CHECK(state.enemies[0].guard == 0);

    // The deck is drawn in its order, and each card's number is its place
    const std::vector<Card> hand = {{"pick_swing", 0}, {"brace", 1},
                                    {"pick_swing", 2}, {"brace", 3},
                                    {"pick_swing", 4}};
    const std::vector<Card> drawPile = {{"brace", 5}, {"brace", 6},
                                        {"pick_swing", 7}, {"pick_swing", 8},
                                        {"brace", 9}, {"pick_swing", 10},
                                        {"brace", 11}};
    CHECK(state.hand == hand);
    CHECK(state.drawPile == drawPile);
    CHECK(state.discardPile.empty());

    // After the turn starts, the Stamina comes and the cards are drawn
    const std::vector<Event> turn =
        splitAt(fight.events(), EventKind::TurnStarted).second;
    CHECK(amountsOf(turn, EventKind::StaminaChanged) == std::vector<int>{3});
    CHECK(cardsOf(turn, EventKind::Drew) == hand);

    // A deck smaller than a hand is drawn whole, and with the discard pile
    // empty too, the drawing stops there
    Fight small(catalog, setupWith({"brace", "pick_swing"}, {"dummy"}));
    CHECK(idsOf(small.state().hand) ==
          std::vector<std::string>{"brace", "pick_swing"});
    CHECK(small.state().drawPile.empty());
    CHECK(lastEvent(small, EventKind::DrawPileRefilled) == nullptr);
}

TEST_CASE("Pick Swing costs 1 Stamina and deals 5 damage to the chosen enemy")
{
    const Catalog catalog = testCatalog();
    Fight fight(catalog, setupWith(mixedDeck(),{"dummy", "dummy"}));

    const std::vector<Event> events = choose(fight, Choice::play(0, 1));
    const FightState& state = fight.state();
    CHECK(state.stamina == 2);
    CHECK(state.enemies[0].health == 20);
    CHECK(state.enemies[1].health == 15);
    CHECK(state.discardPile == std::vector<Card>{{"pick_swing", 0}});

    REQUIRE(kindsOf(events) ==
            std::vector<EventKind>{EventKind::Played,
                                   EventKind::StaminaChanged,
                                   EventKind::Damaged, EventKind::Discarded});
    CHECK(events[0].card == Card{"pick_swing", 0});
    CHECK(events[0].who == 1);
    CHECK(events[1].amount == -1);
    CHECK(events[2].who == 1);
    CHECK(events[2].amount == 5);
    CHECK(events[2].blocked == 0);
    CHECK(events[3].card == Card{"pick_swing", 0});
}

TEST_CASE("Brace costs 1 Stamina and gives 4 Guard, which adds up")
{
    const Catalog catalog = testCatalog();
    Fight fight(catalog, setupWith(mixedDeck(),{"dummy"}));

    const std::vector<Event> events = choose(fight, Choice::play(1, NO_TARGET));
    CHECK(fight.state().stamina == 2);
    CHECK(fight.state().guard == 4);
    REQUIRE(kindsOf(events) ==
            std::vector<EventKind>{EventKind::Played,
                                   EventKind::StaminaChanged,
                                   EventKind::GuardGained,
                                   EventKind::Discarded});
    CHECK(events[0].card == Card{"brace", 1});
    CHECK(events[0].who == HERO);
    CHECK(events[1].amount == -1);
    CHECK(events[2].who == HERO);
    CHECK(events[2].amount == 4);
    CHECK(events[3].card == Card{"brace", 1});

    // The cards after it moved up a place, so the other Brace is at place 2
    const std::vector<Card> hand = {{"pick_swing", 0}, {"pick_swing", 2},
                                    {"brace", 3}, {"pick_swing", 4}};
    CHECK(fight.state().hand == hand);
    REQUIRE(fight.apply(Choice::play(2, NO_TARGET)));
    CHECK(fight.state().stamina == 1);
    CHECK(fight.state().guard == 8);
    CHECK(fight.state().discardPile ==
          std::vector<Card>{{"brace", 1}, {"brace", 3}});
}

TEST_CASE("A card can't cost more Stamina than is left")
{
    const Catalog catalog = testCatalog();
    Fight fight(catalog, setupWith({"heavy_hit", "pick_swing", "heavy_hit",
                                    "shield_enemy", "pick_swing"},
                                   {"dummy"}));

    // Heavy Hit costs 2 of the 3
    const std::vector<Event> heavy = choose(fight, Choice::play(0, 0));
    CHECK(amountsOf(heavy, EventKind::StaminaChanged) == std::vector<int>{-2});
    CHECK(fight.state().stamina == 1);
    CHECK(fight.state().enemies[0].health == 11);

    // The other Heavy Hit costs more than the 1 left, and Pick Swing doesn't
    CHECK(refuses(fight, Choice::play(1, 0)));
    REQUIRE(fight.apply(Choice::play(0, 0)));
    CHECK(fight.state().stamina == 0);

    // With none left, Pick Swing is refused, but Shield Enemy costs nothing
    CHECK(refuses(fight, Choice::play(2, 0)));
    const std::vector<Event> shield = choose(fight, Choice::play(1, 0));
    CHECK(amountsOf(shield, EventKind::StaminaChanged).empty());
    CHECK(fight.state().stamina == 0);
    CHECK(fight.state().enemies[0].guard == 6);
}

TEST_CASE("A card takes an enemy as its target only if it needs one")
{
    const Catalog catalog = testCatalog();
    Fight fight(catalog, setupWith(mixedDeck(),{"dummy", "dummy"}));

    // The hand is Pick Swing, Brace, Pick Swing, Brace and Pick Swing
    CHECK(refuses(fight, Choice::play(0, NO_TARGET)));
    CHECK(refuses(fight, Choice::play(0, 2)));
    CHECK(refuses(fight, Choice::play(0, -2)));
    CHECK(refuses(fight, Choice::play(1, 0)));
    CHECK(fight.canApply(Choice::play(0, 1)));
    CHECK(fight.canApply(Choice::play(1, NO_TARGET)));

    // and the card must be in the hand
    CHECK(refuses(fight, Choice::play(5, 0)));
    CHECK(refuses(fight, Choice::play(-1, 0)));
}

TEST_CASE("Guard is taken before health")
{
    const Catalog catalog = testCatalog();
    Fight fight(catalog, setupWith({"shield_enemy", "pick_swing",
                                    "pick_swing"},
                                   {"dummy"}));
    REQUIRE(fight.apply(Choice::play(0, 0)));
    const Event* gained = lastEvent(fight, EventKind::GuardGained);
    REQUIRE(gained != nullptr);
    CHECK(gained->who == 0);
    CHECK(gained->amount == 6);

    // The dummy's 6 Guard takes the whole of a 5-damage hit
    REQUIRE(fight.apply(Choice::play(0, 0)));
    const Event* hit = lastEvent(fight, EventKind::Damaged);
    REQUIRE(hit != nullptr);
    CHECK(hit->who == 0);
    CHECK(hit->amount == 0);
    CHECK(hit->blocked == 5);
    CHECK(fight.state().enemies[0].guard == 1);
    CHECK(fight.state().enemies[0].health == 20);

    // and the 1 that's left takes 1 of the next, which leaves 4 for health
    REQUIRE(fight.apply(Choice::play(0, 0)));
    hit = lastEvent(fight, EventKind::Damaged);
    REQUIRE(hit != nullptr);
    CHECK(hit->amount == 4);
    CHECK(hit->blocked == 1);
    CHECK(fight.state().enemies[0].guard == 0);
    CHECK(fight.state().enemies[0].health == 16);
}

TEST_CASE("A hit never takes health below 0, and the dead keep their place")
{
    const Catalog catalog = testCatalog();
    Fight fight(catalog, setupWith(copies("pick_swing", 5), {"husk", "dummy"}));

    // The husk has 3 health, so a 5-damage hit takes 3, and it dies
    const std::vector<Event> events = choose(fight, Choice::play(0, 0));
    REQUIRE(kindsOf(events) ==
            std::vector<EventKind>{EventKind::Played,
                                   EventKind::StaminaChanged,
                                   EventKind::Damaged, EventKind::Died,
                                   EventKind::Discarded});
    CHECK(events[2].who == 0);
    CHECK(events[2].amount == 3);
    CHECK(events[3].who == 0);
    REQUIRE(fight.state().enemies.size() == 2);
    CHECK(fight.state().enemies[0].health == 0);
    CHECK(fight.state().enemies[1].id == "dummy");
    CHECK_FALSE(fight.state().over);

    // It can't be chosen now, but the dummy beside it still can
    CHECK(refuses(fight, Choice::play(0, 0)));
    REQUIRE(fight.apply(Choice::play(0, 1)));
    CHECK(fight.state().enemies[1].health == 15);
}

TEST_CASE("A card with two hits makes two, unless the first one kills")
{
    const Catalog catalog = testCatalog();
    Fight twice(catalog, setupWith({"double_hit"}, {"dummy"}));
    const std::vector<Event> hits = choose(twice, Choice::play(0, 0));
    CHECK(amountsOf(hits, EventKind::Damaged) == std::vector<int>{3, 3});
    CHECK(twice.state().enemies[0].health == 14);

    // The first hit kills the husk, so the second is lost, and lands on no
    // one else
    Fight once(catalog, setupWith({"double_hit"}, {"husk", "dummy"}));
    const std::vector<Event> kill = choose(once, Choice::play(0, 0));
    CHECK(kindsOf(kill) ==
          std::vector<EventKind>{EventKind::Played, EventKind::StaminaChanged,
                                 EventKind::Damaged, EventKind::Died,
                                 EventKind::Discarded});
    CHECK(once.state().enemies[0].health == 0);
    CHECK(once.state().enemies[1].health == 20);
}

TEST_CASE("The fight is won when the last enemy dies, and then it's over")
{
    const Catalog catalog = testCatalog();
    Fight fight(catalog, setupWith({"pick_swing", "pick_swing", "brace"},
                                   {"husk", "husk"}));

    // One husk dead isn't a win
    REQUIRE(fight.apply(Choice::play(0, 0)));
    CHECK_FALSE(fight.state().over);
    CHECK(lastEvent(fight, EventKind::FightWon) == nullptr);

    // Both is, and FightWon comes last, after the card is discarded
    const std::vector<Event> events = choose(fight, Choice::play(0, 1));
    CHECK(kindsOf(events) ==
          std::vector<EventKind>{EventKind::Played, EventKind::StaminaChanged,
                                 EventKind::Damaged, EventKind::Died,
                                 EventKind::Discarded, EventKind::FightWon});
    CHECK(fight.state().over);
    CHECK(fight.state().won);
    CHECK(idsOf(fight.state().discardPile) ==
          std::vector<std::string>{"pick_swing", "pick_swing"});

    // Then nothing is allowed, not even a Brace the Stamina would pay for
    CHECK(refuses(fight, Choice::play(0, NO_TARGET)));
    CHECK(refuses(fight, Choice::endTurn()));
}

TEST_CASE("describe() tells apart states that differ in anything")
{
    const Catalog catalog = testCatalog();
    Fight fight(catalog, setupWith(mixedDeck(),{"dummy", "dummy"}));
    REQUIRE(fight.apply(Choice::play(0, 1)));   // so every pile has a card
    const FightState state = fight.state();
    REQUIRE(state.enemies.size() == 2);
    REQUIRE(state.drawPile.size() == 7);
    REQUIRE(state.hand.size() == 4);
    REQUIRE(state.discardPile.size() == 1);
    const std::string text = state.describe();
    CHECK(fight.state().describe() == text);   // a copy reads the same

    // Each of these differs from the fight in one thing
    std::vector<FightState> changed(22, state);
    changed[0].health -= 1;
    changed[1].maxHealth += 1;
    changed[2].guard += 1;
    changed[3].stamina += 1;
    changed[4].turn += 1;
    changed[5].over = true;
    changed[6].won = true;
    changed[7].enemies[1].id = "husk";
    changed[8].enemies[1].health -= 1;
    changed[9].enemies[1].maxHealth += 1;
    changed[10].enemies[1].guard += 1;
    std::swap(changed[11].enemies[0], changed[11].enemies[1]);
    changed[12].drawPile[0].id = "pick_swing";
    changed[13].drawPile[0].number += 100;
    std::swap(changed[14].drawPile[0], changed[14].drawPile[1]);
    changed[15].hand[0].id = "pick_swing";
    std::swap(changed[16].hand[0], changed[16].hand[1]);
    changed[17].hand.pop_back();
    changed[18].discardPile[0].number += 100;
    changed[19].discardPile.push_back(changed[19].hand.back());
    changed[19].hand.pop_back();
    changed[20].hand.push_back(changed[20].drawPile.front());
    changed[20].drawPile.erase(changed[20].drawPile.begin());
    changed[21].discardPile.clear();
    for (std::size_t i = 0; i < changed.size(); ++i)
    {
        CAPTURE(i);
        CHECK(changed[i].describe() != text);
    }
}
