#pragma once
#include <string>    // std::string, for ids, names and text
#include <vector>    // std::vector, for a card's effects
#include "Effect.h"

namespace rules
{

// The kinds of card. An Attack deals damage, a Skill does anything else, and
// Gear stays in play for the rest of the fight, from Chapter 11
enum class CardKind
{
    Attack,
    Skill,
    Gear,
};

// How rare a card is. Starter cards are the ones a run begins with, and the
// others are what the rewards offer
enum class Rarity
{
    Starter,
    Common,
    Uncommon,
    Rare,
};

// A card's definition: what's printed on it, and what it does
struct CardDef
{
    std::string id;
    std::string name;
    std::string text;              // as it's printed, such as "Deal 5 damage"
    CardKind kind = CardKind::Attack;
    Rarity rarity = Rarity::Common;
    int cost = 0;                  // in Stamina
    std::vector<Effect> effects;   // carried out in order
};

// One copy of a card in a fight
struct Card
{
    std::string id;     // its definition's id
    int number = -1;    // unique in the fight: its place in the setup's deck,
                        // from 0

    bool operator==(const Card&) const = default;
};

// Whether the card must be played at an enemy, which it must if any of its
// effects is aimed at the Chosen enemy
bool needsTarget(const CardDef& card);

}
