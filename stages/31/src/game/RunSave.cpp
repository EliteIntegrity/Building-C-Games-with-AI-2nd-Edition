// How the game tells a run that's over, as RunSave.h says. From Chapter
// 30, what it tells the platform for a crash log, too.
#include "RunSave.h"
#include <utility>   // std::pair, for a save followed and its words
#include <vector>    // std::vector, for the saves followed
#include <SDL3/SDL.h>
#include "Version.h"
#include "platform/Crash.h"
#include "rules/Record.h"
#include "rules/SavedFight.h"

namespace game
{

namespace
{

// From Chapter 30: the saves saveFollowed() asked for that haven't
// finished, each with the words that go before what went wrong, if it fails
std::vector<std::pair<platform::SaveNumber, std::string>> followed;

}

bool isOver(const rules::Run& run)
{
    const rules::RunPhase phase = run.view().phase;
    return phase == rules::RunPhase::Won || phase == rules::RunPhase::Lost;
}

void noteForCrash(std::uint64_t fingerprint, std::uint32_t seed,
                  const std::string& record)
{
    platform::CrashNotes notes;
    notes.version = VERSION;
    notes.fingerprint = fingerprint;
    notes.seed = seed;
    notes.record = record;
    platform::noteForCrash(notes);
}

std::string fightRecord(const rules::FightStart& start,
                        std::uint64_t fingerprint, const rules::Fight& fight)
{
    rules::SavedFight saved;
    saved.start = start;
    saved.record.fingerprint = fingerprint;
    saved.record.seed = fight.seed();
    saved.record.choices = fight.choices();
    return saved.toText();
}

platform::SaveNumber saveFollowed(const std::string& name,
                                  const std::string& text,
                                  const std::string& failing)
{
    const platform::SaveNumber number = platform::saveSoon(name, text);
    followed.emplace_back(number, failing);
    return number;
}

void followFailures()
{
    std::vector<std::pair<platform::SaveNumber, std::string>> waiting;
    for (const auto& [number, failing] : followed)
    {
        const platform::SaveState state = platform::saveState(number);
        if (state == platform::SaveState::Waiting)
        {
            waiting.emplace_back(number, failing);
        }
        else if (state == platform::SaveState::Failed)
        {
            SDL_Log("%s%s", failing.c_str(),
                    platform::saveProblem(number).c_str());
        }
    }
    followed = std::move(waiting);
}

}
