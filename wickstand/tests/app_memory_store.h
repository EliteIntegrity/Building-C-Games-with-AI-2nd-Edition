// A store of text in memory, for the app's tests of the save, standing for
// a browser's local storage, which every tab of the game on one site
// shares, so that two sessions given the same one share it as two tabs do,
// each with a folder of its own standing for its folder in memory.
#pragma once

#include <optional>
#include <string>

#include "app/storage.h"

// A store in memory of the one item a browser keeps the save's folder as.
// Every tab names that item by the same path, /libsdl/Wickstand/Wickstand/,
// where each test's folder has a path of its own, so the item is the same
// whatever key it's asked for by.
class MemoryStore final : public Store {
public:
    // Says whether the store can be reached, as it can unless a test says.
    bool reached() const override { return reachable; }

    // Returns the whole of the item's text, if it's kept and reachable.
    std::optional<std::string> text(const std::string&) const override {
        return reachable ? item : std::nullopt;
    }

    // Keeps text as the item, where the store can be reached.
    bool keep(const std::string&, const std::string& text) override {
        if (reachable) {
            item = text;
        }
        return reachable;
    }

    std::optional<std::string> item;  // the item's text, once it's kept
    bool reachable = true;            // whether the store can be reached
};
