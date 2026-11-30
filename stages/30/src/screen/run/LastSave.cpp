// From Part 6's review: how the game settles the run's last save as it
// closes, as LastSave.h says.
#include "LastSave.h"
#include <cctype>    // std::isupper and std::tolower, for the first word
#include <cstddef>   // std::size_t, for places in what went wrong
#include <SDL3/SDL.h>

namespace screen::run
{

std::string lastSaveWords(const std::string& problem)
{
    // The system's own words come last, after the last ": ", as saveTextIn()
    // says what went wrong; any that name a file or a folder are left out
    const std::size_t at = problem.rfind(": ");
    std::string why = at == std::string::npos ? "" : problem.substr(at + 2);
    while (!why.empty() && (why.back() == '\n' || why.back() == '\r' ||
                            why.back() == ' ' || why.back() == '.'))
    {
        why.pop_back();
    }
    if (why.empty() || why.find_first_of("\\/:") != std::string::npos)
    {
        why = "the file couldn't be written";
    }

    // Its first word follows "because", in lower case, unless it's a name
    // in capitals, such as SDL
    if (why.size() > 1 && std::isupper(static_cast<unsigned char>(why[0])) &&
        std::islower(static_cast<unsigned char>(why[1])))
    {
        why[0] = static_cast<char>(
            std::tolower(static_cast<unsigned char>(why[0])));
    }
    return "Your last choice wasn't saved, because " + why +
           ". Try Again writes it once more. Leave closes the game "
           "without it, and the next start carries on from the choice "
           "before it.";
}

LastSaveSettled settleLastSave(
    platform::SaveNumber last,
    const std::function<platform::SaveNumber()>& again,
    const std::function<LastSaveAnswer(const std::string&)>& ask)
{
    LastSaveSettled settled;
    platform::finishSaves();
    while (last != 0 &&
           platform::saveState(last) == platform::SaveState::Failed)
    {
        const std::string problem = platform::saveProblem(last);
        const std::string line =
            "Couldn't save the run as the game closed: " + problem;
        SDL_Log("%s", line.c_str());
        settled.said.push_back(line);
        if (ask(lastSaveWords(problem)) == LastSaveAnswer::Leave)
        {
            return settled;
        }
        last = again();
        platform::finishSaves();
    }
    settled.kept = true;
    return settled;
}

}
