// Chapter 28's tests of the bot's three changed rules, as docs/BOT.md gives
// them, on Views made by hand with chapter28Catalog()'s made-up cards:
// ready, which now plays for the Light, for the Dark and for a draw; lean,
// which takes only Gear that acts as each turn starts; and camp, which
// mends a card that isn't a starting card.
#include <string>     // std::string, for card ids
#include <vector>     // std::vector, for hands, decks and legal Choices
#include "doctest/doctest.h"
#include "bot/Bot.h"
#include "rules/Card.h"
#include "rules/Choice.h"
#include "rules/Effect.h"
#include "rules/View.h"
#include "Chapter26Helpers.h"
#include "Chapter28Helpers.h"

using namespace rules;

namespace
{

// The made-up catalog of Chapter 28's bot tests
const Catalog& cards()
{
    static const Catalog catalog = chapter28Catalog();
    return catalog;
}

// What the bot plays in this fight, from the Choices it allows
Choice playsIn(const FightView& view)
{
    return bot::chooseInFight(view, legalIn(view, cards()), cards());
}

// An ogre that will guard, so nothing is coming
const Intention WAITS{MoveKind::Guard, 5};

// A fight against the waiting ogre with this hand, at this Light
FightView handAt(const std::vector<std::string>& hand, int light = 6)
{
    return atLight(fightWith(hand, {seen("ogre", 30, WAITS)}), light);
}

// The fight with a card left to draw
FightView withDraw(FightView view)
{
    view.drawPile = {Card{"swing", 9}};
    return view;
}

// What the bot does at a camp with this deck, given these Choices
Choice campsWith(const std::vector<std::string>& deck,
                 const std::vector<Choice>& legal)
{
    return bot::chooseInRun(runIn(RunPhase::Camp, deck), legal, cards());
}

}

TEST_CASE("ready, the lamp: at the Bright's edge or below, raise the Light")
{
    CHECK(playsIn(handAt({"swing", "oil"}, BRIGHT_LIGHT)) ==
          Choice::play(1, NO_TARGET));
    CHECK(playsIn(handAt({"swing", "oil"}, 2)) == Choice::play(1, NO_TARGET));
    CHECK(playsIn(handAt({"swing", "oil"}, BRIGHT_LIGHT + 1)) ==
          Choice::play(0, 0));
    CHECK(playsIn(handAt({"oil", "wick"}, 3)) == Choice::play(1, NO_TARGET));

    SUBCASE("But not with a card in the hand that's stronger in the Dark")
    {
        CHECK(playsIn(handAt({"swing", "oil", "night_blow"}, 2)) ==
              Choice::play(0, 0));
    }
    SUBCASE("After Gear, Might and Footing")
    {
        CHECK(playsIn(handAt({"oil", "rig"}, 2)) ==
              Choice::play(1, NO_TARGET));
    }
}

TEST_CASE("ready, the Dark: put the lamp out for a card stronger in the Dark")
{
    CHECK(playsIn(handAt({"swing", "snuff", "night_blow"})) ==
          Choice::play(1, NO_TARGET));
    CHECK(playsIn(handAt({"swing", "snuff"})) == Choice::play(0, 0));

    SUBCASE("Only when it can still pay for the card it darkens for")
    {
        FightView poor = handAt({"snuff", "night_blow"});
        poor.stamina = 1;
        CHECK(playsIn(poor) == Choice::play(0, NO_TARGET));
        poor.stamina = 0;
        CHECK(playsIn(poor) == Choice::endTurn());
        FightView dear = handAt({"lights", "night_blow"});
        dear.stamina = 1;
        CHECK(playsIn(dear) == Choice::endTurn());
    }
    SUBCASE("Not once it's dark already, when the Dark card hits instead")
    {
        CHECK(playsIn(handAt({"snuff", "night_blow"}, 0)) ==
              Choice::play(1, 0));
    }
    SUBCASE("The cheapest of the cards that put it out")
    {
        CHECK(playsIn(handAt({"night_blow", "lights", "douse"})) ==
              Choice::play(2, NO_TARGET));
    }
}

