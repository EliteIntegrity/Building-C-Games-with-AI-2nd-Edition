// The helpers for Chapter 31's tests of the supplies, as Chapter31Helpers.h
// says: their catalog and runs, and the golden records a choice at a time.
#include "Chapter31Helpers.h"
#include <algorithm>   // std::find, for a card among the supplies
#include <fstream>     // std::ifstream, to read the records and the steps
#include <optional>    // std::optional, for a saved fight read back
#include <sstream>     // std::istringstream and std::ostringstream, for text
#include "doctest/doctest.h"
#include "rules/Record.h"
#include "rules/SavedFight.h"
#include "rules/StarterFight.h"
#include "Chapter16Helpers.h"
#include "DataHelpers.h"

using namespace rules;

namespace
{

// The whole of the file at this path, or "" if there's none
std::string fileText(const std::string& path)
{
    std::ifstream file(path, std::ios::binary);
    std::ostringstream text;
    text << file.rdbuf();
    return text.str();
}

}

Choice keepingSupplies(const Fight& fight)
{
    const FightView view = fight.view();
    for (int card = 0; card < static_cast<int>(view.hand.size()); ++card)
    {
        const int number = view.hand[static_cast<std::size_t>(card)].number;
        if (std::find(view.supplies.begin(), view.supplies.end(), number) !=
            view.supplies.end())
        {
            continue;
        }
        for (int target = NO_TARGET;
             target < static_cast<int>(view.enemies.size()); ++target)
        {
            if (fight.canApply(Choice::play(card, target)))
            {
                return Choice::play(card, target);
            }
        }
    }
    return Choice::endTurn();
}

const Catalog& suppliesCatalog()
{
    static const Catalog catalog =
        withOnlyOffered(chapter16Catalog(), {"lamp_oil", "flare", "long_pick"});
    return catalog;
}

RunSetup suppliesSetup(const std::vector<std::string>& pack)
{
    RunSetup setup = runSetupWith(lineMap());
    setup.pack = pack;
    return setup;
}

void fightKeepingSupplies(Run& run)
{
    REQUIRE(run.state().phase == RunPhase::Fight);
    REQUIRE(run.fight() != nullptr);
    for (int made = 0; made < 1000; ++made)
    {
        if (run.state().phase != RunPhase::Fight)
        {
            return;
        }
        REQUIRE(run.apply(keepingSupplies(*run.fight())));
    }
    FAIL("The run's fight didn't end in 1,000 choices");
}

Run atFirstOffer(const std::vector<std::string>& pack)
{
    const RunSetup setup = suppliesSetup(pack);
    REQUIRE(checkRunSetup(suppliesCatalog(), setup) == "");
    Run run(suppliesCatalog(), setup);
    REQUIRE(run.apply(Choice::path(BOSS_COLUMN)));
    fightKeepingSupplies(run);
    REQUIRE(run.state().phase == RunPhase::Reward);
    REQUIRE(run.state().offer.size() == 3);
    return run;
}

int placeOf(const std::vector<std::string>& ids, const std::string& id)
{
    for (std::size_t place = 0; place < ids.size(); ++place)
    {
        if (ids[place] == id)
        {
            return static_cast<int>(place);
        }
    }
    return -1;
}

std::string hexOf(std::uint64_t hash)
{
    const char* digits = "0123456789abcdef";
    std::string text(16, '0');
    for (auto place = text.rbegin(); place != text.rend(); ++place)
    {
        *place = digits[hash % 16];
        hash /= 16;
    }
    return text;
}

std::vector<std::string> replayedHashes(const std::string& name)
{
    const content::Content& data = realData();
    const std::optional<SavedFight> saved = SavedFight::fromText(
        fileText(std::string(RECORDS_DIR) + "/" + name));
    REQUIRE_MESSAGE(saved.has_value(), "tests/records/", name,
                    " is missing, or isn't a record");
    const Record& record = saved->record;
    std::vector<std::string> hashes;
    if (record.run)
    {
        Run run(data.catalog,
                newRun(data.catalog, data.tuning.run, data.tuning.startingDeck,
                       data.tuning.startingHealth, record.seed,
                       data.fingerprint));
        hashes.push_back(hexOf(run.hash()));
        for (const Choice& choice : record.choices)
        {
            REQUIRE(run.apply(choice));
            hashes.push_back(hexOf(run.hash()));
        }
        return hashes;
    }

    // As the runner sets a saved fight up: as the save says it began, or
    // else against the foe the file's name starts with, or the Pale Crawler
    FightStart start = saved->start.value_or(FightStart{});
    if (!saved->start.has_value())
    {
        start.foe = foeOfRecordFile(name).value_or(Foe::PaleCrawler);
    }
    Fight fight(data.catalog,
                starterFight(start, data.catalog, data.tuning.startingDeck,
                             data.tuning.startingHealth, record.seed));
    hashes.push_back(hexOf(fight.hash()));
    for (const Choice& choice : record.choices)
    {
        REQUIRE(fight.apply(choice));
        hashes.push_back(hexOf(fight.hash()));
    }
    return hashes;
}

std::vector<std::string> savedHashes(const std::string& name)
{
    std::istringstream lines(fileText(std::string(RECORDS_DIR) +
                                      "/../contracts/Chapter31Steps.txt"));
    std::vector<std::string> hashes;
    std::string line;
    while (std::getline(lines, line))
    {
        if (!line.empty() && line.back() == '\r')
        {
            line.pop_back();
        }
        std::istringstream words(line);
        std::string file;
        std::size_t made = 0;
        std::string hash;
        if (line.empty() || line[0] == '#' ||
            !(words >> file >> made >> hash) || file != name)
        {
            continue;
        }
        CHECK(made == hashes.size());
        hashes.push_back(hash);
    }
    return hashes;
}
