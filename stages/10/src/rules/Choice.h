#pragma once

namespace rules
{

// The target given with a card that takes none
constexpr int NO_TARGET = -1;

// The kinds of choice
enum class ChoiceKind
{
    EndTurn,
    Play,
};

// One decision the player made
struct Choice
{
    ChoiceKind kind = ChoiceKind::EndTurn;
    int card = 0;             // for Play: the card's place in the hand, from 0
    int target = NO_TARGET;   // for Play: the enemy's place, from 0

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

    bool operator==(const Choice&) const = default;
};

}
