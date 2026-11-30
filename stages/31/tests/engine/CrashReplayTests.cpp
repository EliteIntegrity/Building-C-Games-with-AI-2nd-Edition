// Our own tests, from Part 6's review, of runner crash beyond the
// contract's case: a log whose seed or data isn't its record's is refused,
// not replayed as another's, and a practice fight's log, begun other than
// the usual way and with a card taken back, replays as runner events
// replays its record, after the line that says where the record ends.
#include <fstream>   // std::ofstream, to write a crash log and a record
#include <string>    // std::string, for files and what's said
#include "doctest/doctest.h"
#include "game/Version.h"
#include "platform/Crash.h"
#include "rules/Fight.h"
#include "rules/SavedFight.h"
#include "rules/StarterFight.h"
#include "../contracts/Chapter30Helpers.h"
#include "../contracts/DataHelpers.h"

namespace
{

// Writes this text into the file at this path, byte for byte
void writeFile(const std::string& path, const std::string& text)
{
    std::ofstream(path, std::ios::binary) << text;
}

// A crash log of these notes, as the game writes one
std::string crashLog(std::uint64_t fingerprint, std::uint32_t seed,
                     const std::string& record)
{
    platform::CrashNotes notes;
    notes.version = game::VERSION;
    notes.fingerprint = fingerprint;
    notes.seed = seed;
    notes.record = record;
    return platform::crashLogText(notes, "an unexpected error", "", "");
}

}

TEST_CASE("runner crash refuses a log whose seed or data isn't its "
          "record's")
{
    const std::string folder = emptyFolder("crash_mixed");
    const std::string run = fileTextAt(RECORDS_DIR "/run-22.txt");
    const std::uint64_t data = realData().fingerprint;

    // The log of the run itself replays
    writeFile(folder + "/own.txt", crashLog(data, 22, run));
    CHECK(runnerSaying("crash \"" + folder + "/own.txt\"",
                       folder + "/own-said.txt")
              .passed);

    // One run's seed on another's record, or other data, is refused
    writeFile(folder + "/seed.txt", crashLog(data, 7, run));
    writeFile(folder + "/data.txt", crashLog(data ^ 1, 22, run));
    writeFile(folder + "/fight.txt",
              crashLog(data, 22, fileTextAt(RECORDS_DIR "/bats-1.txt")));
    for (const char* name : {"seed", "data", "fight"})
    {
        CAPTURE(name);
        const std::string log = folder + "/" + name + ".txt";
        const RunnerSaid said =
            runnerSaying("crash \"" + log + "\"", log + ".said");
        CHECK_FALSE(said.passed);
        CHECK(said.said.find("A crash in Wickdown") == std::string::npos);
    }
}

TEST_CASE("runner crash replays a practice fight begun against another foe, "
          "with a card taken back, as runner events replays its record")
{
    const std::string folder = emptyFolder("crash_practice_taken_back");
    const content::Content& data = realData();
    rules::FightStart start;
    start.foe = rules::Foe::DripBats;
    rules::Fight fight(data.catalog,
                       rules::starterFight(start, data.catalog,
                                           data.tuning.startingDeck,
                                           data.tuning.startingHealth, 9));
    REQUIRE(fight.apply(rules::Choice::endTurn()));
    REQUIRE((fight.apply(rules::Choice::play(0, 0)) ||
             fight.apply(rules::Choice::play(0, rules::NO_TARGET))));
    REQUIRE(fight.choices().size() == 2);
    REQUIRE(fight.takeBack());
    REQUIRE(fight.choices().size() == 1);

    // Its record so far, as the game saves a practice fight's
    rules::SavedFight saved;
    saved.start = start;
    saved.record.fingerprint = data.fingerprint;
    saved.record.seed = fight.seed();
    saved.record.choices = fight.choices();
    writeFile(folder + "/record.txt", saved.toText());
    writeFile(folder + "/crash.txt",
              crashLog(data.fingerprint, fight.seed(), saved.toText()));
    const RunnerSaid events = runnerSaying(
        "events \"" + folder + "/record.txt\"", folder + "/events.txt");
    REQUIRE(events.passed);
    const RunnerSaid crashed = runnerSaying(
        "crash \"" + folder + "/crash.txt\"", folder + "/crash-said.txt");
    CHECK(crashed.passed);
    CHECK(crashed.said ==
          std::string("A crash in Wickdown ") + game::VERSION +
              ", at seed 9: an unexpected error\nThe record ends at the "
              "last choice made before the error, choice 1\n" +
              events.said);
}
