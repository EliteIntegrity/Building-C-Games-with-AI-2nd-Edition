// From Part 5's review, split from main.cpp: how a saved fight is replayed
// with the data files, as FightReplay.h says.
#include "FightReplay.h"
#include <cstddef>   // std::size_t, for places in a path
#include <cstdio>    // std::fprintf, for why a fight can't be replayed
#include "RunsFile.h"
#include "rules/Record.h"
#include "rules/SavedFight.h"

namespace runner
{

namespace
{

// How the fight a replay of this saved fight's file plays began: as the
// save says, or else with the starting deck and no find. Its foe is the
// one it was named, or else the one the save says, or else the one the
// file's name starts with, as the game names them, or else the Pale Crawler
rules::FightStart replayStart(const std::string& path,
                              std::optional<rules::Foe> named,
                              const rules::SavedFight& saved)
{
    rules::FightStart start = saved.start.value_or(rules::FightStart{});
    if (named.has_value())
    {
        start.foe = *named;
    }
    else if (!saved.start.has_value())
    {
        // The file's name is what comes after its last folder, if it has
        // any
        const std::size_t slash = path.find_last_of("/\\");
        const std::string name =
            slash == std::string::npos ? path : path.substr(slash + 1);
        start.foe =
            rules::foeOfRecordFile(name).value_or(rules::Foe::PaleCrawler);
    }
    return start;
}

}

// The game's fight from how it began and this seed, with the deck and the
// health from the data files
rules::FightSetup gameFight(const rules::FightStart& start,
                            const content::Content& data, std::uint32_t seed)
{
    return rules::starterFight(start, data.catalog, data.tuning.startingDeck,
                               data.tuning.startingHealth, seed);
}

// The saved fight in this file, replayed in the game's fight as it began,
// with the record's seed, against the foe named, if one is. Nothing, and
// why on stderr, if the file can't be read, isn't a saved fight or a
// record, is from another version of the rules, or its fight can't start,
// or from Part 5's review, if it says nothing of its data, or another's
std::optional<Replayed> replayFrom(const content::Content& data,
                                   const std::string& path,
                                   std::optional<rules::Foe> named)
{
    const std::optional<std::string> text = fileText(path);
    if (!text.has_value())
    {
        std::fprintf(stderr, "Couldn't read %s\n", path.c_str());
        return std::nullopt;
    }
    return replayText(data, path, *text, named);
}

std::optional<Replayed> replayText(const content::Content& data,
                                   const std::string& path,
                                   const std::string& text,
                                   std::optional<rules::Foe> named)
{
    const std::optional<rules::SavedFight> saved =
        rules::SavedFight::fromText(text);
    if (!saved.has_value())
    {
        std::fprintf(stderr, "%s isn't a saved fight or a record\n",
                     path.c_str());
        return std::nullopt;
    }
    const rules::Record& record = saved->record;
    if (record.version != rules::RULES_VERSION)
    {
        std::fprintf(stderr,
                     "%s was made with version %d of the rules, and these "
                     "are version %d\n",
                     path.c_str(), record.version, rules::RULES_VERSION);
        return std::nullopt;
    }

    // From Part 5's review, the data's fingerprint is a fight's version's
    // other part too, so one saved before a card was retuned can't be
    // replayed with the data as it is, and one that says nothing of its
    // data, as a fight saved before then doesn't, can't be replayed at all
    if (record.fingerprint == 0)
    {
        std::fprintf(stderr,
                     "%s says nothing of the data files it was played with, "
                     "as a fight saved before fights said so doesn't, so it "
                     "can't be replayed\n",
                     path.c_str());
        return std::nullopt;
    }
    if (record.fingerprint != data.fingerprint)
    {
        std::fprintf(stderr,
                     "%s was saved with other data files, whose fingerprint "
                     "is %016llx, and these data files' is %016llx\n",
                     path.c_str(),
                     static_cast<unsigned long long>(record.fingerprint),
                     static_cast<unsigned long long>(data.fingerprint));
        return std::nullopt;
    }

    const rules::FightStart start = replayStart(path, named, *saved);
    const rules::FightSetup setup = gameFight(start, data, record.seed);
    const std::string problem = rules::checkSetup(data.catalog, setup);
    if (!problem.empty())
    {
        std::fprintf(stderr, "Couldn't start the fight: %s\n",
                     problem.c_str());
        return std::nullopt;
    }
    Replayed replayed{rules::Fight(data.catalog, setup), start.foe};
    replayed.allowed = rules::replay(replayed.fight, record);
    replayed.made = record.choices.size();
    return replayed;
}

}
