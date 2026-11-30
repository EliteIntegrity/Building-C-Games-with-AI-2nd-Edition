// The crash log in the saves folder: written out from the text the flow
// keeps ready when an error the game didn't expect ends it, to a file of
// its own, and given its name, crash.txt, only once it's whole; and told
// of by the next start, which gives it a name of its own so that only that
// start tells of it. On Windows, a fault, such as a read of memory that
// isn't the game's, leaves one too, as the game ends. The log's text is
// flow/crash.h's.
#pragma once

#include <string>

#include "app/storage.h"
#include "flow/crash.h"

// The crash log's file in the saves folder, as an error leaves it, until
// the next start renames it crash-1.txt, crash-2.txt and so on.
inline constexpr char kCrashFile[] = "crash.txt";

// The most crash logs kept beside each other, from crash-1.txt on. When
// that many are kept, the oldest goes to make room for the next.
inline constexpr int kMostCrashLogs = 999;

// Begins the crash log afresh for a new start of the program, in a saves
// folder, or nowhere, given none, and returns the log to keep ready,
// which the flow follows the run by. On Windows, it also notes where the
// game's program and SDL3.dll are, so that a fault can say which it came
// in. It's called while the game is well, and allocates what a crash's
// writing out later mustn't.
ReadyLog& crashLogFor(const std::string& folder);

// Notes what the game is doing, such as "a frame", for a crash log to say.
// The words must last as long as the program, as a literal does.
void crashDuring(const char* what);

// Writes the crash log out, from the text kept ready, for an error that
// went wrong as error says, one of flow/crash.h's phrases: to a file of
// its own in the saves folder, named after the program's process, and
// then, once it's whole, as crash.txt, unless one is there already, which
// it never replaces, so it stays under its own name, whole, for the next
// start to find. Returns whether it was written whole. It allocates, locks
// and logs nothing, and only the first error to call it, or a fault,
// writes anything.
bool leaveCrashLog(const char* error) noexcept;

// Finds the crash logs the last sessions left in the saves folder, if
// they left any, crash.txt and any left whole under a name of their own,
// and renames each beside the others under the first free name of
// crash-1.txt, crash-2.txt and so on, never in place of one, so that only
// this start tells of it, and when all 999 are taken, removes the oldest
// to make room. Returns the name crash.txt has now, or the first other's,
// crash.txt if it couldn't be renamed, or an empty name if there's none.
std::string crashToTell(const std::string& folder,
                        Store* store = browserStore());

// Returns how the title names a folder, ending with a slash, with its
// slashes leaning forward, since the game's font has no backslash: one
// inside the folder appData names begun with %APPDATA%, as Windows'
// Explorer reads it, and any other as it is.
std::string folderShown(const std::string& folder,
                        const std::string& appData);

// Returns the folder that %APPDATA% names on Windows, where SDL keeps the
// save, or an empty name where there's none.
std::string appDataFolder();

// Has a crash log written out when a fault that no code can catch as an
// error ends the game, and the game then end at once, with no dialog of
// Windows': on Windows, a structured exception that nothing handles, such
// as a read of memory that isn't the game's, on any thread, or
// std::terminate. Only the first fault writes; another, on the thread
// writing, ends the game at once, and on another thread waits for the
// first to end it. A fault deep inside a driver, or inside Windows' own
// files or heap, which its file calls use, may end the game before the log
// is whole. Elsewhere, as in a browser, it does nothing.
void catchFaults();
