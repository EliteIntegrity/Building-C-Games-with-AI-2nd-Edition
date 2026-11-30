#pragma once
#include <string>    // std::string, for ids, names and text
#include <vector>    // std::vector, for effects, triggers and perks
#include "Effect.h"
#include "Perk.h"
#include "Trigger.h"

namespace rules
{

// The three kinds of card
enum class CardKind
{
    Attack,   // deals damage
    Skill,    // does anything else
    Gear,     // stays in play for the rest of the fight once played
};

// How often a card is offered as a reward
enum class Rarity
{
    Starter,
    Common,
    Uncommon,
    Rare,
    Mended,   // a card's mended form, which is never offered
};

// A card's definition: what every copy of it is and does
struct CardDef
{
    std::string id;
    std::string name;
    std::string text;
    CardKind kind = CardKind::Attack;
    Rarity rarity = Rarity::Common;
    int cost = 1;
    std::vector<Effect> effects;     // what it does when it's played
    bool usedUp = false;             // leaves the fight once played
    bool kept = false;               // stays in the hand as a turn ends
    std::vector<Trigger> triggers;   // Gear only: what it does while in play
    std::vector<Perk> perks;         // Gear only: rules it changes in play
    std::string mended;              // its mended form's id, or empty if it
                                     // has none
};

// Whether playing the card needs the player to pick an enemy: true if any
// of its effects has the Chosen target
bool needsTarget(const CardDef& card);

// One copy of a card in a fight. Two copies of Brace share a definition
// but have different numbers, so the screen can tell which one moved
struct Card
{
    std::string id;   // the definition's id
    int number = 0;   // unique within the fight, counting from 1

    bool operator==(const Card&) const = default;
};

}
