// The card table's help lines and its aim line, from Chapter 30, as
// Words.h says, which the card table draws, saying nothing of its
// own.
#include <cstddef>   // std::size_t, for the enemy's place in the View
#include "Words.h"

// From Chapter 30, the card table's first-turn help and its aim line, as
// docs/WORDS.md says: the table's own words until then, moved here word
// for word, so the table says nothing of its own

namespace words
{

std::string playHelp()
{
    return "Click a card to pick it up, or drag it to play it.";
}

std::string nextMoveHelp()
{
    return "Over each enemy is the move it makes when you end your turn.";
}

std::string aimWords(const std::string& id, const rules::FightView& view,
                     int place, const rules::Catalog& catalog)
{
    const rules::CardDef* card = catalog.findCard(id);
    if (card == nullptr || place < 0 ||
        static_cast<std::size_t>(place) >= view.enemies.size())
    {
        return "";
    }
    return card->name + " at " + theEnemy(view, place, catalog) + ": " +
           card->text;
}

}
