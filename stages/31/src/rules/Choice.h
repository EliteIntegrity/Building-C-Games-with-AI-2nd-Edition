// The choices: everything a player can do, each a short line of text,
// and the functions that make each kind.
#pragma once
#include <string>    // std::string, for the id of the card a dev command
                     // gives

namespace rules
{

// The target given with a card that takes none, and from Chapter 14, with a
// SetHealth that sets the hero's health
constexpr int NO_TARGET = -1;

// From Chapter 16, the card given with a discovery's option that leaves no
// card behind and mends none
constexpr int NO_CARD = -1;

// The kinds of choice. From Chapter 14, the dev screen's commands are
// choices too, so a fight they changed has a record, and a bug found with
// them comes with its replay. From Chapter 16, a run's choices are added at
// the end, so the earlier ones keep their numbers. Run.h says when each is
// allowed
enum class ChoiceKind
{
    EndTurn,
    Play,

    // From Chapter 14, the dev screen's commands
    GiveCard,    // gives the hero a new card, the one its id names
    SetHealth,   // sets the health of its target, or the hero, to its amount

    // From Chapter 16, a run's
    Path,        // goes down to the place in its target's column on the next
                 // level
    TakeCard,    // takes the card at its card's place among those offered
    SkipCards,   // takes none of the cards offered
    Rest,        // at a camp: rests, which heals
    Mend,        // at a camp: mends the card at its card's place in the deck
    Trim,        // at a camp: trims the lamp, which raises its level
    BuyCard,     // at a trader: buys the card at its card's place among the
                 // trader's cards
    BuyFind,     // at a trader: buys the find at its card's place among the
                 // trader's finds
    LeaveCard,   // at a trader: pays to leave the card at its card's place in
                 // the deck behind
    MoveOn,      // at a trader: leaves it, and goes back to the map
    Option,      // at a discovery: takes the option at its target's place,
                 // with the card at its card's place in the deck, for an
                 // option that leaves one behind or mends one

    // From Chapter 31, a run's too
    PackCard,    // packs the card at its card's place among those offered,
                 // as a supply, rather than taking it into the deck
};

// One decision the player made
struct Choice
{
    ChoiceKind kind = ChoiceKind::EndTurn;

    // For Play: the card's place in the hand, from 0. From Chapter 16, for
    // TakeCard: its place among the cards offered; for BuyCard and BuyFind:
    // its place among the trader's cards or finds; for Mend and LeaveCard:
    // its place in the deck; and for Option: the place in the deck of the
    // card it leaves behind or mends, or NO_CARD for an option that needs
    // none. From Chapter 31, for PackCard: its place among the cards offered
    int card = 0;

    // For Play: the enemy's place, from 0. For SetHealth: the enemy's place,
    // or NO_TARGET for the hero. From Chapter 16, for Path: the column of
    // the place it goes down to; and for Option: the option's place among
    // the discovery's options, from 0
    int target = NO_TARGET;

    // From Chapter 14, for GiveCard: the id of the card it gives
    std::string id;

    // From Chapter 14, for SetHealth: the health it sets
    int amount = 0;

    // Ends the turn
    static Choice endTurn()
    {
        return Choice{ChoiceKind::EndTurn};
    }

    // Plays the card at this place in the hand at the enemy at this place,
    // or with NO_TARGET for a card that takes none
    static Choice play(int card, int target)
    {
        return Choice{ChoiceKind::Play, card, target};
    }

    // From Chapter 14, a dev screen's command: gives the hero a new copy of
    // the card with this id, at the end of the hand
    static Choice giveCard(const std::string& id)
    {
        return Choice{ChoiceKind::GiveCard, 0, NO_TARGET, id};
    }

    // From Chapter 14, a dev screen's command: sets the health of the enemy
    // at this place, or with NO_TARGET the hero's, to this amount
    static Choice setHealth(int amount, int target)
    {
        return Choice{ChoiceKind::SetHealth, 0, target, "", amount};
    }

    // From Chapter 16: goes down to the place in this column on the next
    // level
    static Choice path(int column)
    {
        return Choice{ChoiceKind::Path, 0, column};
    }

    // From Chapter 16: takes the card at this place among those offered
    static Choice takeCard(int place)
    {
        return Choice{ChoiceKind::TakeCard, place};
    }

    // From Chapter 16: takes none of the cards offered
    static Choice skipCards()
    {
        return Choice{ChoiceKind::SkipCards};
    }

    // From Chapter 16: rests at a camp
    static Choice rest()
    {
        return Choice{ChoiceKind::Rest};
    }

    // From Chapter 16: mends the card at this place in the deck, at a camp
    static Choice mend(int card)
    {
        return Choice{ChoiceKind::Mend, card};
    }

    // From Chapter 16: trims the lamp at a camp
    static Choice trim()
    {
        return Choice{ChoiceKind::Trim};
    }

    // From Chapter 16: buys the card at this place among a trader's cards
    static Choice buyCard(int place)
    {
        return Choice{ChoiceKind::BuyCard, place};
    }

    // From Chapter 16: buys the find at this place among a trader's finds
    static Choice buyFind(int place)
    {
        return Choice{ChoiceKind::BuyFind, place};
    }

    // From Chapter 16: pays a trader to leave the card at this place in the
    // deck behind
    static Choice leaveCard(int card)
    {
        return Choice{ChoiceKind::LeaveCard, card};
    }

    // From Chapter 16: leaves a trader
    static Choice moveOn()
    {
        return Choice{ChoiceKind::MoveOn};
    }

    // From Chapter 16: takes the discovery's option at this place, with the
    // card at this place in the deck, or NO_CARD for an option that leaves
    // no card behind and mends none
    static Choice option(int option, int card = NO_CARD)
    {
        return Choice{ChoiceKind::Option, card, option};
    }

    // From Chapter 31: packs the card at this place among those offered, as
    // a supply, rather than taking it into the deck
    static Choice packCard(int place)
    {
        return Choice{ChoiceKind::PackCard, place};
    }

    bool operator==(const Choice&) const = default;
};

}
