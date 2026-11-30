#include "Saves.h"
#include <SDL3/SDL.h>

namespace platform
{

std::string saveText(const std::string& name, const std::string& text)
{
    // The program's folder, whose path ends with the system's separator,
    // such as "\" on Windows. SDL keeps it, so it's no slower the next time
    const char* programFolder = SDL_GetBasePath();
    if (programFolder == nullptr)
    {
        return std::string("Couldn't find the program's folder: ") +
               SDL_GetError();
    }
    const std::string base = programFolder;
    const std::string folder = base + SAVES_FOLDER;
    if (!SDL_CreateDirectory(folder.c_str()))
    {
        return "Couldn't make the folder " + folder + ": " + SDL_GetError();
    }

    // The bytes are written as they are, so "\n" stays "\n"
    const std::string path = folder + base.back() + name;
    if (!SDL_SaveFile(path.c_str(), text.data(), text.size()))
    {
        return "Couldn't save " + path + ": " + SDL_GetError();
    }
    return "";
}

}
