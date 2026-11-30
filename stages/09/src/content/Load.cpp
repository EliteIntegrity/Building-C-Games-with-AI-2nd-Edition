#include "Load.h"
#include <fstream>       // std::ifstream, to read a file
#include <iterator>      // std::istreambuf_iterator, to read a whole file
#include <optional>      // std::optional, for a file that can't be read
#include <set>           // std::set, for the cards' ids as written
#include <system_error>  // std::error_code, so checking a file never throws
#include "Fingerprint.h"
#include "Json.h"
#include "Read.h"

namespace content
{

namespace
{

// The three files' names, as the folder has them and the problems say them
constexpr const char* CARDS_FILE = "cards.json";
constexpr const char* ENEMIES_FILE = "enemies.json";
constexpr const char* TUNING_FILE = "tuning.json";

// The whole of a file, or nothing if it isn't there or can't be read
std::optional<std::string> readFile(const std::filesystem::path& path)
{
    std::error_code error;
    if (!std::filesystem::is_regular_file(path, error))
    {
        return std::nullopt;
    }
    std::ifstream file(path, std::ios::binary);
    if (!file.is_open())
    {
        return std::nullopt;
    }
    std::string text((std::istreambuf_iterator<char>(file)),
                     std::istreambuf_iterator<char>());
    if (file.bad())
    {
        return std::nullopt;
    }
    return text;
}

// The JSON in a file's text, or nothing after adding the whole file's one
// problem: that it couldn't be read, or isn't JSON
std::optional<Parsed> parseFile(const char* file,
                                const std::optional<std::string>& text,
                                std::vector<Problem>& problems)
{
    if (!text.has_value())
    {
        problems.push_back(Problem{file, "", "is missing, or can't be read"});
        return std::nullopt;
    }
    Parsed parsed = parseJson(*text);
    if (!parsed.valid)
    {
        problems.push_back(
            Problem{file, "",
                    "isn't valid JSON: reading stopped at line " +
                        std::to_string(parsed.line)});
        return std::nullopt;
    }
    return parsed;
}

// Checks the three files' text, or nothing for one that couldn't be read,
// against every rule in docs/DATA.md, file by file, and hands over what
// they hold, or every problem with them
Content load(const std::optional<std::string>& cardsText,
             const std::optional<std::string>& enemiesText,
             const std::optional<std::string>& tuningText)
{
    Content loaded;
    std::vector<Problem>& problems = loaded.problems;

    // A file that isn't a list, or for tuning.json an object, has only that
    // problem. The starting deck is checked against the cards' ids only
    // when cards.json is a list
    std::optional<std::set<std::string>> cardIds;
    const std::optional<Parsed> cards =
        parseFile(CARDS_FILE, cardsText, problems);
    if (cards.has_value() && cards->value.is_array())
    {
        cardIds = readCards(*cards, loaded.catalog, problems);
    }
    else if (cards.has_value())
    {
        problems.push_back(Problem{CARDS_FILE, "",
                                   "must be a list of cards, not " +
                                       shown(cards->value)});
    }

    const std::optional<Parsed> enemies =
        parseFile(ENEMIES_FILE, enemiesText, problems);
    if (enemies.has_value() && enemies->value.is_array())
    {
        readEnemies(*enemies, loaded.catalog, problems);
    }
    else if (enemies.has_value())
    {
        problems.push_back(Problem{ENEMIES_FILE, "",
                                   "must be a list of enemies, not " +
                                       shown(enemies->value)});
    }

    const std::optional<Parsed> tuning =
        parseFile(TUNING_FILE, tuningText, problems);
    if (tuning.has_value() && tuning->value.is_object())
    {
        loaded.tuning = readTuning(
            *tuning, cardIds.has_value() ? &*cardIds : nullptr, problems);
    }
    else if (tuning.has_value())
    {
        problems.push_back(Problem{
            TUNING_FILE, "", "must be an object, not " + shown(tuning->value)});
    }

    // With any problem, nothing is handed over, so nothing half loaded can
    // be played by mistake
    if (!problems.empty())
    {
        loaded.catalog = rules::Catalog{};
        loaded.tuning = Tuning{};
        return loaded;
    }
    loaded.fingerprint = fingerprintOf(loaded.catalog, loaded.tuning);
    return loaded;
}

}

Content loadFolder(const std::filesystem::path& folder)
{
    return load(readFile(folder / CARDS_FILE), readFile(folder / ENEMIES_FILE),
                readFile(folder / TUNING_FILE));
}

Content loadText(const std::string& cards, const std::string& enemies,
                 const std::string& tuning)
{
    return load(cards, enemies, tuning);
}

}
