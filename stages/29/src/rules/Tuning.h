// The run's tuning, from Chapter 16: the numbers a run plays by, as
// tuning.json gives them.
#pragma once
#include <string>  // std::string, from Chapter 27, for the starting finds
#include <vector>  // std::vector, for the starting finds
#include "Map.h"   // PlaceWeights, how often each kind of place comes up

namespace rules
{

// From Chapter 16: how likely a card offered, after a fight, by a trader or
// by a discovery, is to be of each rarity: its share of the weights of the
// rarities that still have a card to offer, as Run.h says. A weight of 0 is
// never offered, and starter and mended cards never are
struct RarityWeights
{
    int common = 60;
    int uncommon = 30;
    int rare = 10;

    bool operator==(const RarityWeights&) const = default;
};

// From Chapter 16: the run's numbers. tuning.json may give each of them, as
// docs/DATA.md says, and each one it leaves out is as it is here: the
// design's number, where the design gives one, and otherwise a placeholder
// of the contract's, until Chapter 27's balance runs tune it. Run.h says
// what each one does
struct RunTuning
{
    // The design's numbers
    int lamp = 6;           // the lamp's level as a run starts: the Light
                            // each fight starts at, until it's trimmed
    int restHeal = 15;      // the health a rest at a camp heals
    int trim = 1;           // how much trimming the lamp at a camp raises
                            // its level, which never goes above MAX_LIGHT
    int rewardCards = 3;    // the cards offered after a fight
    int traderCards = 5;    // the cards a trader sells
    int traderFinds = 2;    // the finds a trader sells
    int mapSight = 3;       // the levels below the hero's whose places'
                            // kinds the lamplight shows on the map

    // Placeholders, which the design leaves to the tuning
    int startingSilver = 50;    // the silver a run starts with
    int fightSilver = 15;       // the silver after a fight
    int hardFightSilver = 30;   // the silver after a hard fight
    int commonPrice = 45;       // a trader's price for a common card
    int uncommonPrice = 70;     // for an uncommon card
    int rarePrice = 110;        // for a rare card
    int findPrice = 120;        // for a find
    int leavePrice = 60;        // what a trader charges to leave a card
                                // behind
    PlaceWeights places;        // how often each kind of place comes up
    RarityWeights rarities;     // how often each rarity of card is offered

    // From Chapter 27: the ids of the finds the hero starts a run with, in
    // order, as tuning.json may give them, and none when it leaves them
    // out, as the design starts the hero with none. Not a number, but the
    // run's tuning, so newRun() starts from it, and a balance run judges a
    // find by runs that start with it, on a copy of the data, whose
    // records replay as any run's do, as docs/BALANCE.md says
    std::vector<std::string> startingFinds;

    bool operator==(const RunTuning&) const = default;
};

}
