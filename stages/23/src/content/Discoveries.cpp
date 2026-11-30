// The reader of discoveries.json, from Chapter 16, as docs/DATA.md gives it
#include <cstddef>   // std::size_t, for places in lists
#include "Fields.h"
#include "Read.h"

namespace content
{

namespace
{

// Whether the option can always be taken: it has no outcome that needs
// silver or a card the hero might not have
bool alwaysTaken(const rules::OptionDef& option)
{
    for (const rules::Outcome& outcome : option.outcomes)
    {
        if (outcome.kind == rules::OutcomeKind::PaySilver ||
            outcome.kind == rules::OutcomeKind::LeaveCard ||
            outcome.kind == rules::OutcomeKind::MendCard)
        {
            return false;
        }
    }
    return true;
}

// Reads one discovery's options, noting what's wrong with each, and then
// that it has none that can always be taken, so the hero would be stuck.
// That's told only when it has two or three options, each of which could
// be read, since one that couldn't might have been the one
void readOptions(ObjectReader& discovery, const nlohmann::json& options,
                 const KnownIds& known, rules::DiscoveryDef& made,
                 std::vector<std::string>& notes)
{
    const bool counted = options.size() >= 2 && options.size() <= 3;
    if (!counted)
    {
        discovery.note("\"options\" must have two or three options");
    }
    bool judged = counted;
    bool taken = false;
    for (std::size_t place = 1; place <= options.size(); ++place)
    {
        const OptionRead read =
            readOption(options[place - 1], place, known, notes);
        made.options.push_back(read.option);
        judged = judged && read.readable;
        taken = taken || alwaysTaken(read.option);
    }
    if (judged && !taken)
    {
        discovery.note("it has no option without a pay_silver, leave_card "
                       "or mend_card outcome, so the hero could be stuck "
                       "there");
    }
}

// Reads one discovery, noting what's wrong with it. The usable ids of the
// discoveries before it are given, so a repeat can be told, and its own is
// added
rules::DiscoveryDef readDiscovery(const nlohmann::json& value,
                                  std::set<std::string>& usableIds,
                                  const KnownIds& known,
                                  std::vector<std::string>& notes)
{
    rules::DiscoveryDef made;
    ObjectReader discovery(value, "", notes);
    if (!discovery.isObject())
    {
        return made;
    }
    discovery.onlyFields({"id", "name", "text", "options"}, "a discovery");
    made.id = discovery.id(usableIds, "an earlier discovery has the same id");
    made.name = discovery.text("name").value_or("");

    // Only an option's text is checked against numbers, so the scene may
    // have any
    made.text = discovery.text("text").value_or("");
    const nlohmann::json* options =
        discovery.list("options", "a list of options");
    if (options != nullptr)
    {
        readOptions(discovery, *options, known, made, notes);
    }
    return made;
}

}

void readDiscoveries(const Parsed& file, const KnownIds& known,
                     rules::Catalog& catalog, std::vector<Problem>& problems)
{
    // A map may have a discovery's place anywhere it leaves to chance
    if (file.value.empty())
    {
        problems.push_back(Problem{"discoveries.json", "",
                                   "must have at least one discovery"});
        return;
    }
    std::set<std::string> usableIds;
    for (std::size_t place = 1; place <= file.value.size(); ++place)
    {
        std::vector<std::string> notes;
        const rules::DiscoveryDef discovery =
            readDiscovery(file.value[place - 1], usableIds, known, notes);
        catalog.discoveries[discovery.id] = discovery;
        addProblems(file, "discoveries.json", place, notes, problems);
    }
}

}
