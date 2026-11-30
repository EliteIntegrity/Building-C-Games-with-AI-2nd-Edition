// Taking back the last choice that stands, from Chapter 16, as Fight.h
// says.
#include "Fight.h"
#include <algorithm>   // std::any_of, for what a card's play made
#include <cstddef>     // std::size_t, for places in the hand and the events
#include <span>        // std::span, for the events the last choice made
#include <string>      // std::string, for the reason's sentence
#include <utility>     // std::move, for the state a take-back puts back

// From Chapter 16, taking back the last choice that stands, as Fight.h
// says. As each choice but the turn's end is made, apply() keeps the fight
// as it was, and a take-back puts the last of those back. Whether one can
// is worked out from what the choice did: the events it made, and how many
// numbers the fight's streams have given out since
namespace rules
{

namespace
{

// Whether any of these events is a Drew, a card drawn into the hand
bool drewCard(std::span<const Event> events)
{
    return std::any_of(events.begin(), events.end(),
                       [](const Event& event)
                       { return event.kind == EventKind::Drew; });
}

// Whether any of these events is a LightChanged above 0, the Light raised
bool raisedLight(std::span<const Event> events)
{
    return std::any_of(events.begin(), events.end(),
                       [](const Event& event)
                       {
                           return event.kind == EventKind::LightChanged &&
                                  event.amount > 0;
                       });
}

// Whether either of the fight's streams has given out a number between
// then and now, as Rng::used() counts them
bool usedRandomNumber(const FightState& then, const FightState& now)
{
    return now.shuffleStream.used() != then.shuffleStream.used() ||
           now.fightStream.used() != then.fightStream.used();
}

// Why the card can't be taken back, with the card's name from the catalog
// at the start of the sentence the screen shows, such as "Lamp Oil raised
// the Light."
TakeBackRefusal cardRefusal(const Catalog& catalog, TakeBackReason reason,
                            const Card& card, const std::string& what)
{
    const CardDef* def = catalog.findCard(card.id);
    const std::string name = def != nullptr ? def->name : card.id;
    return TakeBackRefusal{reason, card, name + " " + what};
}

}

bool Fight::canTakeBack() const
{
    return takeBackRefusal().reason == TakeBackReason::None;
}

bool Fight::takeBack()
{
    if (!canTakeBack())
    {
        return false;
    }

    // The state kept has the streams as they were then, and since the
    // choice drew no number from either, that's just as they are now: a
    // stream is its seed moved on by the numbers it has given out. So
    // what's left of the fight's random numbers stays as it was
    Before& before = before_.back();
    state_ = std::move(before.state);
    events_.resize(before.events);
    nextNumber_ = before.nextNumber;
    choices_.pop_back();
    before_.pop_back();
    return true;
}

TakeBackRefusal Fight::takeBackRefusal() const
{
    // A run's fight allows none, from its start, whatever was played
    if (!takeBacks_)
    {
        return TakeBackRefusal{TakeBackReason::NotAllowed, Card{},
                               "Every play in a run stands."};
    }
    if (state_.over)
    {
        return TakeBackRefusal{TakeBackReason::FightOver, Card{},
                               "The fight is over."};
    }
    if (before_.empty())
    {
        return TakeBackRefusal{TakeBackReason::NothingThisTurn, Card{},
                               "Nothing has been played this turn."};
    }

    // A dev screen's command never shows anything new, so only a card can
    const Choice& last = choices_.back();
    if (last.kind != ChoiceKind::Play)
    {
        return TakeBackRefusal{};
    }

    // The card is the one the hand held at the choice's place before it was
    // played, and what playing it made is every event since then, whatever
    // made them: its effects, or the triggers its moments woke
    const Before& before = before_.back();
    const Card& card = before.state.hand[static_cast<std::size_t>(last.card)];
    const std::span<const Event> made =
        std::span<const Event>(events_).subspan(before.events);
    if (drewCard(made))
    {
        return cardRefusal(*catalog_, TakeBackReason::DrewCard, card,
                           "drew a card.");
    }
    if (usedRandomNumber(before.state, state_))
    {
        return cardRefusal(*catalog_, TakeBackReason::UsedRandomNumber, card,
                           "left something to chance.");
    }
    if (raisedLight(made))
    {
        return cardRefusal(*catalog_, TakeBackReason::RaisedLight, card,
                           "raised the Light.");
    }
    return TakeBackRefusal{};
}

}
