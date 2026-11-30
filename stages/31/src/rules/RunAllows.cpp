// Which choices a run allows, from Chapter 16, as RunSteps.h says.
#include "RunSteps.h"
#include <algorithm>   // std::find, for where a place leads
#include <cstddef>     // std::size_t, for places in lists

// From Chapter 16, which choices a run allows, as Run.h says: in each phase
// only its own, and each only where it can be made
namespace rules
{

namespace
{

// Whether a place is from 0 to just below the size of a list
bool inside(int place, std::size_t size)
{
    return place >= 0 && static_cast<std::size_t>(place) < size;
}

// Whether a ware at this place can be bought, with this much silver
bool buyable(const std::vector<Ware>& wares, int place, int silver)
{
    if (!inside(place, wares.size()))
    {
        return false;
    }
    const Ware& ware = wares[static_cast<std::size_t>(place)];
    return !ware.sold && ware.price <= silver;
}

}

RunAllows::RunAllows(const Catalog& catalog, const RunState& state,
                     const std::optional<Fight>& fight)
    : catalog_(catalog), state_(state), fight_(fight)
{
}

bool RunAllows::allows(const Choice& choice) const
{
    const ChoiceKind kind = choice.kind;
    switch (state_.phase)
    {
    case RunPhase::Map:
        return pathAllowed(choice);
    case RunPhase::Fight:
        return (kind == ChoiceKind::EndTurn || kind == ChoiceKind::Play ||
                kind == ChoiceKind::GiveCard ||
                kind == ChoiceKind::SetHealth) &&
               fight_.has_value() && fight_->canApply(choice);
    case RunPhase::Reward:
        return kind == ChoiceKind::SkipCards ||
               (kind == ChoiceKind::TakeCard &&
                inside(choice.card, state_.offer.size())) ||
               (kind == ChoiceKind::PackCard && packable(choice.card));
    case RunPhase::Camp:
        return campAllowed(choice);
    case RunPhase::Trader:
        return traderAllowed(choice);
    case RunPhase::Discovery:
        return optionAllowed(choice);
    case RunPhase::Won:
    case RunPhase::Lost:
        return false;
    }
    return false;
}

bool RunAllows::pathAllowed(const Choice& choice) const
{
    if (choice.kind != ChoiceKind::Path ||
        state_.map.placeAt(state_.level + 1, choice.target) == nullptr)
    {
        return false;
    }

    // From above the map, any place on level 1, and from a place, where
    // its passages lead
    if (state_.level == 0)
    {
        return true;
    }
    const Place* here = state_.map.placeAt(state_.level, state_.column);
    return here != nullptr &&
           std::find(here->next.begin(), here->next.end(), choice.target) !=
               here->next.end();
}

bool RunAllows::campAllowed(const Choice& choice) const
{
    switch (choice.kind)
    {
    case ChoiceKind::Rest:
        return true;
    case ChoiceKind::Trim:
        // A trim at MAX_LIGHT would raise nothing, so the camp refuses it,
        // and its one choice is never wasted
        return state_.lamp < MAX_LIGHT;
    case ChoiceKind::Mend:
        return mendable(choice.card);
    default:
        return false;
    }
}

bool RunAllows::traderAllowed(const Choice& choice) const
{
    const Stock& stock = state_.stock;
    switch (choice.kind)
    {
    case ChoiceKind::BuyCard:
        return buyable(stock.cards, choice.card, state_.silver);
    case ChoiceKind::BuyFind:
        return buyable(stock.finds, choice.card, state_.silver);
    case ChoiceKind::LeaveCard:
        return !stock.left && stock.leavePrice <= state_.silver &&
               state_.deck.size() > 1 &&
               inside(choice.card, state_.deck.size());
    case ChoiceKind::MoveOn:
        return true;
    default:
        return false;
    }
}

bool RunAllows::optionAllowed(const Choice& choice) const
{
    const DiscoveryDef* discovery =
        catalog_.findDiscovery(state_.discovery);
    if (choice.kind != ChoiceKind::Option || discovery == nullptr ||
        !inside(choice.target, discovery->options.size()))
    {
        return false;
    }

    // It needs the silver its PaySilver outcomes add up to, and the card
    // its LeaveCard or MendCard outcome is taken with, or none
    const OptionDef& option =
        discovery->options[static_cast<std::size_t>(choice.target)];
    int price = 0;
    bool leaves = false;
    bool mends = false;
    for (const Outcome& outcome : option.outcomes)
    {
        price += outcome.kind == OutcomeKind::PaySilver ? outcome.amount : 0;
        leaves = leaves || outcome.kind == OutcomeKind::LeaveCard;
        mends = mends || outcome.kind == OutcomeKind::MendCard;
    }
    if (price > state_.silver)
    {
        return false;
    }
    if (leaves)
    {
        return state_.deck.size() > 1 &&
               inside(choice.card, state_.deck.size());
    }
    if (mends)
    {
        return mendable(choice.card);
    }
    return choice.card == NO_CARD;
}

bool RunAllows::packable(int place) const
{
    if (!inside(place, state_.offer.size()) ||
        state_.pack.size() >= static_cast<std::size_t>(PACK_SIZE))
    {
        return false;
    }
    const CardDef* def =
        catalog_.findCard(state_.offer[static_cast<std::size_t>(place)]);
    return def != nullptr && def->usedUp;
}

bool RunAllows::mendable(int card) const
{
    if (!inside(card, state_.deck.size()))
    {
        return false;
    }
    const CardDef* def =
        catalog_.findCard(state_.deck[static_cast<std::size_t>(card)]);
    return def != nullptr && !def->mended.empty();
}

}
