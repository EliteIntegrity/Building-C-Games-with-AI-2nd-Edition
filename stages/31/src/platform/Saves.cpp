// How the platform saves, reads and renames text in the saves folder, in
// the program's own folder, as Saves.h says, and from Chapter 24, in the
// browser's build, in the page's local storage.
#include "Saves.h"
#include <cstddef>   // std::size_t, for a file's size
#include <SDL3/SDL.h>
#include "Browser.h"
#include "ProgramFolder.h"
#ifdef __EMSCRIPTEN__
#include "BrowserPage.h"
#endif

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
// "Couldn't save expedition-7.txt", since a browser doesn't keep it, and
// from Chapter 30 keeps the expedition log, expeditions.txt, too
std::string notKept(const std::string& what)
{
    return what +
           ": a browser keeps only run.txt, settings.txt and expeditions.txt";
}

}

#ifdef __EMSCRIPTEN__

// From Chapter 24, the browser's build keeps the saves a browser keeps, from
// Chapter 30 three, in the page's local storage, as docs/WEB.md says, each
// under the saves folder's name and its own, joined by a slash, as in
// wickdown/run.txt, so that another page from the same site, which shares
// the storage, never reads or writes them. A browser keeps nothing else, as
// keeps() says, so what's under any other key is never read, written or
// cleared

namespace
{

// The folder the browser's saves are kept under, in the page's storage
constexpr const char* BROWSER_SAVES_FOLDER = "wickdown";

// The key a save with this name is kept under
std::string keyOf(const std::string& name)
{
    return std::string(BROWSER_SAVES_FOLDER) + "/" + name;
}

}

std::string savesFolder()
{
    return BROWSER_SAVES_FOLDER;
}

std::string saveText(const std::string& name, const std::string& text)
{
    if (!keeps(name, inBrowser()))
    {
        return notKept("Couldn't save " + name);
    }
    const std::string problem = page::storeText(keyOf(name), text);
    return problem.empty() ? ""
                           : "Couldn't save " + keyOf(name) + ": " + problem;
}

std::optional<std::string> loadText(const std::string& name)
{
    if (!keeps(name, inBrowser()))
    {
        return std::nullopt;
    }
    return page::storedText(keyOf(name));
}

std::string renameSaved(const std::string& from, const std::string& to)
{
    if (!keeps(from, inBrowser()) || !keeps(to, inBrowser()))
    {
        return notKept("Couldn't rename " + from + " as " + to);
    }

    // The text goes under its new key whole before the old one is let go,
    // so a rename that fails part way loses nothing
    const std::string why = "Couldn't rename " + keyOf(from) + " as " + to;
    const std::optional<std::string> text = page::storedText(keyOf(from));
    if (!text.has_value())
    {
        return why + ": it isn't there";
    }
    std::string problem = page::storeText(keyOf(to), *text);
    if (problem.empty() && from != to)
    {
        problem = page::unstoreText(keyOf(from));
    }
    return problem.empty() ? "" : why + ": " + problem;
}

#else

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

#endif

std::string saveTextIn(const std::string& folder, const std::string& name,
                       const std::string& text)
{
    // From Chapter 30's seams, what went wrong names a file in the
    // program's folder from there, as saves\settings.txt, as the crash log
    // does, so the title and the settings screen, which say it, name no
    // folder of the player's beyond it, and say it in a line or two
    const std::string program = programFolder();
    if (!SDL_CreateDirectory(folder.c_str()))
    {
        return withoutFolder("Couldn't make the folder " + folder + ": " +
                                 SDL_GetError(),
                             program);
    }

    // The bytes are written as they are, so "\n" stays "\n", to the file
    // beside the save, which takes its place only once it's whole
    const std::string path = pathIn(folder, name);
    const std::string staged = path + ".new";
    SDL_IOStream* file = SDL_IOFromFile(staged.c_str(), "wb");
    if (file == nullptr)
    {
        return withoutFolder("Couldn't save " + path + ": " + SDL_GetError(),
                             program);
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
        return withoutFolder("Couldn't save " + path + ": " + why, program);
    }
    return "";
}

#ifndef __EMSCRIPTEN__

std::string saveText(const std::string& name, const std::string& text)
{
    if (!keeps(name, inBrowser()))
    {
        return notKept("Couldn't save " + name);
    }
    const std::string folder = savesFolder();
    return folder.empty() ? noFolder() : saveTextIn(folder, name, text);
}

#endif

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

#ifndef __EMSCRIPTEN__

std::optional<std::string> loadText(const std::string& name)
{
    const std::string folder = savesFolder();
    if (folder.empty() || !keeps(name, inBrowser()))
    {
        return std::nullopt;
    }
    return loadTextIn(folder, name);
}

#endif

std::string renameIn(const std::string& folder, const std::string& from,
                     const std::string& to)
{
    // From Part 6's review, what went wrong names the file from the
    // program's folder, as saveTextIn() does, so the title, which says it
    // when an old save can't be set aside, and the crash log's line name no
    // folder of the player's beyond it
    const std::string path = pathIn(folder, from);
    if (!SDL_RenamePath(path.c_str(), pathIn(folder, to).c_str()))
    {
        return withoutFolder("Couldn't rename " + path + " as " + to + ": " +
                                 SDL_GetError(),
                             programFolder());
    }
    return "";
}

#ifndef __EMSCRIPTEN__

std::string renameSaved(const std::string& from, const std::string& to)
{
    if (!keeps(from, inBrowser()) || !keeps(to, inBrowser()))
    {
        return notKept("Couldn't rename " + from + " as " + to);
    }
    const std::string folder = savesFolder();
    return folder.empty() ? noFolder() : renameIn(folder, from, to);
}

#endif

}
