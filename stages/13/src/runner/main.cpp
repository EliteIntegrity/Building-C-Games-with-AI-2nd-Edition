// The runner: plays fights without a window, through the same front as the
// game, with the cards, enemies and finds from the data files in data/. It
// has two commands, each against the foe it's named, as rules::foeName()
// names them, crawler, bats, worm or mother:
//
//     runner [foe]                   starts the game's fight against the
//                                    foe, or else the Pale Crawler, with
//                                    the starting deck, no find and the
//                                    seed DEMO_SEED, ends three turns, and
//                                    prints every event
//     runner replay <record> [foe]   replays a saved fight, such as one the
//                                    game saved, or a record on its own,
//                                    and prints the fight's final hash
//
// A save says how its fight began, as rules/SavedFight.h shows: its foe,
// its deck and its finds. A record on its own says none of that, and is
// played with the starting deck and no find. Unless it's named, the foe is
// the one the save says, or else the one the file's name starts with, as
// the game names them, or else the Pale Crawler.
//
// The game saves a fight only once it's over, so a replay whose choices run
// out first says so, and prints no hash. If the data files have problems,
// it prints them all and stops
#include <cstddef>   // std::size_t, for counting choices
#include <cstdint>   // std::uint32_t, for the seed
#include <cstdio>    // std::printf and std::fprintf, for the report
#include <fstream>   // std::ifstream, to read a record file
#include <iterator>  // std::istreambuf_iterator, to read a whole file
#include <optional>  // std::optional, for a file that can't be read
#include <string>    // std::string and std::to_string, for the report
#include <vector>    // std::vector, for the command's words
#include "content/Load.h"
#include "content/ProblemText.h"
#include "rules/Catalog.h"
#include "rules/Choice.h"
#include "rules/Event.h"
#include "rules/Fight.h"
#include "rules/Record.h"
#include "rules/SavedFight.h"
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
    std::string record;               // the record file to replay
    std::optional<rules::Foe> foe;    // whom the fight is against, if named
};

// The command these words make, as the comment at the top says, or nothing
// if they make none
std::optional<Command> commandIn(const std::vector<std::string>& words)
{
    Command command;
    std::size_t foeAt = 0;
    if (!words.empty() && words[0] == "replay")
    {
        if (words.size() < 2)
        {
            return std::nullopt;
        }
        command.replay = true;
        command.record = words[1];
        foeAt = 2;
    }
    if (words.size() > foeAt + 1)
    {
        return std::nullopt;
    }
    if (words.size() == foeAt + 1)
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

// The name of an event's kind, as the report prints it
const char* kindName(rules::EventKind kind)
{
    switch (kind)
    {
    case rules::EventKind::FightStarted:
        return "FightStarted";
    case rules::EventKind::TurnStarted:
        return "TurnStarted";
    case rules::EventKind::TurnEnded:
        return "TurnEnded";
    case rules::EventKind::Drew:
        return "Drew";
    case rules::EventKind::Played:
        return "Played";
    case rules::EventKind::Discarded:
        return "Discarded";
    case rules::EventKind::DrawPileRefilled:
        return "DrawPileRefilled";
    case rules::EventKind::Shuffled:
        return "Shuffled";
    case rules::EventKind::StaminaChanged:
        return "StaminaChanged";
    case rules::EventKind::LightChanged:
        return "LightChanged";
    case rules::EventKind::GuardGained:
        return "GuardGained";
    case rules::EventKind::GuardLost:
        return "GuardLost";
    case rules::EventKind::Damaged:
        return "Damaged";
    case rules::EventKind::Died:
        return "Died";
    case rules::EventKind::EnemyMoved:
        return "EnemyMoved";
    case rules::EventKind::FightWon:
        return "FightWon";
    case rules::EventKind::FightLost:
        return "FightLost";
    case rules::EventKind::UsedUp:
        return "UsedUp";
    case rules::EventKind::PutInPlay:
        return "PutInPlay";
    case rules::EventKind::CardAdded:
        return "CardAdded";
    case rules::EventKind::Healed:
        return "Healed";
    case rules::EventKind::StatusChanged:
        return "StatusChanged";
    case rules::EventKind::FindWoke:
        return "FindWoke";
    case rules::EventKind::FindBroke:
        return "FindBroke";
    case rules::EventKind::Arrived:
        return "Arrived";
    }
    return "Unknown";
}

// The name of a status, as the report prints it
const char* statusName(rules::Status status)
{
    switch (status)
    {
    case rules::Status::Might:
        return "might";
    case rules::Status::Footing:
        return "footing";
    case rules::Status::Bleed:
        return "bleed";
    case rules::Status::Shaken:
        return "shaken";
    case rules::Status::Exposed:
        return "exposed";
    }
    return "unknown";
}

// Who an event is about, as the report prints it: the hero, or an enemy by
// its number
std::string whoName(int who)
{
    if (who == rules::HERO)
    {
        return "hero";
    }
    return "enemy " + std::to_string(who);
}

// Prints every event of the fight, one to a line, with the Guard a hit
// took, the card, the status and the pile, for the events that have them
void printEvents(const rules::Fight& fight)
{
    for (const rules::Event& event : fight.events())
    {
        std::printf("%-16s who=%-8s amount=%d", kindName(event.kind),
                    whoName(event.who).c_str(), event.amount);
        if (event.kind == rules::EventKind::Damaged)
        {
            std::printf(" blocked=%d", event.blocked);
        }
        if (event.card.number >= 0)
        {
            std::printf(" card=%s#%d", event.card.id.c_str(),
                        event.card.number);
        }
        if (event.kind == rules::EventKind::StatusChanged)
        {
            std::printf(" status=%s", statusName(event.status));
        }
        if (event.kind == rules::EventKind::CardAdded)
        {
            std::printf(" pile=%s", event.pile == rules::Pile::Hand
                                        ? "hand"
                                        : "discard_pile");
        }
        std::printf("\n");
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

// Prints every problem with the data files, and where they are
void printProblems(const std::vector<content::Problem>& problems)
{
    std::fprintf(stderr, "The data files in %s have %zu problem%s:\n",
                 DATA_DIR, problems.size(), problems.size() == 1 ? "" : "s");
    for (const content::Problem& problem : problems)
    {
        std::fprintf(stderr, "  %s\n", content::problemText(problem).c_str());
    }
}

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

// The game's fight from how it began and this seed, with the deck and the
// health from the data files
rules::FightSetup gameFight(const rules::FightStart& start,
                            const content::Content& data, std::uint32_t seed)
{
    return rules::starterFight(start, data.catalog, data.tuning.startingDeck,
                               data.tuning.startingHealth, seed);
}

// Ends three turns of the game's fight against the foe with DEMO_SEED, then
// prints every event. Returns 1 if the fight can't start or refuses a
// choice
int playDemo(const content::Content& data, rules::Foe foe)
{
    rules::FightStart start;
    start.foe = foe;
    const rules::FightSetup setup = gameFight(start, data, DEMO_SEED);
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
                         fight.state().turn);
            return 1;
        }
    }
    printEvents(fight);
    return 0;
}

