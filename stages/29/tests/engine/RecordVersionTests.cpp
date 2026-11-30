// Our own tests of the rules' version, from Chapter 22's review: a run's
// record made before the version went up is set aside before any of its
// choices is made, and never replayed, and the same choices under this
// version replay, as the golden run's record does.
#include <cstdint>   // std::uint32_t, for the runs' seeds
#include <optional>  // std::optional, for text that may not be a record
#include <string>    // std::string, for the records' text
#include "doctest/doctest.h"
#include "rules/Record.h"
#include "rules/Run.h"
#include "../contracts/DataHelpers.h"

using namespace rules;

namespace
{

// A run from the real data, with this seed, as the game starts one
Run realRun(std::uint32_t seed)
{
    const content::Content& data = realData();
    return Run(data.catalog,
               newRun(data.catalog, data.tuning.run, data.tuning.startingDeck,
                      data.tuning.startingHealth, seed, data.fingerprint));
}

}

TEST_CASE("A run saved by version 2 is set aside, never replayed")
{
    // tests/records/old holds a run's record saved by version 2, whose
    // twenty choices that version replayed, through a fight, the cards it
    // offered and a discovery
    const std::optional<Record> old = Record::fromText(
        readText(std::string(RECORDS_DIR) + "/old/run-22-version-2.txt"));
    REQUIRE(old.has_value());
    REQUIRE(old->run);
    CHECK(old->version == 2);
    CHECK(RULES_VERSION > old->version);
    CHECK(old->choices.size() == 20);

    // It's refused before any of its choices is made
    Run run = realRun(old->seed);
    CHECK_FALSE(replay(run, *old));
    CHECK(run.choices().empty());

    // and the golden run's record is the same choices under this version,
    // which replay
    const std::optional<Record> golden = Record::fromText(
        readText(std::string(RECORDS_DIR) + "/run-22.txt"));
    REQUIRE(golden.has_value());
    CHECK(golden->version == RULES_VERSION);
    CHECK(golden->choices == old->choices);
    Run again = realRun(golden->seed);
    CHECK(replay(again, *golden));
    CHECK(again.choices().size() == 20);
}
