// The runner: plays fights without a window, through the same front as the
// game. For now it starts the game's fight against a Pale Crawler, ends
// three turns, and prints every event
#include <cstdio>    // std::printf and std::fprintf, for the report
#include <string>    // std::string and std::to_string, for the report
#include "rules/Catalog.h"
#include "rules/Choice.h"
#include "rules/Event.h"
#include "rules/Fight.h"

namespace
{

// How many turns the runner ends
constexpr int TURNS = 3;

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

}

// Ends three turns against a Pale Crawler, then prints every event, one to
// a line. Returns 1 if the fight can't start or refuses a choice
int main()
{
    const rules::Catalog catalog = rules::starterCatalog();
    rules::FightSetup setup;
    setup.enemies = {"pale_crawler"};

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

    for (const rules::Event& event : fight.events())
    {
        std::printf("%-13s who=%-8s amount=%d\n", kindName(event.kind),
                    whoName(event.who).c_str(), event.amount);
    }
    return 0;
}
