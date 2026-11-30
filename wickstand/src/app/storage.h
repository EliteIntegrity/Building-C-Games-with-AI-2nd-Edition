// The browser's storage for the save's folder. In a browser, SDL's folder
// for the user's files is only in memory, gone when the page closes, so
// there the folder's files are kept in the browser's own storage as text,
// and brought back as the game starts and before each write, since another
// tab of the game may have changed them meanwhile. Where files last by
// themselves, as on Windows, keeping and bringing back do nothing.
#pragma once

#include <optional>
#include <string>
#include <string_view>

// A store of text under keys, kept between sessions and shared by every
// session of the game on one site, as a browser's local storage is shared
// by its tabs. The tests make one in memory, which two sessions can share.
class Store {
public:
    // Lets a store made by the tests go.
    virtual ~Store() = default;

    // Says whether the store can be reached, which a browser's can't
    // where the player has turned it off.
    virtual bool reached() const = 0;

    // Returns the whole of the text kept under a key, every byte of it, or
    // nothing if none is kept there or the store can't be reached.
    virtual std::optional<std::string> text(const std::string& key) const = 0;

    // Keeps text under a key, in place of what was there, and says whether
    // it could, which it can't where the store is full or turned off.
    virtual bool keep(const std::string& key, const std::string& text) = 0;
};

// Returns the browser's local storage in a browser, or nothing where there
// is none and files last by themselves, as on Windows.
Store* browserStore();

// Packs every file in a folder into text that holds only letters, digits,
// spaces and line ends, so that any storage of text keeps it unchanged:
// a first line naming the pack, and then a line for each file, in order of
// name, of its name and its bytes, each written in hexadecimal.
std::string packFolder(const std::string& folder);

// Unpacks text that packFolder made into a folder, writing each file it
// holds, and returns whether it did. Text that isn't a whole pack, that
// names a file outside the folder, or that names one file twice, writes
// nothing and returns false.
bool unpackFolder(const std::string& folder, std::string_view packed);

// Brings the save's folder back from a store, as the game starts and
// before each write, so that the folder holds just the files the store
// keeps, and says whether they may be written: they mayn't when what's
// stored can't be read, so that it's left as it is, as a save that can't
// be read is. With no store, or one that can't be reached, or nothing
// kept in it yet, it changes nothing and says they may.
bool bringBackFolder(const std::string& folder, Store* store);

// Keeps the save's folder in a store, after the save or one set aside
// beside it has changed, and logs why if it couldn't. With no store, it
// does nothing.
void keepFolder(const std::string& folder, Store* store);
