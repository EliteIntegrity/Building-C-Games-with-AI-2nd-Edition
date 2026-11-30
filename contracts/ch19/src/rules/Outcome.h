#pragma once
#include <string>    // std::string, for ids and text
#include <vector>    // std::vector, for a discovery's options and outcomes
#include "Map.h"

namespace rules
{

// What a place, or a choice at one, can do to the run: the design's fixed
// list. A new kind is always a decision
enum class OutcomeKind
{
    Heal,         // gives back amount of health, up to full
    LoseHealth,   // takes amount of health, past any Guard
    GainSilver,   // gives amount of silver
    PaySilver,    // takes amount of silver; a choice with it needs that much
    GainFind,     // gives the find named, or if none is named, one the
                  // hero hasn't got, by chance
    AddCard,      // puts the card named into the deck
    PickCard,     // offers amount cards, by chance, to pick one or none
    RemoveCard,   // leaves a card of the player's choice behind
    MendCard,     // mends a card of the player's choice
    TrimLamp,     // raises the lamp's level by 1, up to 10
};

// One thing an outcome does
struct Outcome
{
    OutcomeKind kind = OutcomeKind::Heal;
    int amount = 0;
    std::string id;   // for GainFind and AddCard: the find or the card
};

// One choice at a discovery: what it says, and what it does, in order. At
// most one outcome lets the player choose, and it comes last
struct OptionDef
{
    std::string text;
    std::vector<Outcome> outcomes;
};

// A short scene the run can come across at a discovery
struct DiscoveryDef
{
    std::string id;
    std::string name;
    std::string text;
    std::vector<OptionDef> options;   // two or three
};

// Which enemies make up one fight, and where in the cave it can happen
struct EncounterDef
{
    std::string id;
    Zone zone = Zone::Upper;
    PlaceKind kind = PlaceKind::Fight;   // Fight, HardFight or Boss
    std::vector<std::string> enemies;    // enemy ids, from left to right
};

}
