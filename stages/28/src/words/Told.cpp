// The words Chapter 28 adds to tell a player more, as Words.h says: where
// the lamp's bands begin, what changed the Light, and what a mend makes of a
// card, as docs/WORDS.md says, and from Part 5's review why taking no card
// can be the better choice.
#include "Words.h"
#include <cstddef>   // std::size_t, for an enemy's place
#include "rules/Effect.h"
#include "Naming.h"

namespace words
{

std::string bandWords()
{
    return "The Bright is Light " + std::to_string(rules::BRIGHT_LIGHT) +
           " to " + std::to_string(rules::MAX_LIGHT) + ", the Dim 1 to " +
           std::to_string(rules::BRIGHT_LIGHT - 1) + ", and the Dark 0.";
}

std::string bandLabel(rules::Visibility band)
{
    switch (band)
    {
    case rules::Visibility::Bright:
        return "Bright " + std::to_string(rules::BRIGHT_LIGHT) + "-" +
               std::to_string(rules::MAX_LIGHT);
    case rules::Visibility::Dim:
        return "Dim 1-" + std::to_string(rules::BRIGHT_LIGHT - 1);
    case rules::Visibility::Dark:
        return "Dark 0";
    }
    return "";
}

std::string lightChangeWords(const rules::Event& event,
                             const rules::FightView& view,
                             const rules::Catalog& catalog)
{
    if (event.kind != rules::EventKind::LightChanged)
    {
        return "";
    }
    const bool raised = event.amount > 0;
    const std::string size =
        std::to_string(raised ? event.amount : -event.amount);

    // The lamp burning down is the only change by the hero with no id
    if (event.by == rules::HERO && event.id.empty() && !raised)
    {
        return "The lamp burns down by " + size + ", as your turn starts.";
    }

    // What changed it: an enemy, by its move or its own trigger, or else a
    // card, a find or a piece of Gear, by its name
    std::string what;
    if (event.by == rules::HERO)
    {
        what = event.id.empty() ? "The lamp"
                                : thingName(event.id, view, catalog);
    }
    else
    {
        what = theEnemy(view, event.by, catalog, true);
        if (!event.id.empty())
        {
            const auto place = static_cast<std::size_t>(event.by);
            const std::string enemy = place < view.enemies.size()
                                          ? view.enemies[place].id
                                          : "";
            const std::string move = moveName(catalog, enemy, event.id);
            what += "'s " + (move.empty() ? event.id : move);
        }
    }
    return what + (raised ? " raises" : " lowers") + " the Light by " +
           size + ".";
}

std::string mendWords(const std::string& id, const rules::Catalog& catalog)
{
    const rules::CardDef* card = catalog.findCard(id);
    if (card == nullptr || card->mended.empty())
    {
        return "";
    }
    return "Mend " + cardName(id, catalog) + " into " +
           cardWords(card->mended, catalog);
}

std::string skipWords()
{
    return "Your deck has no limit, but a smaller deck draws its best cards "
           "more often, so taking none can be the better choice.";
}

}
