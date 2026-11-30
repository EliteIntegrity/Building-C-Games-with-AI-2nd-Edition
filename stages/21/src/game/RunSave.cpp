#include "RunSave.h"
#include <cstddef>   // std::size_t, for the file's size
#include <SDL3/SDL.h>
#include "platform/Saves.h"

namespace game
{

std::optional<std::string> loadSaved(const std::string& name)
{
    // The saves folder is in the program's folder, as platform::saveText()
    // makes it, and the path ends with the system's separator
    const char* programFolder = SDL_GetBasePath();
    if (programFolder == nullptr)
    {
        return std::nullopt;
    }
    const std::string base = programFolder;
    const std::string path =
        base + platform::SAVES_FOLDER + base.back() + name;
    std::size_t size = 0;
    void* bytes = SDL_LoadFile(path.c_str(), &size);
    if (bytes == nullptr)
    {
        return std::nullopt;
    }
    std::string text(static_cast<const char*>(bytes), size);
    SDL_free(bytes);
    return text;
}

bool isOver(const rules::Run& run)
{
    const rules::RunPhase phase = run.state().phase;
    return phase == rules::RunPhase::Won || phase == rules::RunPhase::Lost;
}

}
