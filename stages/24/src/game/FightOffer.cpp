// How the game makes the choice of fight's options from the catalog and the
// tuning, and starts the fight chosen, as FightOffer.h says.
#include "FightOffer.h"
#include <cstddef>   // std::size_t, for places in the rows

namespace game
{

namespace
{

// The most kinds of card a deck's text names, one by one
constexpr std::size_t NAMED_KINDS = 8;

// The label of the option that chooses this foe: its enemies' names from
// the catalog, as in "2 Drip Bats"
std::string foeLabel(rules::Foe foe, const rules::Catalog& catalog)
{
    // Each kind of enemy, in the order they stand, by its name, with how
    // many there are when there's more than one. An s makes each name so
    // far a plural
    std::vector<std::string> ids;
    std::vector<int> counts;
    for (const std::string& id : rules::foeEnemies(foe))
    {
        if (!ids.empty() && ids.back() == id)
        {
            ++counts.back();
            continue;
        }
        ids.push_back(id);
        counts.push_back(1);
    }

    std::string label;
    for (std::size_t kind = 0; kind < ids.size(); ++kind)
    {
        const rules::EnemyDef* def = catalog.findEnemy(ids[kind]);
        const std::string name = def != nullptr ? def->name : ids[kind];
        label += kind == 0 ? "" : " and ";
        label += counts[kind] == 1
                     ? name
                     : std::to_string(counts[kind]) + " " + name + "s";
    }
    return label;
}

// What a deck holds, as in "10 cards: 4 Pick Swing, 4 Brace, 2 Trim the
// Wick": each card, in the order the deck first has it, with how many
// copies it has when there's more than one. A deck of more kinds than
// NAMED_KINDS, as one of every card is, says only how many cards it holds,
// since its names wouldn't fit on the choice
std::string deckText(rules::Deck deck, const rules::Catalog& catalog,
                     const std::vector<std::string>& startingDeck)
{
    const std::vector<std::string> cards =
        rules::deckCards(deck, catalog, startingDeck);
    std::vector<std::string> ids;
    std::vector<int> counts;
    for (const std::string& id : cards)
    {
        std::size_t place = 0;
        while (place < ids.size() && ids[place] != id)
        {
            ++place;
        }
        if (place == ids.size())
        {
            ids.push_back(id);
            counts.push_back(0);
        }
        ++counts[place];
    }

    if (ids.size() > NAMED_KINDS)
    {
        return std::to_string(cards.size()) + " cards, one of each card in "
                                             "the data";
    }
    std::string text = std::to_string(cards.size()) + " cards:";
    for (std::size_t place = 0; place < ids.size(); ++place)
    {
        const rules::CardDef* def = catalog.findCard(ids[place]);
        const std::string name = def != nullptr ? def->name : ids[place];
        text += place == 0 ? " " : ", ";
        text += counts[place] == 1
                    ? name
                    : std::to_string(counts[place]) + " " + name;
    }
    return text;
}

}

screen::debug::Offer fightOffer(const rules::Catalog& catalog,
                                const std::vector<std::string>& startingDeck)
{
    screen::debug::Offer offer;
    for (const rules::Foe foe : rules::FOES)
    {
        offer.foes.push_back({foeLabel(foe, catalog), ""});
    }
    for (const rules::Deck deck : rules::DECKS)
    {
        offer.decks.push_back(
            {deck == rules::Deck::Starting ? "Starting deck"
                                           : "One of every card",
             deckText(deck, catalog, startingDeck)});
    }
    offer.finds.push_back({"None", "You bring no find"});
    for (const auto& entry : catalog.finds)
    {
        const rules::FindDef& find = entry.second;
        offer.finds.push_back({find.name, find.name + ": " + find.text});
    }
    return offer;
}

rules::FightStart startOf(const screen::debug::Chosen& chosen,
                          const rules::Catalog& catalog)
{
    rules::FightStart start;
    start.foe = rules::FOES[static_cast<std::size_t>(chosen.foe)];
    start.deck = rules::DECKS[static_cast<std::size_t>(chosen.deck)];

    // The finds' row is none, and then the catalog's finds, by id
    int place = 1;
    for (const auto& entry : catalog.finds)
    {
        if (place == chosen.find)
        {
            start.finds = {entry.first};
        }
        ++place;
    }
    return start;
}

std::string startText(const rules::FightStart& start)
{
    std::string finds;
    for (const std::string& find : start.finds)
    {
        finds += " " + find;
    }
    return "foe " + rules::foeName(start.foe) + ", deck " +
           rules::deckName(start.deck) + ", finds" +
           (finds.empty() ? " none" : finds);
}

}
