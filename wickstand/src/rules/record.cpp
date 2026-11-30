// Writing a run's record as lines of text, and reading it back.
//
// A record looks like this, one call to a line, with each row of identical
// steps given its steering across and down and how many steps it holds,
// each choice the place it was given, and each of the dev screen's calls
// the number it was given: the health it set, the upgrade it gave, by its
// place in Upgrade, or the time it skipped to, in seconds.
//
//     wickstand record
//     version 0.3.0
//     seed 1234567
//     step 0 0 300
//     light
//     step 100 0 45
//     choose 2
//     health 10
//     give 8
//     skip 150
#include "rules/record.h"

#include <algorithm>
#include <charconv>
#include <limits>
#include <system_error>
#include <type_traits>

#include "rules/world.h"

namespace {

// The first line of every record, so that other text isn't taken for one.
constexpr std::string_view kHeading = "wickstand record";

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

// Reads a word as a whole number, and says whether all of it was one.
template <typename Number>
bool readNumber(std::string_view word, Number& value) {
    const char* end = word.data() + word.size();
    auto [stop, error] = std::from_chars(word.data(), end, value);
    return !word.empty() && error == std::errc{} && stop == end;
}

// Reads the steering across and down and the count of a row of steps.
bool readSteps(std::string_view& line, Call& call) {
    int32_t x = 0;
    int32_t y = 0;
    int32_t count = 0;
    if (!readNumber(takeWord(line), x) || !readNumber(takeWord(line), y) ||
        !readNumber(takeWord(line), count)) {
        return false;
    }
    if (x < -100 || x > 100 || y < -100 || y > 100 || count < 1) {
        return false;
    }
    call.kind = CallKind::Step;
    call.x = static_cast<int8_t>(x);
    call.y = static_cast<int8_t>(y);
    call.count = count;
    return true;
}

// Reads the place a choice was given, which may be any whole number, since
// the record keeps even the choices that took nothing.
bool readChoice(std::string_view& line, Call& call) {
    int32_t place = 0;
    if (!readNumber(takeWord(line), place)) {
        return false;
    }
    call.kind = CallKind::Choose;
    call.place = place;
    return true;
}

// The dev screen's kinds of call, in the order of CallKind.
constexpr CallKind kDevCalls[] = {CallKind::Health, CallKind::Give,
                                  CallKind::Skip};

// Returns the word one of the dev screen's calls begins with in a record's
// text, or an empty word for a call that isn't one of them.
std::string_view devWord(CallKind kind) {
    switch (kind) {
    case CallKind::Health:
        return "health";
    case CallKind::Give:
        return "give";
    case CallKind::Skip:
        return "skip";
    case CallKind::Light:
    case CallKind::Step:
    case CallKind::Choose:
        break;
    }
    return {};
}

// Returns the dev screen's kind of call that a line's first word begins,
// or nothing if the word begins none of them.
std::optional<CallKind> devCallFor(std::string_view word) {
    for (CallKind kind : kDevCalls) {
        if (devWord(kind) == word) {
            return kind;
        }
    }
    return std::nullopt;
}

// Reads the whole number one of the dev screen's calls was given, which
// may be any, since the record keeps even the calls that changed nothing.
// A give's is an Upgrade's number, though, which can be no more than its
// type holds, so that every give the run can note reads back as it was.
bool readDevCall(CallKind kind, std::string_view& line, Call& call) {
    int32_t value = 0;
    if (!readNumber(takeWord(line), value)) {
        return false;
    }
    using UpgradeNumber = std::underlying_type_t<Upgrade>;
    if (kind == CallKind::Give &&
        (value < 0 || value > std::numeric_limits<UpgradeNumber>::max())) {
        return false;
    }
    call.kind = kind;
    call.value = value;
    return true;
}

} // namespace

// Writes a record as lines of text, to keep or to send.
std::string writeRecord(const Record& record) {
    std::string text{kHeading};
    text += "\nversion " + record.version;
    text += "\nseed " + std::to_string(record.seed) + "\n";
    for (const Call& call : record.calls) {
        switch (call.kind) {
        case CallKind::Light:
            text += "light\n";
            break;
        case CallKind::Step:
            text += "step " + std::to_string(call.x) + " " +
                    std::to_string(call.y) + " " +
                    std::to_string(call.count) + "\n";
            break;
        case CallKind::Choose:
            text += "choose " + std::to_string(call.place) + "\n";
            break;
        case CallKind::Health:
        case CallKind::Give:
        case CallKind::Skip:
            text += std::string(devWord(call.kind)) + " " +
                    std::to_string(call.value) + "\n";
            break;
        }
    }
    return text;
}

// Reads a record back from text, or gives nothing if the text isn't one.
std::optional<Record> readRecord(std::string_view text) {
    Record record;
    bool headed = false;
    bool versioned = false;
    bool seeded = false;
    while (!text.empty()) {
        std::string_view line = text.substr(0, text.find('\n'));
        text.remove_prefix(std::min(line.size() + 1, text.size()));
        if (!line.empty() && line.back() == '\r') {
            line.remove_suffix(1);
        }
        if (line.empty()) {
            continue;
        }
        if (!headed) {
            if (line != kHeading) {
                return std::nullopt;
            }
            headed = true;
            continue;
        }
        std::string_view word = takeWord(line);
        if (word == "version") {
            record.version = std::string(takeWord(line));
            versioned = !record.version.empty();
        } else if (word == "seed") {
            seeded = readNumber(takeWord(line), record.seed);
        } else if (word == "light") {
            record.calls.push_back(Call{CallKind::Light});
        } else if (word == "step") {
            Call call;
            if (!readSteps(line, call)) {
                return std::nullopt;
            }
            record.calls.push_back(call);
        } else if (word == "choose") {
            Call call;
            if (!readChoice(line, call)) {
                return std::nullopt;
            }
            record.calls.push_back(call);
        } else {
            std::optional<CallKind> dev = devCallFor(word);
            Call call;
            if (!dev || !readDevCall(*dev, line, call)) {
                return std::nullopt;
            }
            record.calls.push_back(call);
        }
        // Anything more on the line means it isn't one of a record's lines.
        if (!takeWord(line).empty()) {
            return std::nullopt;
        }
    }
    if (!headed || !versioned || !seeded) {
        return std::nullopt;
    }
    return record;
}
