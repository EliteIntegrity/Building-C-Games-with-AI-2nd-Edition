#pragma once
#include <string>    // std::string, for the card a dev command gives

namespace rules
{

// The target of a card that doesn't need one
constexpr int NO_TARGET = -1;

// The kinds of choice: a fight's, the dev screen's, and a run's
enum class ChoiceKind
{
    Play,
    EndTurn,
    GiveCard,    // a dev command: a new copy of a card, into the hand
    SetHealth,   // a dev command: the hero's health, set to an amount
    Path,        // take the passage to a place
    Pick,        // take an offered card, or one of a discovery's options
    Skip,        // take none of the cards offered
    Rest,        // at a camp: heal
    Trim,        // at a camp: raise the lamp's level by 1
    Mend,        // mend a card in the deck
    Remove,      // leave a card in the deck behind
    BuyCard,     // at the trader: buy an offered card
    BuyFind,     // at the trader: buy an offered find
    Leave,       // leave the trader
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
    int option = 0;            // for a run's choices: for Path, a place in
                               // the map's list; for Mend and Remove, a
                               // card's place in the deck; and for the rest,
                               // a place in what's offered. All from 0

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

    // A run's choice of this kind, with this option
    static Choice ofRun(ChoiceKind kind, int option = 0)
    {
        Choice choice;
        choice.kind = kind;
        choice.option = option;
        return choice;
    }

    // The run's choices, one for each kind
    static Choice path(int place) { return ofRun(ChoiceKind::Path, place); }
    static Choice pick(int option) { return ofRun(ChoiceKind::Pick, option); }
    static Choice skip() { return ofRun(ChoiceKind::Skip); }
    static Choice rest() { return ofRun(ChoiceKind::Rest); }
    static Choice trim() { return ofRun(ChoiceKind::Trim); }
    static Choice mend(int card) { return ofRun(ChoiceKind::Mend, card); }
    static Choice remove(int card) { return ofRun(ChoiceKind::Remove, card); }
    static Choice buyCard(int option)
    {
        return ofRun(ChoiceKind::BuyCard, option);
    }
    static Choice buyFind(int option)
    {
        return ofRun(ChoiceKind::BuyFind, option);
    }
    static Choice leave() { return ofRun(ChoiceKind::Leave); }

    bool operator==(const Choice&) const = default;
};

}
