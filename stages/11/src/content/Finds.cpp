// The reader of finds.json, as docs/DATA.md gives it
#include <cstddef>   // std::size_t, for places in lists
#include "Fields.h"
#include "Read.h"

namespace content
{

namespace
{

// Reads one find, noting what's wrong with it. The usable ids of the finds
// before it are given, so a repeat can be told, and its own is added
rules::FindDef readFind(const nlohmann::json& value,
                        std::set<std::string>& usableIds,
                        const std::set<std::string>* cardIds,
                        std::vector<std::string>& notes)
{
    rules::FindDef made;
    ObjectReader find(value, "", notes);
    if (!find.isObject())
    {
        return made;
    }
    find.onlyFields({"id", "name", "text", "triggers", "perks"}, "a find");
    made.id = find.id(usableIds, "an earlier find has the same id");
    made.name = find.text("name").value_or("");
    const std::optional<std::string> text = find.text("text");
    made.text = text.value_or("");

    // Its triggers act with the hero as Self, and it may have any of the
    // five perks. Either may be left out, for none
    const nlohmann::json* triggers =
        find.optionalList("triggers", "a list of triggers");
    const bool triggersFine =
        find.find("triggers") == nullptr ||
        readTriggers(triggers, cardIds, made.triggers, notes);
    const nlohmann::json* perks = find.optionalList("perks", "a list of perks");
    const bool perksFine = find.find("perks") == nullptr ||
                           readPerks(perks, true, made.perks, notes);

    // One with neither would never do anything. A list that isn't one is
    // a problem of its own, so then it isn't told
    if (find.leftOutOrEmpty("triggers") && find.leftOutOrEmpty("perks"))
    {
        find.note("it has no triggers and no perks, so it would never do "
                  "anything");
    }

    // A mistake in the text or anything it's compared with would make them
    // disagree too, so they're compared only when all are otherwise fine
    if (text.has_value() && triggersFine && perksFine)
    {
        checkText(*text, {}, made.triggers, made.perks, notes);
    }
    return made;
}

}

void readFinds(const Parsed& file, const std::set<std::string>* cardIds,
               rules::Catalog& catalog, std::vector<Problem>& problems)
{
    std::set<std::string> usableIds;
    for (std::size_t place = 1; place <= file.value.size(); ++place)
    {
        std::vector<std::string> notes;
        const rules::FindDef find =
            readFind(file.value[place - 1], usableIds, cardIds, notes);
        catalog.finds[find.id] = find;
        addProblems(file, "finds.json", place, notes, problems);
    }
}

}
