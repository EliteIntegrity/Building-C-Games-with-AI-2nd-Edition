#pragma once

namespace rules
{

// The kinds of choice. Chapter 6 adds playing a card
enum class ChoiceKind
{
    EndTurn,
};

// One decision the player made
struct Choice
{
    ChoiceKind kind = ChoiceKind::EndTurn;

    // Ends the turn
    static Choice endTurn()
    {
        return Choice{ChoiceKind::EndTurn};
    }

    bool operator==(const Choice&) const = default;
};

}
