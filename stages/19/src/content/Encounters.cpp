// The reader of encounters.json, from Chapter 16, as docs/DATA.md gives it
#include <cstddef>   // std::size_t, for places in lists
#include <set>       // std::set, for the zones' fights and hard fights
#include <utility>   // std::pair, for a zone and a kind of fight
#include "Fields.h"
#include "Read.h"
#include "Words.h"

namespace content
{

namespace
{

// The fights, hard fights and bosses encounters.json has, so it can be told
// which of those a run needs it lacks. That's told only when every
// encounter's zone and kind could be read, since one that couldn't might
// have been the one it lacks
struct Found
{
    // Whether every encounter is an object whose zone and kind are each one
    // of their words
    bool judged = true;

    // The zone and kind of each fight and hard fight
    std::set<std::pair<rules::Zone, rules::PlaceKind>> fights;

    // Whether there's a boss, whatever its zone, since a boss outside the
    // deep has a problem of its own
    bool boss = false;
};

// Reads one encounter's enemies, from left to right: at least one, and no
// more than can be alive at once, each an enemy in enemies.json
void readFoes(ObjectReader& encounter, const KnownIds& known,
              rules::EncounterDef& made)
{
    const nlohmann::json* enemies =
        encounter.list("enemies", "a list of enemy ids",
                       "\"enemies\" must name at least one enemy");
    if (enemies == nullptr)
    {
        return;
    }
    if (enemies->size() > static_cast<std::size_t>(rules::MOST_ENEMIES))
    {
        encounter.note("\"enemies\" must name no more than " +
                       std::to_string(rules::MOST_ENEMIES) + " enemies");
    }
    made.enemies = encounter.ids("enemies", *enemies, known.enemies,
                                 "an enemy in enemies.json");
}

// Reads one encounter, noting what's wrong with it, and adding its zone
// and kind to what's found. The usable ids of the encounters before it are
// given, so a repeat can be told, and its own is added
rules::EncounterDef readEncounter(const nlohmann::json& value,
                                  std::set<std::string>& usableIds,
                                  const KnownIds& known, Found& found,
                                  std::vector<std::string>& notes)
{
    rules::EncounterDef made;
    ObjectReader encounter(value, "", notes);
    if (!encounter.isObject())
    {
        found.judged = false;
        return made;
    }
    encounter.onlyFields({"id", "zone", "kind", "enemies"}, "an encounter");
    made.id = encounter.id(usableIds, "an earlier encounter has the same id");
    const std::optional<rules::Zone> zone = encounter.word("zone", ZONES);
    const std::optional<rules::PlaceKind> kind =
        encounter.word("kind", ENCOUNTER_KINDS);
    made.zone = zone.value_or(made.zone);
    made.kind = kind.value_or(made.kind);

    if (!zone.has_value() || !kind.has_value())
    {
        found.judged = false;
    }
    else if (*kind == rules::PlaceKind::Boss)
    {
        // The boss is below the last level, at the bottom of the cave
        found.boss = true;
        if (*zone != rules::Zone::Deep)
        {
            encounter.note("it's a boss, so \"zone\" must be deep, not " +
                           shown(*encounter.find("zone")));
        }
    }
    else
    {
        found.fights.insert({*zone, *kind});
    }
    readFoes(encounter, known, made);
    return made;
}

}

void readEncounters(const Parsed& file, const KnownIds& known,
                    rules::Catalog& catalog, std::vector<Problem>& problems)
{
    std::set<std::string> usableIds;
    Found found;
    for (std::size_t place = 1; place <= file.value.size(); ++place)
    {
        std::vector<std::string> notes;
        const rules::EncounterDef encounter = readEncounter(
            file.value[place - 1], usableIds, known, found, notes);
        catalog.encounters[encounter.id] = encounter;
        addProblems(file, "encounters.json", place, notes, problems);
    }

    // A map may put a fight or a hard fight in any zone, and always has the
    // boss at the bottom. What's lacking comes zone by zone, each zone's
    // fight before its hard fight, and then the boss
    if (!found.judged)
    {
        return;
    }
    for (const Word<rules::Zone>& zone : ZONES)
    {
        for (const rules::PlaceKind kind :
             {rules::PlaceKind::Fight, rules::PlaceKind::HardFight})
        {
            if (found.fights.count({zone.value, kind}) == 0)
            {
                problems.push_back(Problem{
                    "encounters.json", "",
                    "has no " + wordFor(kind, ENCOUNTER_KINDS) + " in the " +
                        zone.text + " zone"});
            }
        }
    }
    if (!found.boss)
    {
        problems.push_back(Problem{"encounters.json", "", "has no boss"});
    }
}

}
