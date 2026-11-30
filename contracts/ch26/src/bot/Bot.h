// The bot: a player made of rules of thumb, which picks one of the Choices a
// fight or a run allows, from what the caver can see of it, as docs/BOT.md
// says. It sees the game only through the Views in rules/View.h, with the
// catalog, so it can't read what the lamp hides
#pragma once
#include <string>    // std::string, for the cards it leans to or from
#include <vector>    // std::vector, for the legal Choices
#include "rules/Catalog.h"
#include "rules/Choice.h"
#include "rules/View.h"

namespace bot
{

// What a batch asks of the bot beyond its own rules, for Chapter 27's
// judging of each card: a card it takes whenever it's offered, and a card
// it never takes. An empty id asks nothing
struct Leanings
{
    std::string alwaysTake;   // a card's id
    std::string neverTake;    // a card's id
};

// One of the legal Choices in a fight, as the caver sees the fight. legal
// holds only Choices the fight allows now, and isn't empty, and the catalog
// is the one the fight was made with. The bot keeps nothing from one Choice
// to the next and uses no clock and no chance, so the same View and the
// same legal Choices always give the same Choice
rules::Choice chooseInFight(const rules::FightView& fight,
                            const std::vector<rules::Choice>& legal,
                            const rules::Catalog& catalog);

// One of the legal Choices between a run's fights, as the caver sees the
// run: a passage, a card or none, a camp's rest, mending or trim, the
// trader's wares, or a discovery's option. legal holds only Choices the run
// allows now, and isn't empty, and the catalog is the one the run was made
// with. As chooseInFight() does, it gives the same Choice for the same
// View, legal Choices and leanings
rules::Choice chooseInRun(const rules::RunView& run,
                          const std::vector<rules::Choice>& legal,
                          const rules::Catalog& catalog,
                          const Leanings& leanings = {});

}
