// The save: what's kept between sessions, which is the best time, the runs
// won and whether the sound is off, and the few lines of text it's kept as.
// The text names the game's version, so that a later version can still
// read it. Runs themselves are never saved part-way.
#pragma once

#include <cstdint>
#include <string>
#include <string_view>

// What's kept between sessions.
struct Save {
    int32_t bestSeconds = 0;  // the longest a run has lasted, in whole
                              // seconds, or 0 before any has ended
    int32_t runsWon = 0;      // how many runs have been won
    bool soundOff = false;    // whether the sound is turned off

    // Says whether two saves keep the same.
    bool operator==(const Save&) const = default;
};

// What a save's text turned out to be once it was read.
enum class SaveKind : uint8_t {
    Current,  // a save of this version, read whole
    Older,    // a save of an older version, read for all it could keep
    Newer,    // a save of a newer version, which this one can't read
    Damaged,  // text that isn't a save this version can make sense of
};

// A save read from its text: what the text turned out to be, what was kept
// of it, and what a message about it needs.
struct SaveReading {
    SaveKind kind = SaveKind::Damaged;
    Save save;            // what was kept, or a fresh save if nothing was
    std::string version;  // the version it names, once it names one
    std::string why;      // what's wrong with it, if it's damaged
    int32_t dropped = 0;  // how many lines of an older save were dropped,
                          // since this version couldn't make sense of them
};

// Writes a save as a few lines of text, naming this version of the game:
//
//     wickstand save
//     version 0.4.0
//     best 247
//     won 3
//     sound off
std::string writeSave(const Save& save);

// Reads a save back from its text. A save of this version must be just as
// this version writes one, or it's damaged. An older version's is read for
// every line this version can make sense of, and the rest are dropped,
// with what it lacks kept as a fresh save has it. A newer version's isn't
// read at all, since this one can't know what its lines mean. Versions are
// compared number by number, so 0.10.0 is newer than 0.4.0.
SaveReading readSave(std::string_view text);

// Returns the save as another session of the game, such as a second tab of
// it in a browser, wrote it since this one last read or wrote it, with
// this session's own changes since then applied, so that neither loses the
// other's progress: the higher of the two best times, every run won in
// either, and the sound as this session set it, if it was turned off or on
// here, or else as the other left it. Before is the save as this session
// last read or wrote it, and now is the save as it stands here.
Save mergeSave(const Save& stored, const Save& before, const Save& now);
