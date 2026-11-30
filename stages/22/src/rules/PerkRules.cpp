// What each perk changes, as PerkRules.h says: the amounts of the hero's
// perks, the Dark's extra damage, what the Dim shows, and the saving find.
#include "PerkRules.h"
#include <cstddef>   // std::size_t, for places in the hero's finds
#include <string>    // std::string, for the id a Perk part names
#include <vector>    // std::vector, for a holder's perks and a hit's parts

namespace rules
{

namespace
{

// The sum of the amounts of the perks of this kind among these, and in how
// many of them it's found, added to what's counted so far
void count(const std::vector<Perk>& perks, PerkKind kind, int& amount,
           int& found)
{
    for (const Perk& perk : perks)
    {
        if (perk.kind == kind)
        {
            amount += perk.amount;
            ++found;
        }
    }
}

// The amounts of the hero's perks of this kind, and how many there are
void countPerks(const FightState& state, const Catalog& catalog,
                PerkKind kind, int& amount, int& found)
{
    amount = 0;
    found = 0;
    for (const Find& find : state.finds)
    {
        const FindDef* def = catalog.findFind(find.id);
        if (def != nullptr && !find.broken)
        {
            count(def->perks, kind, amount, found);
        }
    }
    for (const Card& gear : state.inPlay)
    {
        const CardDef* def = catalog.findCard(gear.id);
        if (def != nullptr)
        {
            count(def->perks, kind, amount, found);
        }
    }
}

}

int perkAmount(const FightState& state, const Catalog& catalog,
               PerkKind kind)
{
    int amount = 0;
    int found = 0;
    countPerks(state, catalog, kind, amount, found);
    return amount;
}

bool hasPerk(const FightState& state, const Catalog& catalog, PerkKind kind)
{
    int amount = 0;
    int found = 0;
    countPerks(state, catalog, kind, amount, found);
    return found > 0;
}

std::vector<Part> darkParts(const FightState& state, const Catalog& catalog,
                            int attacker, int target)
{
    if (state.light != 0)
    {
        return {};
    }

    // IgnoreDarkDamage keeps the Dark's own extra off the hero
    std::vector<Part> parts;
    if (attacker != HERO)
    {
        if (target == HERO &&
            !hasPerk(state, catalog, PerkKind::IgnoreDarkDamage))
        {
            parts.push_back(Part{PartKind::Dark, DARK_EXTRA_DAMAGE});
        }
        return parts;
    }

    // DarkHitsHarder adds to every hit the hero makes, even on the hero, a
    // part for each perk, named by the find or the Gear card that has it. A
    // perk that would add nothing has no part
    const auto addPerks = [&parts](const std::vector<Perk>& perks,
                                   const std::string& id)
    {
        for (const Perk& perk : perks)
        {
            if (perk.kind == PerkKind::DarkHitsHarder && perk.amount != 0)
            {
                parts.push_back(
                    Part{PartKind::Perk, perk.amount, Status::Might, id});
            }
        }
    };
    for (const Find& find : state.finds)
    {
        const FindDef* def = catalog.findFind(find.id);
        if (def != nullptr && !find.broken)
        {
            addPerks(def->perks, find.id);
        }
    }
    for (const Card& gear : state.inPlay)
    {
        const CardDef* def = catalog.findCard(gear.id);
        if (def != nullptr)
        {
            addPerks(def->perks, gear.id);
        }
    }
    return parts;
}

bool seesInFullInDim(const FightState& state, const Catalog& catalog)
{
    return hasPerk(state, catalog, PerkKind::SeeIntentionsInDim);
}

int savingFind(const FightState& state, const Catalog& catalog)
{
    for (std::size_t place = 0; place < state.finds.size(); ++place)
    {
        const Find& find = state.finds[place];
        const FindDef* def = catalog.findFind(find.id);
        if (def == nullptr || find.broken)
        {
            continue;
        }
        for (const Perk& perk : def->perks)
        {
            if (perk.kind == PerkKind::SurviveOnce)
            {
                return static_cast<int>(place);
            }
        }
    }
    return -1;
}

}
