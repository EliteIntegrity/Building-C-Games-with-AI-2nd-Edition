// The vocabulary's outcomes, from Chapter 16: what the rewards, camps,
// traders, caches and discoveries can do, and the encounters.
#pragma once
#include <string>    // std::string, for ids and text
#include <vector>    // std::vector, for options, outcomes and enemies
#include "Map.h"     // PlaceKind and Zone, for an encounter

namespace rules
{

// From Chapter 16: the design's fixed list of outcomes for places. The
// rewards after a fight, and every camp, trader, cache and discovery, are
// made from these, as Run.h says: the camps, traders, caches and rewards
// with the run's numbers, and each discovery's options as discoveries.json
// gives them
enum class OutcomeKind
{
    // The hero heals the amount, but never above their most health
    Heal,

    // The hero loses the amount in health, but never below 0. At 0, the run
    // is lost
    LoseHealth,

    // The hero gains the amount in silver
    GainSilver,

    // The hero pays the amount in silver. What has this outcome can be
    // chosen only with that much silver, so the hero never pays more than
    // they have
    PaySilver,

    // The hero gains a find: the one the outcome's find names, or with
    // none, one of the catalog's finds the hero hasn't got, at random, if
    // there's one left
    GainFind,

    // The card the outcome's card names joins the end of the hero's deck
    AddCard,

    // The amount in cards are offered, of which the hero takes one, or none
    PickCard,

    // The hero leaves a card of their choice behind: it leaves the deck
    LeaveCard,

    // The hero mends a card of their choice: it becomes its mended form
    MendCard,

    // The lamp's level goes up by the amount, but never above MAX_LIGHT
    TrimLamp,
};

// One thing that happens at a place: what, and how much or which
struct Outcome
{
    OutcomeKind kind = OutcomeKind::Heal;

    // For Heal, LoseHealth, GainSilver, PaySilver and TrimLamp: how much.
    // For PickCard: how many cards are offered. 0 for the others
    int amount = 0;

    // For AddCard: the id of the card that joins the deck
    std::string card;

    // For GainFind: the id of the find the hero gains, or empty for one at
    // random
    std::string find;

    bool operator==(const Outcome&) const = default;
};

// One of a discovery's options: what it says, and what happens if the hero
// takes it
struct OptionDef
{
    std::string text;                // as it's printed, such as "Squeeze
                                     // through, and lose 6 health"
    std::vector<Outcome> outcomes;   // carried out in order. It may have
                                     // none, for an option that walks away

    bool operator==(const OptionDef&) const = default;
};

// A discovery's definition: a short scene, often from the first
// expedition's journal, and the options the hero chooses among
struct DiscoveryDef
{
    std::string id;
    std::string name;                 // as it's printed, such as "Still
                                      // Water"
    std::string text;                 // the scene, as it's printed
    std::vector<OptionDef> options;   // two or three, in the order they're
                                      // shown
};

// An encounter's definition: the enemies a fight, a hard fight or the boss
// is against, and where in the cave they're met
struct EncounterDef
{
    std::string id;
    Zone zone = Zone::Upper;            // the zone whose places meet it. A
                                        // boss's is the Deep
    PlaceKind kind = PlaceKind::Fight;  // Fight, HardFight or Boss
    std::vector<std::string> enemies;   // the ids of its enemies, from left
                                        // to right, at least one and no more
                                        // than MOST_ENEMIES
};

}
