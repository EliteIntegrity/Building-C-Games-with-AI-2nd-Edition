// The vocabulary's finds: a find's definition, and a find as the hero
// holds it in a fight.
#pragma once
#include <string>    // std::string, for ids, names and text
#include <vector>    // std::vector, for a find's triggers and perks
#include "Perk.h"
#include "Trigger.h"

namespace rules
{

// A find's definition: what's printed on it, and what it does. A find is
// one of the first expedition's passive items. It acts at moments with its
// triggers, with the hero as Self, and changes rules with its perks, for as
// long as the hero has it and it isn't broken
struct FindDef
{
    std::string id;
    std::string name;
    std::string text;                // as it's printed, such as "Start each
                                     // fight with 6 Guard"
    std::vector<Trigger> triggers;   // what it does at moments
    std::vector<Perk> perks;         // the rules it changes
};

// One of the hero's finds in a fight
struct Find
{
    std::string id;        // its definition's id
    bool broken = false;   // whether it has broken, after which it does
                           // nothing more. Only SurviveOnce breaks a find

    bool operator==(const Find&) const = default;
};

}
