#pragma once
#include <string>    // std::string, for the starting deck's ids
#include <vector>    // std::vector, for the starting deck
#include "Map.h"

namespace rules
{

// The numbers a run is made with, from tuning.json. Any the file leaves
// out keep the design's numbers here, and Chapter 27's balance runs tune
// them all
struct RunTuning
{
    int startingHealth = 50;
    std::vector<std::string> startingDeck;   // card ids
    int startingLamp = 6;      // the lamp's level, which each fight starts at
    int lampFall = 0;          // the levels the lamp loses as the caver first
                               // reaches the middle, and again the deep
    int startingSilver = 0;
    int fightSilverLeast = 10;   // silver after a fight, from this...
    int fightSilverMost = 20;    // ...to this, by chance
    int hardSilverLeast = 25;    // and after a hard fight
    int hardSilverMost = 35;
    int cacheSilver = 50;        // a cache's, once the hero has every find
    int rewardCards = 3;         // the cards offered after a fight
    int restHeal = 15;
    int commonPrice = 50;        // the trader's prices
    int uncommonPrice = 75;
    int rarePrice = 150;
    int findPrice = 150;
    int removePrice = 75;        // for leaving a card behind
    int commonOdds = 60;         // in each hundred cards offered, how many
    int uncommonOdds = 37;       // are of each rarity
    int rareOdds = 3;
    PlaceWeights places;
};

}
