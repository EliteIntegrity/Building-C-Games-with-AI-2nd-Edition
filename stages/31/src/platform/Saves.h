// The saves folder, in the program's own folder, and saving, reading and
// setting aside a file of text in it, from Chapter 30 off the game's thread.
// A shared header, from Chapter 30, as docs/SHIP.md says.
#pragma once
#include <cstdint>   // std::uint64_t, for a save's number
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
// and game::SETTINGS_SAVE name them, and from Chapter 30 the expedition
// log's, expeditions.txt, as game::EXPEDITIONS_SAVE names it, as
// docs/PLATFORM.md says. Every function below that takes no folder asks
// it, with platform::inBrowser(), and in a browser saves, reads and renames
// nothing else, saying so
constexpr bool keeps(std::string_view name, bool browser)
{
    return !browser || name == "run.txt" || name == "settings.txt" ||
           name == "expeditions.txt";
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

// From Chapter 30, saves never make the game wait, as docs/SHIP.md says. A
// save asked for with saveSoon() or saveSoonIn() returns at once, and on
// Windows the platform writes it off the game's thread, one save at a time,
// in the order they were asked for, each as saveTextIn() writes one, whole
// or not at all. The newest save of a file wins: one still waiting when a
// newer save of the same file is asked for is never written, and the newer
// one is written in its place, so the file always ends with the newest
// text asked for. In a browser, whose storage answers at once, each is
// written as it's asked for, as saveText() writes one, before saveSoon()
// returns, unless the saves are held, as holdSaves() says, so the same
// tests hold on Windows and in Node

// From Chapter 30: a save asked for, numbered from 1 in the order they were
// asked for, in the program's whole run. 0 is no save
using SaveNumber = std::uint64_t;

// From Chapter 30: what has become of a save asked for: still Waiting to be
// written, or being written; Kept, written whole and in its file's place;
// Failed, leaving the file as it was, as saveTextIn() leaves it; or
// Replaced, never written, since a newer save of the same file was asked
// for before its turn came. A number that names no save is Waiting
enum class SaveState
{
    Waiting,
    Kept,
    Failed,
    Replaced,
};

// From Chapter 30: asks for this text to be saved in this folder, in a file
// with this name, as saveTextIn() would, and returns its number at once,
// without waiting for it to be written. Once it's Kept, the platform says
// the line `said` in SDL's log, if it isn't "", as the game says each run's
// hash, so a save that fails, or is Replaced, says nothing
SaveNumber saveSoonIn(const std::string& folder, const std::string& name,
                      const std::string& text, const std::string& said = "");

// From Chapter 30: asks for this text to be saved in the saves folder, as
// saveSoonIn() does, where the game runs keeps it, as keeps() says; one a
// browser doesn't keep Fails at once, as saveText() says
SaveNumber saveSoon(const std::string& name, const std::string& text,
                    const std::string& said = "");

// From Chapter 30: what has become of the save with this number
SaveState saveState(SaveNumber number);

// From Chapter 30: what went wrong with the save with this number, as
// saveTextIn() says it, if it Failed, and "" if it didn't
std::string saveProblem(SaveNumber number);

// From Chapter 30: what went wrong with the newest save of this name in the
// saves folder that has finished, Kept or Failed, if it Failed, and "" if
// it was Kept, or none has finished. So the game says a save failed from
// when its write fails until a newer save of that file is Kept, which it is
// only once its write has finished
std::string failedSave(const std::string& name);

// From Chapter 30: holds every save asked for from now on, writing none,
// as a test needs to see that asking returns before anything's written,
// until it's called with false, or finishSaves() is called; then they're
// written as they would have been, the newest of each file winning. The
// game never holds them
void holdSaves(bool held);

// From Chapter 30: lets go of any saves held, and waits until every save
// asked for has been written or has failed, so none is Waiting. The
// platform calls it as the program closes, on Windows, so closing the game
// waits for the last write, and a test calls it to see what was written
void finishSaves();

}
