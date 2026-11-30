#pragma once

namespace rules
{

// The target of a card that doesn't need one
constexpr int NO_TARGET = -1;

// The kinds of choice. Chapter 14 adds the dev screen's commands, and
// Chapter 16 the run's choices
enum class ChoiceKind
{
    Play,
    EndTurn,
};

// One decision the player made
struct Choice
{
    ChoiceKind kind = ChoiceKind::EndTurn;
    int card = 0;              // the card's place in the hand, from 0
    int target = NO_TARGET;    // the enemy's place, from 0

    // Plays the card at this place in the hand, on this enemy
    static Choice play(int card, int target = NO_TARGET)
    {
        return Choice{ChoiceKind::Play, card, target};
    }

    // Ends the turn
    static Choice endTurn()
    {
        return Choice{ChoiceKind::EndTurn, 0, NO_TARGET};
    }

    bool operator==(const Choice&) const = default;
};

}
