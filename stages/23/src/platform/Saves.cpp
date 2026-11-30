// How the platform saves, reads and renames text in the saves folder, in
// the program's own folder, as Saves.h says.
#include "Saves.h"
#include <cstddef>   // std::size_t, for a file's size
#include <SDL3/SDL.h>
#include "Browser.h"

namespace platform
{

namespace
{

// The path of the file with this name in this folder, joined with the
// folder's own separator: "\" if it has one, as SDL_GetBasePath() gives it
// on Windows, or else "/"
std::string pathIn(const std::string& folder, const std::string& name)
{
    const char separator =
        folder.find('\\') != std::string::npos ? '\\' : '/';
    return folder + separator + name;
}

// What went wrong, as SDL says it, for a folder that couldn't be found
std::string noFolder()
{
    return std::string("Couldn't find the program's folder: ") +
           SDL_GetError();
}

// From Chapter 23: what went wrong, for what couldn't be done, such as
// "Couldn't save expedition-7.txt", since a browser doesn't keep it
std::string notKept(const std::string& what)
{
    return what + ": a browser keeps only run.txt and settings.txt";
}

}

std::string savesFolder()
{
    // The program's folder, whose path ends with the system's separator,
    // such as "\" on Windows. SDL keeps it, so it's no slower the next time
    const char* programFolder = SDL_GetBasePath();
    if (programFolder == nullptr)
    {
        return "";
    }
    return std::string(programFolder) + SAVES_FOLDER;
}

std::string saveTextIn(const std::string& folder, const std::string& name,
                       const std::string& text)
{
    if (!SDL_CreateDirectory(folder.c_str()))
    {
        return "Couldn't make the folder " + folder + ": " + SDL_GetError();
    }

    // The bytes are written as they are, so "\n" stays "\n", to the file
    // beside the save, which takes its place only once it's whole
    const std::string path = pathIn(folder, name);
    const std::string staged = path + ".new";
    SDL_IOStream* file = SDL_IOFromFile(staged.c_str(), "wb");
    if (file == nullptr)
    {
        return "Couldn't save " + path + ": " + SDL_GetError();
    }
    bool whole = SDL_WriteIO(file, text.data(), text.size()) == text.size() &&
                 SDL_FlushIO(file);
    std::string why = whole ? "" : SDL_GetError();

    // A fault in closing is the last of the writing's, so it counts too
    if (!SDL_CloseIO(file) && whole)
    {
        whole = false;
        why = SDL_GetError();
    }
    if (whole && !SDL_RenamePath(staged.c_str(), path.c_str()))
    {
        whole = false;
        why = SDL_GetError();
    }
    if (!whole)
    {
        SDL_RemovePath(staged.c_str());
        return "Couldn't save " + path + ": " + why;
    }
    return "";
}

std::string saveText(const std::string& name, const std::string& text)
{
    if (!keeps(name, inBrowser()))
    {
        return notKept("Couldn't save " + name);
    }
    const std::string folder = savesFolder();
    return folder.empty() ? noFolder() : saveTextIn(folder, name, text);
}

std::optional<std::string> loadTextIn(const std::string& folder,
                                      const std::string& name)
{
    std::size_t size = 0;
    void* bytes = SDL_LoadFile(pathIn(folder, name).c_str(), &size);
    if (bytes == nullptr)
    {
        return std::nullopt;
    }
    std::string text(static_cast<const char*>(bytes), size);
    SDL_free(bytes);
    return text;
}

std::optional<std::string> loadText(const std::string& name)
{
    const std::string folder = savesFolder();
    if (folder.empty() || !keeps(name, inBrowser()))
    {
        return std::nullopt;
    }
    return loadTextIn(folder, name);
}

std::string renameIn(const std::string& folder, const std::string& from,
                     const std::string& to)
{
    const std::string path = pathIn(folder, from);
    if (!SDL_RenamePath(path.c_str(), pathIn(folder, to).c_str()))
    {
        return "Couldn't rename " + path + " as " + to + ": " +
               SDL_GetError();
    }
    return "";
}

std::string renameSaved(const std::string& from, const std::string& to)
{
    if (!keeps(from, inBrowser()) || !keeps(to, inBrowser()))
    {
        return notKept("Couldn't rename " + from + " as " + to);
    }
    const std::string folder = savesFolder();
    return folder.empty() ? noFolder() : renameIn(folder, from, to);
}

}
