// The readers of triggers and perks, which a gear card, an enemy and a find
// share, as docs/DATA.md gives them
#include <cstddef>   // std::size_t, for places and for counting notes
#include "Fields.h"
#include "Read.h"
#include "Words.h"

namespace content
{

namespace
{

// Reads the trigger at this place, from 1, in its list, noting what's wrong
// with it after "trigger 2: ", and with its effects after "trigger 2,
// effect 1: ". Its effects have no chosen enemy, as a move's haven't
rules::Trigger readTrigger(const nlohmann::json& value, std::size_t place,
                           const std::set<std::string>* cardIds,
                           std::vector<std::string>& notes)
{
    const std::string name = "trigger " + std::to_string(place);
    rules::Trigger made;
    ObjectReader trigger(value, name + ": ", notes);
    if (!trigger.isObject())
    {
        return made;
    }
    trigger.onlyFields({"moment", "effects"}, "a trigger");
    made.moment = trigger.word("moment", MOMENTS).value_or(made.moment);
    readEffects(trigger.list("effects", "a list of effects",
                             "\"effects\" must have at least one effect"),
                name + ", ", false, cardIds, made.effects, notes);
    return made;
}

// Whether a perk of this kind has an amount
bool hasAmount(rules::PerkKind kind)
{
    return kind == rules::PerkKind::DarkHitsHarder ||
           kind == rules::PerkKind::MapSight;
}

// Reads the perk at this place, from 1, in its list, noting what's wrong
// with it after "perk 1: ". A find's may be any of the five, and a gear
// card's only the first three. When its kind isn't one of those, its amount
// isn't judged
rules::Perk readPerk(const nlohmann::json& value, std::size_t place,
                     bool onFind, std::vector<std::string>& notes)
{
    rules::Perk made;
    ObjectReader perk(value, "perk " + std::to_string(place) + ": ", notes);
    if (!perk.isObject())
    {
        return made;
    }
    perk.onlyFields({"kind", "amount"}, "a perk");
    const std::optional<rules::PerkKind> kind =
        onFind ? perk.word("kind", FIND_PERKS) : perk.word("kind", CARD_PERKS);
    if (!kind.has_value())
    {
        return made;
    }
    made.kind = *kind;
    if (hasAmount(*kind))
    {
        made.amount = perk.number("amount", 1, MOST_NUMBER).value_or(0);
    }
    else if (perk.find("amount") != nullptr)
    {
        perk.note("\"amount\" isn't a field of " +
                  aOrAn(wordFor(*kind, FIND_PERKS)) + " perk");
    }
    return made;
}

}

bool readTriggers(const nlohmann::json* list,
                  const std::set<std::string>* cardIds,
                  std::vector<rules::Trigger>& triggers,
                  std::vector<std::string>& notes)
{
    if (list == nullptr)
    {
        return false;
    }
    const std::size_t before = notes.size();
    for (std::size_t place = 1; place <= list->size(); ++place)
    {
        triggers.push_back(
            readTrigger((*list)[place - 1], place, cardIds, notes));
    }
    return notes.size() == before;
}

bool readPerks(const nlohmann::json* list, bool onFind,
               std::vector<rules::Perk>& perks,
               std::vector<std::string>& notes)
{
    if (list == nullptr)
    {
        return false;
    }
    const std::size_t before = notes.size();
    for (std::size_t place = 1; place <= list->size(); ++place)
    {
        perks.push_back(readPerk((*list)[place - 1], place, onFind, notes));
    }
    return notes.size() == before;
}

}
