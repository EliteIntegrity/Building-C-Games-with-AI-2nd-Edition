// How the look's words are measured and broken into lines, in the game's
// own font.
#include "look/fit.h"

#include <cstdio>

#include "art/art.h"
#include "look/words.h"
#include "rules/record.h"

namespace fit {

namespace {

// Breaks one run of words into lines no wider than a width at a scale.
void wrapInto(std::vector<std::string>& lines, std::string_view words,
              float width, float scale) {
    std::string line;
    size_t start = 0;
    while (start < words.size()) {
        size_t end = words.find(' ', start);
        if (end == std::string_view::npos) {
            end = words.size();
        }
        const std::string_view word = words.substr(start, end - start);
        std::string longer = line;
        longer += line.empty() ? "" : " ";
        longer += word;
        if (!line.empty() && widthOf(longer, scale) > width) {
            lines.push_back(line);
            line = std::string(word);
        } else {
            line = longer;
        }
        start = end + 1;
    }
    if (!line.empty()) {
        lines.push_back(line);
    }
}

// Returns a place with each character the font has no letter for, such
// as a letter beyond ASCII, written as a question mark, one to each
// character, however many bytes UTF-8 gives it.
std::string inTheFont(std::string_view place) {
    std::string shown;
    for (char c : place) {
        const auto byte = static_cast<unsigned char>(c);
        if (byte >= 0x80 && byte < 0xc0) {
            continue;  // the rest of a character already shown
        }
        shown += hasLetter(c) ? c : '?';
    }
    return shown;
}

} // namespace

// Returns how wide a line of words is in the font at a scale.
float widthOf(std::string_view words, float scale) {
    return static_cast<float>(textWidth(words)) * scale;
}

// Breaks words into lines no wider than a width at a scale.
std::vector<std::string> wrap(std::string_view words, float width,
                              float scale, bool breakSentences) {
    std::vector<std::string> lines;
    if (!breakSentences || widthOf(words, scale) <= width) {
        wrapInto(lines, words, width, scale);
        return lines;
    }
    size_t start = 0;
    while (start < words.size()) {
        size_t end = words.find(". ", start);
        end = end == std::string_view::npos ? words.size() : end + 1;
        wrapInto(lines, words.substr(start, end - start), width, scale);
        // The space after a sentence starts no line.
        start = end + 1;
    }
    return lines;
}

// Writes a time in whole seconds as minutes and seconds.
std::string minutesText(int32_t seconds) {
    char text[16];
    std::snprintf(text, sizeof text, "%d:%02d", seconds / 60, seconds % 60);
    return text;
}

// Returns the line a card writes of its number now and once taken.
std::string changeText(std::string_view now, std::string_view next) {
    std::string line(now);
    line += " ";
    line += kBecomes;
    line += " ";
    line += next;
    return line;
}

// Returns the title's line of the best time and the runs won.
std::string bestLine(const Save& save) {
    return std::string(kBestTime) + " " + minutesText(save.bestSeconds) +
           "   " + kRunsWon + " " + std::to_string(save.runsWon);
}

// Returns the title's line of the game's version.
std::string versionLine() {
    return std::string(kVersionWord) + " " + kGameVersion;
}

// Returns the title's two lines on the last session's crash log.
std::vector<std::string> crashLines(std::string_view where, float width) {
    const std::string_view told = kCrashTold;
    const size_t stop = told.find(". ");
    const std::string first(told.substr(0, stop + 1));
    const std::string lead = std::string(told.substr(stop + 2)) + " ";
    const std::string place = inTheFont(where);
    if (widthOf(lead + place) <= width) {
        return {first, lead + place};
    }
    // Too wide, it keeps its start and its file's name, with "..." for as
    // much of the middle as it must.
    const size_t slash = place.rfind('/');
    const std::string name =
        slash == std::string::npos ? place : place.substr(slash);
    std::string start =
        slash == std::string::npos ? "" : place.substr(0, slash);
    while (!start.empty() && widthOf(lead + start + "..." + name) > width) {
        start.pop_back();
    }
    return {first, lead + start + "..." + name};
}

} // namespace fit
