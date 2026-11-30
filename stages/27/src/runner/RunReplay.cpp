// How the runner replays a run's save, as RunReplay.h says.
#include "RunReplay.h"
#include <cstddef>   // std::size_t, for counting choices
#include <cstdio>    // std::printf and std::fprintf, for the report
#include "rules/Record.h"

namespace runner
{

std::optional<rules::Run> replayedRun(const content::Content& data,
                                      const std::string& path,
                                      const std::string& text)
{
    const std::optional<rules::Record> record = rules::Record::fromText(text);
    if (!record.has_value() || !record->run)
    {
        std::fprintf(stderr,
                     "%s isn't a run's save. \"runner replay\" replays a "
                     "fight's\n",
                     path.c_str());
        return std::nullopt;
    }
    if (record->version != rules::RULES_VERSION)
    {
        std::fprintf(stderr,
                     "%s was made with version %d of the rules, and these "
                     "are version %d\n",
                     path.c_str(), record->version, rules::RULES_VERSION);
        return std::nullopt;
    }

    // The data's fingerprint is the version's other part, so a run saved
    // before a card was retuned can't be replayed with the data as it is
    if (record->fingerprint != data.fingerprint)
    {
        std::fprintf(stderr,
                     "%s was saved with other data files, whose fingerprint "
                     "is %016llx, and these data files' is %016llx\n",
                     path.c_str(),
                     static_cast<unsigned long long>(record->fingerprint),
                     static_cast<unsigned long long>(data.fingerprint));
        return std::nullopt;
    }

    const rules::RunSetup setup =
        rules::newRun(data.catalog, data.tuning.run, data.tuning.startingDeck,
                      data.tuning.startingHealth, record->seed,
                      data.fingerprint);
    const std::string problem = rules::checkRunSetup(data.catalog, setup);
    if (!problem.empty())
    {
        std::fprintf(stderr, "Couldn't start the run: %s\n", problem.c_str());
        return std::nullopt;
    }
    rules::Run run(data.catalog, setup);
    if (!rules::replay(run, *record))
    {
        const std::size_t refused = run.choices().size() + 1;
        std::fprintf(stderr, "The run refused choice %zu of %zu in %s\n",
                     refused, record->choices.size(), path.c_str());
        return std::nullopt;
    }
    return run;
}

int replayRun(const content::Content& data, const std::string& path,
              const std::string& text)
{
    const std::optional<rules::Run> run = replayedRun(data, path, text);
    if (!run.has_value())
    {
        return 1;
    }
    std::printf("%016llx\n", static_cast<unsigned long long>(run->hash()));
    return 0;
}

}