TEST_CASE("ready, a draw: draw first, while there's a card to draw")
{
    CHECK(playsIn(withDraw(handAt({"swing", "peek"}))) ==
          Choice::play(1, NO_TARGET));
    CHECK(playsIn(handAt({"swing", "peek"})) == Choice::play(0, 0));
    FightView discarded = handAt({"swing", "peek"});
    discarded.discardPile = {Card{"ward", 8}};
    CHECK(playsIn(discarded) == Choice::play(1, NO_TARGET));

    SUBCASE("Not when the only cards left to shuffle in draw too")
    {
        FightView drawers = handAt({"swing", "peek"});
        drawers.discardPile = {Card{"peek", 8}};
        CHECK(playsIn(drawers) == Choice::play(0, 0));
        drawers.discardPile.push_back(Card{"ward", 9});
        CHECK(playsIn(drawers) == Choice::play(1, NO_TARGET));
        drawers.discardPile = {Card{"peek", 8}};
        drawers.drawPile = {Card{"scout", 9}};
        CHECK(playsIn(drawers) == Choice::play(1, NO_TARGET));
    }
    SUBCASE("One that costs Stamina only while some is left after it")
    {
        FightView scouts = withDraw(handAt({"swing", "scout"}));
        CHECK(playsIn(scouts) == Choice::play(1, NO_TARGET));
        scouts.stamina = 1;
        CHECK(playsIn(scouts) == Choice::play(0, 0));
    }
    SUBCASE("Not one that lowers the Light, and after Gear and the lamp")
    {
        CHECK(playsIn(withDraw(handAt({"swing", "dim_peek"}))) ==
              Choice::play(0, 0));
        CHECK(playsIn(withDraw(handAt({"peek", "rig"}))) ==
              Choice::play(1, NO_TARGET));
        CHECK(playsIn(withDraw(handAt({"peek", "oil"}, 2))) ==
              Choice::play(1, NO_TARGET));
    }
    SUBCASE("Still after an enemy that can die now, and blocking")
    {
        const FightView dying = withDraw(
            fightWith({"peek", "swing"}, {seen("rat", 5, WAITS)}));
        CHECK(playsIn(dying) == Choice::play(1, 0));
        const FightView coming = withDraw(fightWith(
            {"peek", "ward"}, {seen("ogre", 30, attack(7, 2))}));
        CHECK(playsIn(coming) == Choice::play(1, NO_TARGET));
    }
}

TEST_CASE("lean: Gear only when it acts as each turn starts")
{
    RunView view = runIn(RunPhase::Reward, {"swing", "ward"});
    const std::vector<Choice> legal = {Choice::skipCards(), Choice::takeCard(0),
                                       Choice::takeCard(1),
                                       Choice::takeCard(2)};
    view.offer = {"jab", "rig", "ward"};
    CHECK(bot::chooseInRun(view, legal, cards()) == Choice::takeCard(1));
    view.offer = {"trumpet", "jab", "ward"};
    CHECK(bot::chooseInRun(view, legal, cards()) == Choice::takeCard(2));

    SUBCASE("Unless its leanings take it")
    {
        CHECK(bot::chooseInRun(view, legal, cards(),
                               bot::Leanings{{"trumpet"}, {}}) ==
              Choice::takeCard(0));
    }
}

TEST_CASE("camp: mend a card that isn't a starting card, the rarest, then "
          "the dearest")
{
    const std::vector<Choice> four = {Choice::rest(), Choice::mend(0),
                                      Choice::mend(1), Choice::mend(2),
                                      Choice::mend(3), Choice::trim()};
    CHECK(campsWith({"pick", "swing", "dear_blow", "rare_blow"}, four) ==
          Choice::mend(3));
    CHECK(campsWith({"pick", "swing", "dear_blow", "ward"}, four) ==
          Choice::mend(2));
    CHECK(campsWith({"pick", "swing", "ward", "pick"}, four) ==
          Choice::mend(1));

    SUBCASE("With only starting cards to mend, trim the lamp")
    {
        CHECK(campsWith({"pick", "pick"},
                        {Choice::rest(), Choice::mend(0), Choice::mend(1),
                         Choice::trim()}) == Choice::trim());
        CHECK(campsWith({"pick"}, {Choice::rest(), Choice::mend(0)}) ==
              Choice::mend(0));
    }
    SUBCASE("And still rest first when hurt")
    {
        RunView hurt = runIn(RunPhase::Camp, {"rare_blow"});
        hurt.health = 33;
        CHECK(bot::chooseInRun(hurt, {Choice::rest(), Choice::mend(0)},
                               cards()) == Choice::rest());
    }
}
