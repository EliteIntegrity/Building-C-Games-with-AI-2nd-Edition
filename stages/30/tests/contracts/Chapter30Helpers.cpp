// The helpers for Chapter 30's tests, as Chapter30Helpers.h gives them.
#include "Chapter30Helpers.h"
#include <cstdlib>      // std::system, to run the runner
#include <filesystem>   // std::filesystem, for the tests' folders
#include <fstream>      // std::ifstream, to read what was written
#include <iterator>     // std::istreambuf_iterator, to read a whole file
#include <sstream>      // std::istringstream, for a record's lines
#include "Chapter26Helpers.h"
#include "DataHelpers.h"
#include "RecordingSound.h"
#include "TestHelpers.h"
#include "doctest/doctest.h"
#include "game/Version.h"
#include "screen/table/CardTable.h"

using namespace rules;

std::unique_ptr<Run> finishedRun(std::uint32_t seed)
{
    const Played played = playByBot(seed);
    REQUIRE_FALSE(played.stopped);
    const content::Content& data = realData();
    auto run = std::make_unique<Run>(
        data.catalog,
        newRun(data.catalog, data.tuning.run, data.tuning.startingDeck,
               data.tuning.startingHealth, seed, data.fingerprint));
    for (const Choice& choice : played.record.choices)
    {
        REQUIRE(run->apply(choice));
    }
    const RunPhase phase = run->view().phase;
    REQUIRE((phase == RunPhase::Won || phase == RunPhase::Lost));
    return run;
}

screen::run::Expedition madeUp(std::uint32_t seed, int level,
                               const std::vector<std::string>& deck,
                               const std::vector<std::string>& finds)
{
    screen::run::Expedition made;
    made.seed = seed;
    made.version = game::VERSION;
    made.won = false;
    made.level = level;
    made.deck = deck;
    for (const std::string& id : finds)
    {
        Find find;
        find.id = id;
        made.finds.push_back(find);
    }
    return made;
}

PlayedOut playedOutAt(screen::Pace pace)
{
    Fight fight(realData().catalog,
                setupWith({"pick_swing", "pick_swing", "brace", "brace",
                           "brace"},
                          {"pale_crawler"}));
    screen::table::CardTable table(realData().catalog);
    sound::RecordingSound sound;
    table.playThrough(sound);
    table.reset();
    table.setPace(pace);
    table.update(fight, 0);

    // Pick Swing, the first card drawn, at the Pale Crawler
    REQUIRE(fight.apply(Choice::play(0, 0)));
    PlayedOut out;
    screen::table::Ms now = 0;
    table.update(fight, now);
    while (table.playing() && now < 60000)
    {
        now += 10;
        table.update(fight, now);
    }
    out.time = now;
    out.cues = sound.played();
    out.differed = !table.differences().empty();
    return out;
}

std::string emptyFolder(const std::string& name)
{
    // Taken away whole, as Node allows, rather than file by file
    const std::filesystem::path folder =
        std::filesystem::path(CHAPTER30_WORK_DIR) / name;
    std::error_code ignored;
    std::filesystem::remove_all(folder, ignored);
    std::filesystem::create_directories(folder);
    return folder.generic_string();
}

std::string fileTextAt(const std::string& path)
{
    std::ifstream file(path, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(file),
                       std::istreambuf_iterator<char>());
}

bool there(const std::string& path)
{
    return std::filesystem::is_regular_file(path);
}

RunnerSaid runnerSaying(const std::string& words, const std::string& saidFile)
{
    // The line starts with a command of no quotes, so Windows' own command
    // prompt keeps every quote after it, as a POSIX shell does
    const std::string command = "cd . && \"" + std::string(RUNNER_PROGRAM) +
                                "\" " + words + " > \"" + saidFile +
                                "\" 2>&1";
    RunnerSaid said;
    said.passed = std::system(command.c_str()) == 0;

    // A line ends with "\r\n" on Windows, where a program's output is text,
    // and with "\n" in Node, so what's said is read with "\n" alone
    for (const char c : fileTextAt(saidFile))
    {
        if (c != '\r')
        {
            said.said += c;
        }
    }
    return said;
}

std::string recordSoFar(const std::string& record, int lines)
{
    std::istringstream all(record);
    std::string line;
    std::string kept;
    for (int at = 0; at < lines && std::getline(all, line); ++at)
    {
        if (!line.empty() && line.back() == '\r')
        {
            line.pop_back();
        }
        kept += line + "\n";
    }
    return kept;
}
