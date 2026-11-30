// The runner: plays fights without a window, through the same front as the
// game, with the cards, enemies and finds from the data files in data/. It
// has three commands for fights, each against the foe it's named, as
// rules::foeName() names them, crawler, bats, worm or mother, and from
// Chapter 19 one for runs, from Chapter 26 batches of runs the bot plays,
// and from Chapter 27 a batch's numbers, and two batches judged:
//
//     runner [foe]                   starts the game's fight against the
//                                    foe, or else the Pale Crawler, with
//                                    the starting deck, no find and the
//                                    seed DEMO_SEED, ends three turns, and
//                                    prints every event
//     runner replay <record> [foe]   replays a saved fight, such as one the
//                                    game saved, or a record on its own,
//                                    and prints the fight's final hash
//     runner events <record> [foe]   replays a saved fight as far as its
//                                    choices go, such as the record so far
//                                    that the dev screen saves, and prints
//                                    every event, and then how the fight
//                                    stands; from Part 5's review, either
//                                    with the data in another folder too,
//                                    named last, with --data <folder>
//     runner run <save> [--data <folder>]
//                                    replays a run's save, such as the
//                                    run.txt the game saves after every
//                                    choice, and prints the run's hash,
//                                    as RunReplay.h says, from Chapter 26
//                                    with the data in another folder too
//     runner batch <runs> <first seed> <folder> [options]
//                                    plays runs with the bot, as Batch.h
//                                    says
//     runner show <record> [--data <folder>]
//                                    from the end of Chapter 26, shows a
//                                    run's record as a player sees it at
//                                    its end, and its choices, as Show.h
//                                    says
//     runner numbers <folder> [--data <folder>]
//                                    from Chapter 27, counts a batch's
//                                    numbers into numbers.txt, as
//                                    Numbers.h says
//     runner compare <first folder> <second folder>
//                                    from Chapter 27, judges two batches
//                                    of the same seeds, as Compare.h says
//     runner crash <crash log> [--data <folder>]
//                                    from Chapter 30, says what a crash
//                                    log the game left says of its error,
//                                    and replays its record so far, as
//                                    show does a run's and events a
//                                    practice fight's, as docs/SHIP.md
//                                    says
//
// A save says how its fight began, as rules/SavedFight.h shows: its foe,
// its deck and its finds. A record on its own says none of that, and is
// played with the starting deck and no find. Unless it's named, the foe is
// the one the save says, or else the one the file's name starts with, as
// the game names them, or else the Pale Crawler. From Part 5's review, a
// fight's record says which data it was played with, as a run's does, and
// is replayed only with that data.
//
// The game saves a fight once it's over, so a replay whose choices run out
// first says so, and prints no hash. The dev screen saves the record so far,
// whose fight is usually still going, and the events command replays that
// to show what happened. Each event is printed as rules::eventLine() writes
// it, with the parts of each hit and Guard. If the data files have
// problems, the runner prints them all and stops, as Data.h says
#include <cstddef>   // std::size_t, for counting choices
#include <cstdint>   // std::uint32_t, for the seed
#include <cstdio>    // std::printf and std::fprintf, for the report
#include <fstream>   // std::ifstream, to read a record file
#include <iterator>  // std::istreambuf_iterator, to read a whole file
#include <optional>  // std::optional, for a file that can't be read
#include <string>    // std::string and std::to_string, for the report
#include <vector>    // std::vector, for the command's words
#include "Batch.h"
#include "Compare.h"
#include "CrashLog.h"
#include "content/Load.h"
#include "Data.h"
#include "FightReplay.h"
#include "Numbers.h"
#include "RunReplay.h"
#include "Show.h"
#include "rules/Catalog.h"
#include "rules/Choice.h"
#include "rules/Describe.h"
#include "rules/Event.h"
#include "rules/Fight.h"
#include "rules/StarterFight.h"

