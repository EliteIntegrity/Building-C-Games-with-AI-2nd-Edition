// The save's text: writing it as a few lines, and reading it back, from
// this version of the game or an older one.
#include "flow/save.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <optional>
#include <system_error>

#include "rules/record.h"

namespace {

// The first line of every save, so that other text isn't taken for one.
constexpr std::string_view kHeading = "wickstand save";

// The lines a save holds after its version, each begun by its word.
enum class Line : uint8_t { Best, Won, Sound };

// How many kinds of line a save holds after its version.
constexpr size_t kLines = 3;

// Takes the next word off the front of a line, skipping the spaces before
// it, and returns it, or an empty word at the end of the line.
std::string_view takeWord(std::string_view& line) {
    while (!line.empty() && line.front() == ' ') {
        line.remove_prefix(1);
    }
    std::string_view word = line.substr(0, line.find(' '));
    line.remove_prefix(word.size());
    return word;
}

// Says whether nothing but spaces is left of a line.
bool atEnd(std::string_view line) { return takeWord(line).empty(); }

// Reads a word as a whole number of 0 or more, and says whether all of it
// was one.
bool readCount(std::string_view word, int32_t& value) {
    const char* end = word.data() + word.size();
    auto [stop, error] = std::from_chars(word.data(), end, value);
    return !word.empty() && error == std::errc{} && stop == end &&
           value >= 0;
}

// Reads a version such as 0.4.0 as its three numbers, or gives nothing if
// it isn't one.
std::optional<std::array<int32_t, 3>> versionNumbers(std::string_view text) {
    std::array<int32_t, 3> numbers{};
    for (size_t at = 0; at < numbers.size(); ++at) {
        const size_t dot = text.find('.');
        const bool last = at + 1 == numbers.size();
        if (last != (dot == std::string_view::npos)) {
            return std::nullopt;
        }
        if (!readCount(text.substr(0, dot), numbers[at])) {
            return std::nullopt;
        }
        text.remove_prefix(last ? text.size() : dot + 1);
    }
    return numbers;
}

// Reads one of the lines after a save's version into it, unless the line
// isn't one a save holds, or its kind has been read already, and says
// whether it was read.
bool readLine(std::string_view line, Save& save,
              std::array<bool, kLines>& seen) {
    std::string_view word = takeWord(line);
    std::string_view value = takeWord(line);
    if (!atEnd(line)) {
        return false;
    }
    Line kind = Line::Best;
    Save read = save;
    if (word == "best" && readCount(value, read.bestSeconds)) {
        kind = Line::Best;
    } else if (word == "won" && readCount(value, read.runsWon)) {
        kind = Line::Won;
    } else if (word == "sound" && (value == "on" || value == "off")) {
        kind = Line::Sound;
        read.soundOff = value == "off";
    } else {
        return false;
    }
    bool& already = seen[static_cast<size_t>(kind)];
    if (already) {
        return false;
    }
    already = true;
    save = read;
    return true;
}

// Marks a reading as damaged, for a reason, with nothing kept of it.
SaveReading damaged(SaveReading reading, const std::string& why) {
    reading.kind = SaveKind::Damaged;
    reading.save = Save{};
    reading.why = why;
    return reading;
}

// Returns "line" and a line's number, such as "line 3", for a message.
std::string lineName(int32_t number) {
    return "line " + std::to_string(number);
}

} // namespace

// Writes a save as a few lines of text, naming this version of the game.
std::string writeSave(const Save& save) {
    std::string text{kHeading};
    text += "\nversion ";
    text += kGameVersion;
    text += "\nbest " + std::to_string(save.bestSeconds);
    text += "\nwon " + std::to_string(save.runsWon);
    text += save.soundOff ? "\nsound off\n" : "\nsound on\n";
    return text;
}

// Reads a save back from its text, from this version or an older one.
SaveReading readSave(std::string_view text) {
    SaveReading reading;
    const auto ours = versionNumbers(kGameVersion);
    bool headed = false;
    bool versioned = false;
    bool older = false;
    std::array<bool, kLines> seen{};
    int32_t number = 0;
    while (!text.empty()) {
        std::string_view line = text.substr(0, text.find('\n'));
        text.remove_prefix(std::min(line.size() + 1, text.size()));
        ++number;
        if (!line.empty() && line.back() == '\r') {
            line.remove_suffix(1);
        }
        if (atEnd(line)) {
            continue;
        }
        if (!headed) {
            if (line != kHeading) {
                return damaged(reading, "it doesn't begin \"wickstand "
                                        "save\", as a save does");
            }
            headed = true;
        } else if (!versioned) {
            std::string_view word = takeWord(line);
            std::string_view version = takeWord(line);
            const auto theirs = versionNumbers(version);
            if (word != "version" || !theirs || !atEnd(line) || !ours) {
                return damaged(reading, lineName(number) +
                                            " doesn't name a version, "
                                            "such as \"version 0.4.0\"");
            }
            reading.version = std::string(version);
            if (*theirs > *ours) {
                reading.kind = SaveKind::Newer;
                return reading;
            }
            older = *theirs < *ours;
            versioned = true;
        } else if (!readLine(line, reading.save, seen)) {
            if (!older) {
                return damaged(reading, lineName(number) +
                                            " isn't one this version "
                                            "writes");
            }
            ++reading.dropped;
        }
    }
    if (!versioned) {
        return damaged(reading, headed ? "it names no version"
                                       : "it's empty");
    }
    const bool whole = std::all_of(seen.begin(), seen.end(),
                                   [](bool line) { return line; });
    if (!older && !whole) {
        return damaged(reading, "it lacks a line this version writes");
    }
    reading.kind = older ? SaveKind::Older : SaveKind::Current;
    return reading;
}

// Applies one session's changes to the save another has written since.
Save mergeSave(const Save& stored, const Save& before, const Save& now) {
    Save merged = stored;
    merged.bestSeconds = std::max(stored.bestSeconds, now.bestSeconds);
    merged.runsWon = stored.runsWon + std::max(0, now.runsWon - before.runsWon);
    if (now.soundOff != before.soundOff) {
        merged.soundOff = now.soundOff;
    }
    return merged;
}
