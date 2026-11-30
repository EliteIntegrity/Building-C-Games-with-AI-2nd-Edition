// Why the last choice in a fight can't be taken back, from Chapter 16, in a
// form the screen can show, which Fight.h includes.
#pragma once
#include <string>    // std::string, for the reason as a sentence
#include "Card.h"

namespace rules
{

// From Chapter 31, these are here, rather than in Fight.h, which includes
// this, so Fight.h keeps to 500 lines as the supplies join it. Nothing in
// them changed with the move, and whatever used them through Fight.h still
// does

// From Chapter 16: why the last choice can't be taken back, as Fight's
// takeBackRefusal() says
enum class TakeBackReason
{
    None,               // it can be taken back
    FightOver,          // the fight is won or lost
    NothingThisTurn,    // no choice made since the turn started stands
    DrewCard,           // playing the card drew a card
    UsedRandomNumber,   // playing the card used a random number
    RaisedLight,        // playing the card raised the Light
    NotAllowed,         // the fight allows no take-back, as a run's don't
};

// From Chapter 16: why a take-back is refused, in a form the screen can show
struct TakeBackRefusal
{
    TakeBackReason reason = TakeBackReason::None;

    // For DrewCard, UsedRandomNumber and RaisedLight: the card played, which
    // is the reason. Card{} for the others
    Card card;

    // The reason as a sentence for the screen to show: "The fight is over.",
    // "Nothing has been played this turn.", "Every play in a run stands.",
    // and with the card's name, "Trim the Wick drew a card.", "Thrown Rock left
    // something to chance." and "Lamp Oil raised the Light." Empty for None
    std::string text;

    bool operator==(const TakeBackRefusal&) const = default;
};

}