namespace
{

// How many turns the runner ends when it's given no command
constexpr int TURNS = 3;

// The seed of the fight the runner plays when it's given no command: the
// first fight's, as the golden record in tests/records has it
constexpr std::uint32_t DEMO_SEED = 7;

// What the runner says when a replay may be against the wrong foe
constexpr const char* OTHER_FOE =
    "If the record's fight was against another foe, name the foe after the "
    "record\n";

// What the runner was asked to do
struct Command
{
    bool replay = false;              // or play three turns
    bool events = false;              // for a replay: print every event
    bool run = false;                 // to replay a run's save instead
    bool show = false;                // for a run's save: to show it
    bool crash = false;               // from Chapter 30: for a crash log
    std::string record;               // the record file to replay
    std::optional<rules::Foe> foe;    // whom the fight is against, if named
    std::string data = DATA_DIR;      // from Chapter 26, for a run's save:
                                      // the data files' folder
};

// The command these words make, as the comment at the top says, or nothing
// if they make none
std::optional<Command> commandIn(const std::vector<std::string>& words)
{
    Command command;
    if (!words.empty() &&
        (words[0] == "run" || words[0] == "show" || words[0] == "crash"))
    {
        // A run's save says all a run needs, so it names no foe, but from
        // Chapter 26 it may name the data files' folder
        const bool data = words.size() == 4 && words[2] == "--data";
        if (words.size() != 2 && !data)
        {
            return std::nullopt;
        }
        command.run = words[0] != "crash";
        command.show = words[0] == "show";
        command.crash = words[0] == "crash";
        command.record = words[1];
        command.data = data ? words[3] : command.data;
        return command;
    }
    std::size_t foeAt = 0;
    std::size_t count = words.size();   // the words before any --data
    if (!words.empty() && (words[0] == "replay" || words[0] == "events"))
    {
        if (words.size() < 2)
        {
            return std::nullopt;
        }
        command.replay = true;
        command.events = words[0] == "events";
        command.record = words[1];
        foeAt = 2;

        // From Part 5's review, the data files' folder may be named last
        if (count >= 4 && words[count - 2] == "--data")
        {
            command.data = words[count - 1];
            count -= 2;
        }
    }
    if (count > foeAt + 1)
    {
        return std::nullopt;
    }
    if (count == foeAt + 1)
    {
        const std::optional<rules::Foe> foe = rules::foeNamed(words[foeAt]);
        if (!foe.has_value())
        {
            return std::nullopt;
        }
        command.foe = *foe;
    }
    return command;
}

// Prints every event of the fight, one to a line, as rules::eventLine()
// writes it: with the Guard a hit took, the card, the status and the pile,
// for the events that have them, and where each hit and Guard came from,
// with its parts
void printEvents(const rules::Fight& fight)
{
    for (const rules::Event& event : fight.events())
    {
        std::printf("%s\n", rules::eventLine(event).c_str());
    }
}

// The whole of a file, or nothing if it can't be read
std::optional<std::string> readFile(const std::string& path)
{
    std::ifstream file(path, std::ios::binary);
    if (!file)
    {
        return std::nullopt;
    }
    return std::string(std::istreambuf_iterator<char>(file),
                       std::istreambuf_iterator<char>());
}

// Ends three turns of the game's fight against the foe with DEMO_SEED, then
// prints every event. Returns 1 if the fight can't start or refuses a
// choice
int playDemo(const content::Content& data, rules::Foe foe)
{
    rules::FightStart start;
    start.foe = foe;
    const rules::FightSetup setup = runner::gameFight(start, data, DEMO_SEED);
    const std::string problem = rules::checkSetup(data.catalog, setup);
    if (!problem.empty())
    {
        std::fprintf(stderr, "Couldn't start the fight: %s\n",
                     problem.c_str());
        return 1;
    }

    rules::Fight fight(data.catalog, setup);
    for (int turn = 1; turn <= TURNS; ++turn)
    {
        if (!fight.apply(rules::Choice::endTurn()))
        {
            std::fprintf(stderr, "The fight refused to end turn %d\n",
                         fight.view().turn);
            return 1;
        }
    }
    printEvents(fight);
    return 0;
}

// Says on stderr which choice a replay's fight refused. The choices before
// it were all allowed. A record on its own doesn't say whom its fight was
// against, so the foe may be wrong
void sayRefused(const runner::Replayed& replayed, const std::string& path)
{
    const std::size_t refused = replayed.fight.choices().size() + 1;
    std::fprintf(stderr,
                 "The fight against %s refused choice %zu of %zu in %s\n%s",
                 rules::foeName(replayed.foe).c_str(), refused, replayed.made,
                 path.c_str(), OTHER_FOE);
}

// Replays the saved fight in this file, as replayFrom() does, and prints the
// fight's hash as the golden hash files keep it: 16 hexadecimal digits, in
// lower case. Returns 1, and says why on stderr, if replayFrom() can't
// replay it, the fight refuses a choice, or the choices run out before the
// fight is over
int replayFile(const content::Content& data, const std::string& path,
               std::optional<rules::Foe> named)
{
    const std::optional<runner::Replayed> replayed =
        runner::replayFrom(data, path, named);
    if (!replayed.has_value())
    {
        return 1;
    }
    if (!replayed->allowed)
    {
        sayRefused(*replayed, path);
        return 1;
    }

    // The game saves a fight once it's over, so one whose choices run out
    // first is no fight the game finished, at least not as it's played
    // here, and its hash would prove nothing
    if (!replayed->fight.view().over)
    {
        std::fprintf(stderr,
                     "The fight against %s was still going when the %zu "
                     "choice%s in %s ran out\n%s",
                     rules::foeName(replayed->foe).c_str(), replayed->made,
                     replayed->made == 1 ? "" : "s", path.c_str(),
                     OTHER_FOE);
        return 1;
    }
    std::printf("%016llx\n",
                static_cast<unsigned long long>(replayed->fight.hash()));
    return 0;
}

// Prints every event of this fight replayed from the file at this path,
// as far as its choices go, and then how the fight stands: won or lost,
// with its hash, or still going. Returns 1, having said why on stderr, if
// it couldn't be replayed, or the fight refused a choice, after the events
// up to that choice
int eventsOfReplayed(const std::optional<runner::Replayed>& replayed,
                     const std::string& path)
{
    if (!replayed.has_value())
    {
        return 1;
    }
    printEvents(replayed->fight);
    if (!replayed->allowed)
    {
        sayRefused(*replayed, path);
        return 1;
    }

    const rules::FightView view = replayed->fight.view();
    const std::size_t made = replayed->made;
    if (view.over)
    {
        std::printf("The fight against %s was %s, with the hash %016llx\n",
                    rules::foeName(replayed->foe).c_str(),
                    view.won ? "won" : "lost",
                    static_cast<unsigned long long>(replayed->fight.hash()));
    }
    else
    {
        std::printf("The fight against %s is still going after %zu "
                    "choice%s\n",
                    rules::foeName(replayed->foe).c_str(), made,
                    made == 1 ? "" : "s");
    }
    return 0;
}

// Replays the saved fight in this file as far as its choices go, as
// replayFrom() does, and prints every event, and then how the fight stands:
// won or lost, with its hash, or still going. Returns 1, and says why on
// stderr, if replayFrom() can't replay it, or the fight refuses a choice,
// after the events up to that choice
int eventsOf(const content::Content& data, const std::string& path,
             std::optional<rules::Foe> named)
{
    return eventsOfReplayed(runner::replayFrom(data, path, named), path);
}

// From Chapter 30: says what the crash log in this file says of its error,
// on a line of its own, and then replays its record so far: a run's as
// "runner show" shows one, and a practice fight's as "runner events"
// prints one, returning what they return. With none in play, it says so,
// and from Part 6's review, with one, it says first that the record ends
// at the last choice before the error. Returns 1, and says why on stderr,
// if the file can't be read or isn't a crash log, or from Part 6's review
// if its seed or data isn't its record's
int crashOf(const content::Content& data, const std::string& path)
{
    const std::optional<std::string> text = readFile(path);
    if (!text.has_value())
    {
        std::fprintf(stderr, "Couldn't read %s\n", path.c_str());
        return 1;
    }
    const std::optional<runner::CrashLog> log = runner::crashLogFrom(*text);
    if (!log.has_value())
    {
        std::fprintf(stderr,
                     "%s isn't a crash log, whose first line is \"crash\", "
                     "as the game writes one\n",
                     path.c_str());
        return 1;
    }
    // From Part 6's review, a log whose seed or data isn't its record's is
    // no one crash's, so it's refused, rather than replayed as another's
    const std::string mismatch = runner::crashLogMismatch(*log);
    if (!mismatch.empty())
    {
        std::fprintf(stderr, "%s, in %s\n", mismatch.c_str(), path.c_str());
        return 1;
    }
    std::printf("A crash in Wickdown %s, at seed %s: %s\n",
                log->version.c_str(), log->seed.c_str(), log->error.c_str());
    if (log->record.empty())
    {
        std::printf("No run or practice fight was in play, so there's no "
                    "record to replay\n");
        return 0;
    }

    // From Part 6's review, it says the record runs to the last choice the
    // game noted before the error, as the game notes every one
    const std::size_t choices = runner::crashChoices(log->record);
    if (choices == 0)
    {
        std::printf("The record ends as it began, before any choice\n");
    }
    else
    {
        std::printf("The record ends at the last choice made before the "
                    "error, choice %zu\n",
                    choices);
    }
    if (runner::isRunRecord(log->record))
    {
        return runner::show(data, path, log->record);
    }
    return eventsOfReplayed(
        runner::replayText(data, path, log->record, std::nullopt), path);
}

}

