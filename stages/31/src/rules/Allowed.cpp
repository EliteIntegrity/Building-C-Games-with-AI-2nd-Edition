// Every choice a fight or a run allows now, from Chapter 26, as Fight.h's and
// Run.h's allowed() say: each made from canApply(), in their order.
#include "Fight.h"
#include "Run.h"
#include <cstddef>   // std::size_t, for places in lists

namespace rules
{

namespace
{

// Adds the choice to the list, if the front allows it now
template <typename Front>
void addIfAllowed(const Front& front, const Choice& choice,
                  std::vector<Choice>& allowed)
{
    if (front.canApply(choice))
    {
        allowed.push_back(choice);
    }
}

// A list's size, as a place in it is counted
int sizeOf(std::size_t size)
{
    return static_cast<int>(size);
}

}

std::vector<Choice> Fight::allowed() const
{
    std::vector<Choice> allowed;
    if (state_.over)
    {
        return allowed;
    }
    allowed.push_back(Choice::endTurn());

    // A card that needs no target is allowed with NO_TARGET, and one that
    // needs one at each living enemy, from the left, so trying each in that
    // order keeps Fight.h's
    const int enemies = sizeOf(state_.enemies.size());
    for (int card = 0; card < sizeOf(state_.hand.size()); ++card)
    {
        addIfAllowed(*this, Choice::play(card, NO_TARGET), allowed);
        for (int enemy = 0; enemy < enemies; ++enemy)
        {
            addIfAllowed(*this, Choice::play(card, enemy), allowed);
        }
    }
    return allowed;
}

std::vector<Choice> Run::allowed() const
{
    std::vector<Choice> allowed;
    const int deck = sizeOf(state_.deck.size());
    switch (state_.phase)
    {
    case RunPhase::Fight:
        return fight_.has_value() ? fight_->allowed() : allowed;
    case RunPhase::Map:
        for (int column = 0; column < COLUMNS; ++column)
        {
            addIfAllowed(*this, Choice::path(column), allowed);
        }
        return allowed;
    case RunPhase::Reward:
        addIfAllowed(*this, Choice::skipCards(), allowed);
        for (int place = 0; place < sizeOf(state_.offer.size()); ++place)
        {
            addIfAllowed(*this, Choice::takeCard(place), allowed);
        }
        for (int place = 0; place < sizeOf(state_.offer.size()); ++place)
        {
            addIfAllowed(*this, Choice::packCard(place), allowed);
        }
        return allowed;
    case RunPhase::Camp:
        addIfAllowed(*this, Choice::rest(), allowed);
        for (int card = 0; card < deck; ++card)
        {
            addIfAllowed(*this, Choice::mend(card), allowed);
        }
        addIfAllowed(*this, Choice::trim(), allowed);
        return allowed;
    case RunPhase::Trader:
        addIfAllowed(*this, Choice::moveOn(), allowed);
        for (int place = 0; place < sizeOf(state_.stock.cards.size());
             ++place)
        {
            addIfAllowed(*this, Choice::buyCard(place), allowed);
        }
        for (int place = 0; place < sizeOf(state_.stock.finds.size());
             ++place)
        {
            addIfAllowed(*this, Choice::buyFind(place), allowed);
        }
        for (int card = 0; card < deck; ++card)
        {
            addIfAllowed(*this, Choice::leaveCard(card), allowed);
        }
        return allowed;
    case RunPhase::Discovery:
    {
        const DiscoveryDef* discovery =
            catalog_->findDiscovery(state_.discovery);
        const int options =
            discovery == nullptr ? 0 : sizeOf(discovery->options.size());
        for (int option = 0; option < options; ++option)
        {
            for (int card = NO_CARD; card < deck; ++card)
            {
                addIfAllowed(*this, Choice::option(option, card), allowed);
            }
        }
        return allowed;
    }
    case RunPhase::Won:
    case RunPhase::Lost:
        return allowed;
    }
    return allowed;
}

}
