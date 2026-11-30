// The saves folder, in the program's own folder, and saving, reading and
// setting aside a file of text in it.
#pragma once
#include <optional>  // std::optional, for a file that isn't there
#include <string>    // std::string, for a file's name and text, and problems
#include <string_view>  // std::string_view, for the names a browser keeps

namespace platform
{

// The folder the game saves in, which is in the program's own folder
constexpr const char* SAVES_FOLDER = "saves";

// The saves folder's path, in the program's own folder, or "" if the
// program's folder can't be found. Every function below that takes no
// folder uses this one. From Chapter 24, in a browser, it's wickdown, and
// those functions keep each save in the page's local storage under it and
// the save's name, joined by a slash, as in wickdown/run.txt, as
// docs/WEB.md says
std::string savesFolder();

// From Chapter 23: whether a save with this name is kept where the game
// runs, in a browser or not: every one on Windows, and in a browser only
// the run's and the volumes', run.txt and settings.txt, as game::RUN_SAVE
// and game::SETTINGS_SAVE name them, as docs/PLATFORM.md says. Every
// function below that takes no folder asks it, with platform::inBrowser(),
// and in a browser saves, reads and renames nothing else, saying so
constexpr bool keeps(std::string_view name, bool browser)
{
    return !browser || name == "run.txt" || name == "settings.txt";
}

// From Chapter 22's review: saves this text in this folder, in a file with
// this name, making the folder first if it isn't there, and replacing any
// file with that name. The text goes whole into a file beside it first,
// with ".new" after the name, which must write and close without a fault,
// and only then takes the file's place in one step, so a save that fails
// part way leaves the file it would have replaced just as it was. Returns
// "" if that worked, or what went wrong
std::string saveTextIn(const std::string& folder, const std::string& name,
                       const std::string& text);

// Saves this text in the saves folder, as saveTextIn() does
std::string saveText(const std::string& name, const std::string& text);

// The text of the file with this name in this folder, or nothing if it
// isn't there or can't be read
std::optional<std::string> loadTextIn(const std::string& folder,
                                      const std::string& name);

// The text of the file with this name in the saves folder, as loadTextIn()
// reads it
std::optional<std::string> loadText(const std::string& name);

// Renames the file with this name in this folder, replacing any file that
// has the new name, so it's kept beside the others. Returns "" if that
// worked, or what went wrong
std::string renameIn(const std::string& folder, const std::string& from,
                     const std::string& to);

// Renames a file in the saves folder, as renameIn() does
std::string renameSaved(const std::string& from, const std::string& to);

}