// Runs the command it's given, as the comment at the top says, or says how
// to use it if it doesn't know the command. Returns 0 if all went well
int main(int argc, char* argv[])
{
    const std::vector<std::string> words(argv + 1, argv + argc);
    if (!words.empty() && words[0] == "batch")
    {
        return runner::batch({words.begin() + 1, words.end()});
    }
    if (!words.empty() && words[0] == "numbers")
    {
        return runner::numbers({words.begin() + 1, words.end()});
    }
    if (!words.empty() && words[0] == "compare")
    {
        return runner::compare({words.begin() + 1, words.end()});
    }
    const std::optional<Command> command = commandIn(words);
    if (!command.has_value())
    {
        std::fprintf(stderr,
                     "Usage: runner [foe]                   plays three "
                     "turns of the game's fight\n"
                     "       runner replay <record> [foe] [--data <folder>]\n"
                     "                                      replays a saved "
                     "fight and prints its hash\n"
                     "       runner events <record> [foe] [--data <folder>]\n"
                     "                                      replays a saved "
                     "fight as far as it goes,\n"
                     "                                      and prints "
                     "every event\n"
                     "       runner run <save> [--data <folder>]\n"
                     "                                      replays a run's "
                     "save and prints its hash\n"
                     "       runner batch <runs> <first seed> <folder> "
                     "[options]\n"
                     "                                      plays runs with "
                     "the bot\n"
                     "       runner show <record> [--data <folder>]\n"
                     "                                      shows a run as "
                     "a player sees it\n"
                     "       runner numbers <folder> [--data <folder>]\n"
                     "                                      counts a "
                     "batch's numbers\n"
                     "       runner compare <first folder> <second folder>\n"
                     "                                      judges two "
                     "batches of the same seeds\n"
                     "       runner crash <crash log> [--data <folder>]\n"
                     "                                      says what a "
                     "crash log says, and replays it\n"
                     "The foe is crawler, the Pale Crawler; bats, two Drip "
                     "Bats; worm, the Tunnel\n"
                     "Worm; or mother, the Swarm Mother. Unless it's named, "
                     "it's the Pale Crawler,\n"
                     "but a replay takes the foe its save says, or else the "
                     "one its file's name\n"
                     "starts with, as the game names them, such as "
                     "bats-7.txt\n");
        return 1;
    }

    const std::optional<content::Content> loaded =
        runner::loadData(command->data);
    if (!loaded.has_value())
    {
        return 1;
    }
    const content::Content& data = *loaded;
    if (command->crash)
    {
        return crashOf(data, command->record);
    }
    if (command->run)
    {
        const std::optional<std::string> text = readFile(command->record);
        if (!text.has_value())
        {
            std::fprintf(stderr, "Couldn't read %s\n",
                         command->record.c_str());
            return 1;
        }
        return command->show
                   ? runner::show(data, command->record, *text)
                   : runner::replayRun(data, command->record, *text);
    }
    if (command->events)
    {
        return eventsOf(data, command->record, command->foe);
    }
    if (command->replay)
    {
        return replayFile(data, command->record, command->foe);
    }
    return playDemo(data, command->foe.value_or(rules::Foe::PaleCrawler));
}
