// Our own tests of the bot taking Gear, the change to its lean rule the
// owner chose from Round 1 of the balance, docs/balance/round-1.md: every
// Gear card is one it takes whenever it's offered, after any its leanings
// take, and never one its leanings never take, with the real data.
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

TEST_CASE("The bot takes a Gear card whenever one is offered, after any card "
          "it leans to, and never one it never takes")
{
    const Catalog& catalog = realData().catalog;
    const RunView reward = rewardOf({"heavy_hammer", "leather_apron",
                                     "sledgehammer"});
    const std::vector<Choice> legal = rewardChoices(3);

    // Without leanings, the Leather Apron, though the suit rule would take
    // the Sledgehammer
    CHECK(bot::chooseInRun(reward, legal, catalog) == Choice::takeCard(1));

    // A card its leanings take comes first, and one they never take is
    // never taken, Gear or not
    CHECK(bot::chooseInRun(reward, legal, catalog, {{"sledgehammer"}, {}}) ==
          Choice::takeCard(2));
    CHECK(bot::chooseInRun(reward, legal, catalog, {{}, {"leather_apron"}}) !=
          Choice::takeCard(1));

    // At a trader, it buys the first Gear card it can, before a find
    RunView trader = reward;
    trader.phase = RunPhase::Trader;
    trader.offer.clear();
    trader.silver = 200;
    trader.stock.cards = {Ware{"heavy_hammer", 45}, Ware{"rock_sack", 70}};
    trader.stock.finds = {Ware{"chalk_bag", 120}};
    const std::vector<Choice> wares = {Choice::moveOn(), Choice::buyCard(0),
                                       Choice::buyCard(1), Choice::buyFind(0)};
    CHECK(bot::chooseInRun(trader, wares, catalog) == Choice::buyCard(1));
}
