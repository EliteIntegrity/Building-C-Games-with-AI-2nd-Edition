// The runner: plays fights without a window, through the same front as the
// game. It has two commands:
//
//     runner                    starts the game's fight against a Pale
//                               Crawler, with the seed DEMO_SEED, ends three
//                               turns, and prints every event
//     runner replay <record>    replays a record file, such as one the game
//                               saved, and prints the fight's final hash
#include <cstddef>   // std::size_t, for counting choices
#include <cstdint>   // std::uint32_t, for the seed
#include <cstdio>    // std::printf and std::fprintf, for the report
#include <fstream>   // std::ifstream, to read a record file
#include <iterator>  // std::istreambuf_iterator, to read a whole file
#include <optional>  // std::optional, for a file that can't be read
#include <string>    // std::string and std::to_string, for the report
#include "rules/Catalog.h"
#include "rules/Choice.h"
#include "rules/Event.h"
#include "rules/Fight.h"
#include "rules/Record.h"
#include "rules/StarterFight.h"

namespace
{

// How many turns the runner ends when it's given no command
constexpr int TURNS = 3;

// The seed of the fight the runner plays when it's given no command: the
// first fight's, as the golden record in tests/records has it
constexpr std::uint32_t DEMO_SEED = 7;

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
    }
    return "Unknown";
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
// took and the card, for the events that have them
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

// Ends three turns of the game's fight with DEMO_SEED, then prints every
// event. Returns 1 if the fight can't start or refuses a choice
int playDemo(const rules::Catalog& catalog)
{
    const rules::FightSetup setup = rules::starterFight(DEMO_SEED);
    const std::string problem = rules::checkSetup(catalog, setup);
    if (!problem.empty())
    {
        std::fprintf(stderr, "Couldn't start the fight: %s\n",
                     problem.c_str());
        return 1;
    }

    rules::Fight fight(catalog, setup);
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

// Replays the record in this file in the game's fight with the record's
// seed, and prints the fight's hash as the golden hash files keep it: 16
// hexadecimal digits, in lower case. Returns 1, and says why on stderr,
// if the file can't be read, isn't a record, is from another version of
// the rules, or holds a choice the fight refuses
int replayFile(const rules::Catalog& catalog, const std::string& path)
{
    const std::optional<std::string> text = readFile(path);
    if (!text.has_value())
    {
        std::fprintf(stderr, "Couldn't read %s\n", path.c_str());
        return 1;
    }
    const std::optional<rules::Record> record = rules::Record::fromText(*text);
    if (!record.has_value())
    {
        std::fprintf(stderr, "%s isn't a record\n", path.c_str());
        return 1;
    }
    if (record->version != rules::RULES_VERSION)
    {
        std::fprintf(stderr,
                     "%s was made with version %d of the rules, and these "
                     "are version %d\n",
                     path.c_str(), record->version, rules::RULES_VERSION);
        return 1;
    }

    rules::Fight fight(catalog, rules::starterFight(record->seed));
    if (!rules::replay(fight, *record))
    {
        // The choices before the one refused were all allowed
        const std::size_t refused = fight.choices().size() + 1;
        std::fprintf(stderr, "The fight refused choice %zu of %zu in %s\n",
                     refused, record->choices.size(), path.c_str());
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
    const rules::Catalog catalog = rules::starterCatalog();
    if (argc == 1)
    {
        return playDemo(catalog);
    }
    if (argc == 3 && std::string(argv[1]) == "replay")
    {
        return replayFile(catalog, argv[2]);
    }
    std::fprintf(stderr,
                 "Usage: runner                   plays three turns of the "
                 "game's fight\n"
                 "       runner replay <record>   replays a record and "
                 "prints its hash\n");
    return 1;
}
