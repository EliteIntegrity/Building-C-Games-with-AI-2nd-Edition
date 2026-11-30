// From Part 5's review: how the title makes out the run's save, as
// SavedRun.h says.
#include "SavedRun.h"
#include <utility>   // std::move, to keep the run that was carried on
#include "rules/Record.h"

namespace screen::run
{

namespace
{

// Whether the run is won or lost, as its View says, so there's nothing in
// it to carry on
bool over(const rules::Run& run)
{
    const rules::RunPhase phase = run.view().phase;
    return phase == rules::RunPhase::Won || phase == rules::RunPhase::Lost;
}

// What the title says of a save from another version of the rules, set
// aside, or left in place where there's no setting it aside
std::string setAsideNote(
    const rules::Record& record,
    const std::function<std::string(const std::string&)>& setAside)
{
    const std::string version = std::to_string(record.version);
    const std::string why =
        "The saved expedition was made with version " + version +
        " of the rules, and these are version " +
        std::to_string(rules::RULES_VERSION) + ", so it can't be carried on";

    // From Chapter 23, a browser keeps no save beside the run's, so there
    // it stays where it is until a new expedition saves over it
    if (!setAside)
    {
        return why + ". A new expedition will save over it.";
    }
    const std::string name = "run-" + std::to_string(record.seed) +
                             "-version-" + version + ".txt";
    const std::string problem = setAside(name);
    return problem.empty()
               ? why + ". It's kept in the saves folder as " + name +
                     ", and a new expedition starts afresh."
               : why + ", and it couldn't be set aside, so a new expedition "
                       "will save over it. " + problem;
}

}

SavedRun savedRun(
    const std::optional<std::string>& text, const rules::Catalog& catalog,
    const std::function<rules::RunSetup(std::uint32_t)>& setupFor,
    const std::function<std::string(const std::string&)>& setAside)
{
    SavedRun saved;
    if (!text.has_value())
    {
        return saved;
    }
    const std::optional<rules::Record> record = rules::Record::fromText(*text);
    if (!record.has_value() || !record->run)
    {
        saved.note = "The saved expedition can't be read, so a new one "
                     "starts afresh.";
        return saved;
    }

    // From Chapter 22's review: a run saved by another version of the
    // rules is set aside before any of its choices is made, never replayed
    // under rules it wasn't made with, and kept beside the next run's save,
    // but in a browser, which keeps no other save, as setAsideNote() says
    if (record->version != rules::RULES_VERSION)
    {
        saved.note = setAsideNote(*record, setAside);
        return saved;
    }

    // A save from other data says so, and the title offers only a new run
    rules::Run run(catalog, setupFor(record->seed));
    if (!rules::replay(run, *record))
    {
        saved.note = "The saved expedition is from another version of the "
                     "game or its data, so it can't be carried on.";
        return saved;
    }
    if (!over(run))
    {
        saved.run.emplace(std::move(run));
    }
    else
    {
        saved.finished.emplace(std::move(run));   // from Part 6's review
    }
    return saved;
}

std::vector<Expedition> withFinishedRun(const std::vector<Expedition>& log,
                                        const SavedRun& saved,
                                        const std::string& version)
{
    if (!saved.finished.has_value())
    {
        return log;
    }
    // One in the log already, whichever version of the game it names, is
    // the same expedition
    const Expedition expedition = expeditionOf(*saved.finished, version);
    for (Expedition kept : log)
    {
        kept.version = expedition.version;
        if (kept == expedition)
        {
            return log;
        }
    }
    return expedition == Expedition{} ? log
                                      : withExpedition(log, expedition);
}

}
