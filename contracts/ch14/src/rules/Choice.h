#pragma once
#include <string>    // std::string, for the card a dev command gives

namespace rules
{

// The target of a card that doesn't need one
constexpr int NO_TARGET = -1;

// The kinds of choice. Chapter 16 adds the run's choices
enum class ChoiceKind
{
    Play,
    EndTurn,
    GiveCard,    // a dev command: a new copy of a card, into the hand
    SetHealth,   // a dev command: the hero's health, set to an amount
};

// One decision the player made, or one command from the dev screen. The
// dev screen's commands are choices too, so a bug found with them comes
// with its replay
struct Choice
{
    ChoiceKind kind = ChoiceKind::EndTurn;
    int card = 0;              // the card's place in the hand, from 0
    int target = NO_TARGET;    // the enemy's place, from 0
    std::string id;            // for GiveCard: the card's id
    int amount = 0;            // for SetHealth: the health

    // Plays the card at this place in the hand, on this enemy
    static Choice play(int card, int target = NO_TARGET)
    {
        Choice choice;
        choice.kind = ChoiceKind::Play;
        choice.card = card;
        choice.target = target;
        return choice;
    }

    // Ends the turn
    static Choice endTurn()
    {
        return Choice();
    }

    // Gives the hero a new copy of the card with this id, in their hand
    static Choice giveCard(const std::string& id)
    {
        Choice choice;
        choice.kind = ChoiceKind::GiveCard;
        choice.id = id;
        return choice;
    }

    // Sets the hero's health to an amount from 1 to their most
    static Choice setHealth(int amount)
    {
        Choice choice;
        choice.kind = ChoiceKind::SetHealth;
        choice.amount = amount;
        return choice;
    }

    bool operator==(const Choice&) const = default;
};

}
