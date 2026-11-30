#pragma once
#include <string>    // std::string, for ids, names and text
#include <vector>    // std::vector, for a card's effects, triggers and perks
#include "Effect.h"
#include "Perk.h"
#include "Trigger.h"

namespace rules
{

// The kinds of card. An Attack deals damage, a Skill does anything else, and
// Gear stays in play for the rest of the fight once it's played, where its
// triggers act and its perks hold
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
    std::vector<Effect> effects;   // carried out in order, as it's played

    // Used up: once played, it goes on the used-up pile, out of the deck for
    // the rest of the fight. Gear is never used up, since it stays in play
    bool usedUp = false;

    // Kept: it isn't discarded as the turn ends, but stays in the hand
    bool kept = false;

    // For Gear: what it does at moments while it's in play, with the hero as
    // Self, and the rules it changes while it's there. Other cards have none
    std::vector<Trigger> triggers;
    std::vector<Perk> perks;
};

// One copy of a card in a fight
struct Card
{
    std::string id;     // its definition's id
    int number = -1;    // unique in the fight: its place in the setup's deck,
                        // from 0, or for a card added in the fight, the next
                        // number after those, as Fight.h says

    bool operator==(const Card&) const = default;
};

// Whether the card must be played at an enemy, which it must if any of its
// effects is aimed at the Chosen enemy, whatever their conditions
bool needsTarget(const CardDef& card);

}
