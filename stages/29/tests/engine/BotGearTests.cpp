// Our own tests of the bot taking Gear, the change to its lean rule the
// owner chose from Round 1 of the balance, docs/balance/round-1.md, as
// Chapter 28 narrowed it: a Gear card that acts as each turn starts is one
// it takes whenever it's offered, after any its leanings take, and never
// one its leanings never take, and other Gear only as its other rules
// would, with the real data.
#include <vector>    // std::vector, for the legal Choices
#include "doctest/doctest.h"
#include "bot/Bot.h"
#include "rules/RunView.h"
#include "../contracts/DataHelpers.h"

using namespace rules;

namespace
{

// A run's View in the Reward phase, with these cards offered, and a deck
// that's mostly Guard, so the suit rule would take the hardest attack
RunView rewardOf(const std::vector<std::string>& offer)
{
    RunView view;
    view.phase = RunPhase::Reward;
    view.health = 40;
    view.maxHealth = 50;
    view.lamp = 6;
    view.deck = {"pick_swing", "brace", "brace", "brace"};
    view.offer = offer;
    return view;
}

// The legal Choices of a reward of this many cards, in allowed()'s order
std::vector<Choice> rewardChoices(int cards)
{
    std::vector<Choice> legal = {Choice::skipCards()};
    for (int place = 0; place < cards; ++place)
    {
        legal.push_back(Choice::takeCard(place));
    }
    return legal;
}

}

TEST_CASE("The bot takes a Gear card that acts as each turn starts whenever "
          "one is offered, after any card it leans to, and never one it never "
          "takes")
{
    const Catalog& catalog = realData().catalog;
    const RunView reward = rewardOf({"heavy_hammer", "leather_apron",
                                     "rock_sack"});
    const std::vector<Choice> legal = rewardChoices(3);

    // Without leanings, the Rock Sack, which acts as each turn starts,
    // though the suit rule would take the Heavy Hammer, and not the Leather
    // Apron, which acts as each card is played
    CHECK(bot::chooseInRun(reward, legal, catalog) == Choice::takeCard(2));

    // A card its leanings take comes first, and one they never take is
    // never taken, Gear or not
    CHECK(bot::chooseInRun(reward, legal, catalog, {{"leather_apron"}, {}}) ==
          Choice::takeCard(1));
    CHECK(bot::chooseInRun(reward, legal, catalog, {{}, {"rock_sack"}}) !=
          Choice::takeCard(2));

    // At a trader, it buys the first Gear card it can that acts as each turn
    // starts, before a find
    RunView trader = reward;
    trader.phase = RunPhase::Trader;
    trader.offer.clear();
    trader.silver = 200;
    trader.stock.cards = {Ware{"heavy_hammer", 45}, Ware{"leather_apron", 70},
                          Ware{"rock_sack", 70}};
    trader.stock.finds = {Ware{"chalk_bag", 120}};
    const std::vector<Choice> wares = {Choice::moveOn(), Choice::buyCard(0),
                                       Choice::buyCard(1), Choice::buyCard(2),
                                       Choice::buyFind(0)};
    CHECK(bot::chooseInRun(trader, wares, catalog) == Choice::buyCard(2));
}

TEST_CASE("Gear with only perks, or triggers at other moments, is taken only "
          "as the bot's other rules would take it")
{
    // The deck is mostly Guard, so the suit rule takes the hardest attack
    const Catalog& catalog = realData().catalog;
    const RunView reward = rewardOf({"ear_trumpet", "padded_harness",
                                     "night_eyes", "heavy_hammer"});
    CHECK(bot::chooseInRun(reward, rewardChoices(4), catalog) ==
          Choice::takeCard(3));
}