// Replays the saved fight in this file in the game's fight as it began,
// with the record's seed, and prints the fight's hash as the golden hash
// files keep it: 16 hexadecimal digits, in lower case. The foe is the one
// named, if one is. Returns 1, and says why on stderr, if the file can't be
// read, isn't a saved fight or a record, is from another version of the
// rules, holds a choice the fight refuses, or runs out of choices before
// the fight is over
int replayFile(const content::Content& data, const std::string& path,
               std::optional<rules::Foe> named)
{
    const std::optional<std::string> text = readFile(path);
    if (!text.has_value())
    {
        std::fprintf(stderr, "Couldn't read %s\n", path.c_str());
        return 1;
    }
    const std::optional<rules::SavedFight> saved =
        rules::SavedFight::fromText(*text);
    if (!saved.has_value())
    {
        std::fprintf(stderr, "%s isn't a saved fight or a record\n",
                     path.c_str());
        return 1;
    }
    const rules::Record& record = saved->record;
    if (record.version != rules::RULES_VERSION)
    {
        std::fprintf(stderr,
                     "%s was made with version %d of the rules, and these "
                     "are version %d\n",
                     path.c_str(), record.version, rules::RULES_VERSION);
        return 1;
    }

    const rules::FightStart start = replayStart(path, named, *saved);
    const rules::Foe foe = start.foe;
    const rules::FightSetup setup = gameFight(start, data, record.seed);
    const std::string problem = rules::checkSetup(data.catalog, setup);
    if (!problem.empty())
    {
        std::fprintf(stderr, "Couldn't start the fight: %s\n",
                     problem.c_str());
        return 1;
    }
    rules::Fight fight(data.catalog, setup);
    if (!rules::replay(fight, record))
    {
        // The choices before the one refused were all allowed. A record on
        // its own doesn't say whom its fight was against, so the foe may be
        // wrong
        const std::size_t refused = fight.choices().size() + 1;
        std::fprintf(stderr,
                     "The fight against %s refused choice %zu of %zu in "
                     "%s\n%s",
                     rules::foeName(foe).c_str(), refused,
                     record.choices.size(), path.c_str(), OTHER_FOE);
        return 1;
    }

    // The game saves a fight only once it's over, so one whose choices run
    // out first is no fight the game played, at least not as it's played
    // here, and its hash would prove nothing
    if (!fight.view().over)
    {
        const std::size_t made = record.choices.size();
        std::fprintf(stderr,
                     "The fight against %s was still going when the %zu "
                     "choice%s in %s ran out\n%s",
                     rules::foeName(foe).c_str(), made, made == 1 ? "" : "s",
                     path.c_str(), OTHER_FOE);
        return 1;
    }
    std::printf("%016llx\n", static_cast<unsigned long long>(fight.hash()));
    return 0;
}

}

// Runs the command it's given, as the comment at the top says, or says how
// to use it if it doesn't know the command. Returns 0 if all went well
int main(int argc, char* argv[])
{
    const std::vector<std::string> words(argv + 1, argv + argc);
    const std::optional<Command> command = commandIn(words);
    if (!command.has_value())
    {
        std::fprintf(stderr,
                     "Usage: runner [foe]                   plays three "
                     "turns of the game's fight\n"
                     "       runner replay <record> [foe]   replays a saved "
                     "fight and prints its hash\n"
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

    const content::Content data = content::loadFolder(DATA_DIR);
    if (!data.problems.empty())
    {
        printProblems(data.problems);
        return 1;
    }
    if (command->replay)
    {
        return replayFile(data, command->record, command->foe);
    }
    return playDemo(data, command->foe.value_or(rules::Foe::PaleCrawler));
}
