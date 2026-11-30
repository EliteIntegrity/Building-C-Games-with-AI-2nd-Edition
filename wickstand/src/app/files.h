// The files the game writes: the records the dev screen saves, in a folder
// beside the game's program, or handed to the player as downloads in a
// browser, and the save, in SDL's folder for the user's files.
#pragma once

#include <string>

#include "app/storage.h"
#include "flow/save.h"

// The folder beside the game's program that the dev screen saves records
// in, so that the replay tool, beside the game too, finds them there.
inline constexpr char kRecordsFolder[] = "records";

// The save's file, in its folder.
inline constexpr char kSaveFile[] = "save.txt";

// Saves text as a file with a name, in a folder beside the game's program,
// which is made if it isn't there yet. Returns the file's name from the
// game's folder, such as records/seed-7-step-18001-call-240.txt, or an empty
// name if it couldn't be saved.
std::string saveBesideGame(const std::string& folder, const std::string& name,
                           const std::string& text);

// Hands text to the player as a download under a name, as the dev screen
// does with a record where the game's program has no folder of its own. In
// a browser, the browser downloads it, as it does any file from a page,
// into the player's downloads. Elsewhere, as given --as-browser on Windows,
// or in Node, which has no page, it's saved in a folder that stands for
// them. Returns the name it was
// handed over by, such as seed-7-step-18001-call-240.txt, or an empty name
// if it couldn't be.
std::string handOver(const std::string& folder, const std::string& name,
                     const std::string& text);

// Returns SDL's folder for the user's downloads, such as
// C:\Users\...\Downloads\, or an empty name if there's none to be had, as
// in a browser, which downloads files itself.
std::string downloadsFolder();

// Returns SDL's folder for the user's files, where the save is kept, such
// as C:\Users\...\AppData\Roaming\Wickstand\Wickstand\, its maker's name
// and then the game's, which SDL makes if it isn't there yet, or an empty
// name if there's none to be had. In a browser it's
// /libsdl/Wickstand/Wickstand/, in memory only.
std::string userFolder();

// The save the game starts with, and whether it may be written.
struct StartingSave {
    Save save;              // what the game starts with
    bool writable = false;  // whether the app may write the save's file,
                            // which it mustn't where there's no folder, or
                            // over a file it couldn't read or set aside
};

// Reads the save from its file in a folder, so that the game always starts,
// whatever the file holds. With no file, the game starts with a fresh save.
// An older version's save gives what could be kept of it. A newer version's,
// or a damaged one, is set aside, renamed beside it as save-newer.txt or
// save-damaged.txt, or with a number if that's taken, such as
// save-damaged-2.txt, so that nothing is lost, and the game starts with a
// fresh save. Each but a missing or a current save is logged, saying what
// was done and why. Where the folder is kept in a store, as in a browser,
// where it's only in memory, it's first brought back from the store, and
// kept there again once a save is set aside, as app/storage.h says.
StartingSave loadSave(const std::string& folder,
                      Store* store = browserStore());

// What became of writing the save.
struct KeptSave {
    bool written = false;  // whether the save was written
    bool stopped = false;  // whether the save mustn't be written again this
                           // session, since what's kept now is a save, or a
                           // pack of the folder, this version can't read
    Save save;             // what was written, if it was
};

// Writes the save to its file in a folder, by way of a file beside it that
// then takes its place, so that a stop part-way can't leave half a save,
// and logs why if it wasn't written. Another session of the game, such as
// another tab of it in a browser, may have written the save since this one
// last read or wrote it, which is before. So the latest save is read
// first, brought back from the store where the folder is kept in one, and
// what's written is this session's changes since before, which now holds,
// applied to it, as mergeSave says. Every save set aside is kept. If the
// latest is a save or a pack this version can't read, nothing is written,
// it's left as it is, and writing stops. Where there's a store, the folder
// is then kept in it.
KeptSave storeSave(const std::string& folder, const Save& before,
                   const Save& now, Store* store = browserStore());
