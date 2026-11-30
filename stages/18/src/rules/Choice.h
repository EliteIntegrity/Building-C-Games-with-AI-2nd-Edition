#pragma once
#include <string>    // std::string, for the id of the card a dev command
                     // gives

namespace rules
{

// The target given with a card that takes none, and from Chapter 14, with a
// SetHealth that sets the hero's health
constexpr int NO_TARGET = -1;

// The kinds of choice. From Chapter 14, the dev screen's commands are
// choices too, so a fight they changed has a record, and a bug found with
// them comes with its replay
enum class ChoiceKind
{
    EndTurn,
    Play,

    // From Chapter 14, the dev screen's commands
    GiveCard,    // gives the hero a new card, the one its id names
    SetHealth,   // sets the health of its target, or the hero, to its amount
};

// One decision the player made
struct Choice
{
    ChoiceKind kind = ChoiceKind::EndTurn;
    int card = 0;             // for Play: the card's place in the hand, from 0
    int target = NO_TARGET;   // for Play: the enemy's place, from 0. For
                              // SetHealth: the enemy's place, or NO_TARGET
                              // for the hero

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

    bool operator==(const Choice&) const = default;
};

}
