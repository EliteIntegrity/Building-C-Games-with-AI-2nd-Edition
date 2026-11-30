// The vocabulary's cards: their kinds and rarities, a card's definition,
// as the data files give it, and a card as a fight holds it.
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

// How rare a card is. Starter cards are the ones a run begins with, and
// common, uncommon and rare cards are what the rewards and traders offer.
// From Chapter 16, a Mended card is another card's mended form, which a
// camp or a discovery makes, and which nothing ever offers
enum class Rarity
{
    Starter,
    Common,
    Uncommon,
    Rare,
    Mended,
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

    // From Chapter 16: the id of its mended form, the card it becomes when
    // it's mended, whose rarity is Mended. Empty for a card that can't be
    // mended, which a mended card can't, since it has been
    std::string mended;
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
