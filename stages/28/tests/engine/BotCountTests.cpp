// Our own tests of how the bot counts, from Chapter 26, beside the
// contract's in contracts/Chapter26Tests.cpp, where docs/BOT.md left the
// builder a choice: in the Dark, an enemy's strongest attack is the move
// that deals the most with the Dark's extra damage on each of its own hits.
#include <vector>    // std::vector, for hands and enemies
#include "doctest/doctest.h"
#include "../contracts/Chapter26Helpers.h"

using namespace rules;

namespace
{

// chapter26Catalog() with an eel, of 20 health, whose Snap deals 10 once
// and whose Thrash deals 3 three times
Catalog eelCatalog()
{
    Catalog catalog = chapter26Catalog();
    EnemyDef eel;
    eel.id = "eel";
    eel.name = "eel";
    eel.health = 20;
    eel.moves = {
        MoveDef{"snap", "snap", MoveKind::Attack,
                {Effect{EffectKind::Damage, 10, 1, Target::Hero}}},
        MoveDef{"thrash", "thrash", MoveKind::Attack,
                {Effect{EffectKind::Damage, 3, 3, Target::Hero}}},
    };
    eel.pattern = {"snap", "thrash"};
    catalog.enemies[eel.id] = eel;
    return catalog;
}

}

TEST_CASE("In the Dark, the strongest attack is the move that deals the most "
          "with the Dark's extra on each of its own hits")
{
    // Snap deals 10, and 12 in the Dark; Thrash deals 9, and 15 in the
    // Dark, with 2 more on each of its three hits. So the strongest attack
    // in the Dark is 15, not Snap's 12
    const Catalog catalog = eelCatalog();
    FightView view = atLight(fightWith({"ward"}, {}), 0);
    EnemyView eel;
    eel.id = "eel";
    eel.health = 20;
    eel.maxHealth = 20;
    eel.intention = Intention{.acts = true};
    view.enemies = {eel};
    const std::vector<Choice> legal = legalIn(view, catalog);

    view.guard = 14;
    CHECK(bot::chooseInFight(view, legal, catalog) ==
          Choice::play(0, NO_TARGET));
    view.guard = 15;
    CHECK(bot::chooseInFight(view, legal, catalog) == Choice::endTurn());

    SUBCASE("In the Dim, with no extra, Snap's 10 is the strongest")
    {
        FightView dim = atLight(view, 2);
        dim.enemies[0].intention = Intention{MoveKind::Attack};
        dim.guard = 9;
        CHECK(bot::chooseInFight(dim, legal, catalog) ==
              Choice::play(0, NO_TARGET));
        dim.guard = 10;
        CHECK(bot::chooseInFight(dim, legal, catalog) == Choice::endTurn());
    }
}
