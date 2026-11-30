#pragma once
#include <string>    // std::string, for ids, names and text
#include <vector>    // std::vector, for triggers and perks
#include "Perk.h"
#include "Trigger.h"

namespace rules
{

// A find's definition: a passive item the first expedition left behind.
// It acts through its triggers, changes rules through its perks, or both
struct FindDef
{
    std::string id;
    std::string name;
    std::string text;
    std::vector<Trigger> triggers;
    std::vector<Perk> perks;
};

}
