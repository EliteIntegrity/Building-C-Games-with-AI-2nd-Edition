#include "Load.h"
#include <fstream>       // std::ifstream, to read a file
#include <iterator>      // std::istreambuf_iterator, to read a whole file
#include <optional>      // std::optional, for a file that can't be read
#include <set>           // std::set, for the ids written in cards.json and
                         // enemies.json
#include <system_error>  // std::error_code, so checking a file never throws
#include "Fields.h"
#include "Fingerprint.h"
#include "Json.h"
#include "Read.h"

namespace content
{

namespace
{

// The four files' names, as the folder has them and the problems say them
constexpr const char* CARDS_FILE = "cards.json";
constexpr const char* ENEMIES_FILE = "enemies.json";
constexpr const char* TUNING_FILE = "tuning.json";
constexpr const char* FINDS_FILE = "finds.json";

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

// The JSON in a file's text, if it's the shape the file must be: a list, or
// for tuning.json an object. Otherwise nothing, after adding the whole
// file's one problem: that it couldn't be read, isn't JSON, or isn't that
// shape, which mustBe names, as in "must be a list of cards"
std::optional<Parsed> parseFile(const char* file,
                                const std::optional<std::string>& text,
                                nlohmann::json::value_t shape,
                                const std::string& mustBe,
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
    if (parsed.value.type() != shape)
    {
        problems.push_back(
            Problem{file, "", mustBe + ", not " + shown(parsed.value)});
        return std::nullopt;
    }
    return parsed;
}

// Adds a file's own problem, if it has one, to the problems so far
void addFileProblems(const std::vector<Problem>& file,
                     std::vector<Problem>& problems)
{
    problems.insert(problems.end(), file.begin(), file.end());
}

// Checks the four files' text, or nothing for one that couldn't be read,
// against every rule in docs/DATA.md, file by file, and hands over what
// they hold, or every problem with them
Content load(const std::optional<std::string>& cardsText,
             const std::optional<std::string>& enemiesText,
             const std::optional<std::string>& tuningText,
             const std::optional<std::string>& findsText)
{
    using Shape = nlohmann::json::value_t;
    Content loaded;
    std::vector<Problem>& problems = loaded.problems;

    // Every file is read as JSON first, since an effect in any of them may
    // name a card in cards.json or an enemy in enemies.json. A file's own
    // problem waits for its turn, so the problems still come file by file
    std::vector<Problem> cardsFile;
    std::vector<Problem> enemiesFile;
    std::vector<Problem> tuningFile;
    std::vector<Problem> findsFile;
    const std::optional<Parsed> cards = parseFile(
        CARDS_FILE, cardsText, Shape::array, "must be a list of cards",
        cardsFile);
    const std::optional<Parsed> enemies = parseFile(
        ENEMIES_FILE, enemiesText, Shape::array, "must be a list of enemies",
        enemiesFile);
    const std::optional<Parsed> tuning = parseFile(
        TUNING_FILE, tuningText, Shape::object, "must be an object",
        tuningFile);
    const std::optional<Parsed> finds = parseFile(
        FINDS_FILE, findsText, Shape::array, "must be a list of finds",
        findsFile);

    // An add_card effect's card, and the starting deck, are checked against
    // the ids written in cards.json, and a summon effect's enemy against
    // those in enemies.json, wherever the effect is, only when that file is
    // a list
    std::set<std::string> cardIds;
    std::set<std::string> enemyIds;
    KnownIds known;
    if (cards.has_value())
    {
        cardIds = writtenIds(cards->value);
        known.cards = &cardIds;
    }
    if (enemies.has_value())
    {
        enemyIds = writtenIds(enemies->value);
        known.enemies = &enemyIds;
    }

    addFileProblems(cardsFile, problems);
    if (cards.has_value())
    {
        readCards(*cards, known, loaded.catalog, problems);
    }
    addFileProblems(enemiesFile, problems);
    if (enemies.has_value())
    {
        readEnemies(*enemies, known, loaded.catalog, problems);
    }
    addFileProblems(tuningFile, problems);
    if (tuning.has_value())
    {
        loaded.tuning = readTuning(*tuning, known.cards, problems);
    }
    addFileProblems(findsFile, problems);
    if (finds.has_value())
    {
        readFinds(*finds, known, loaded.catalog, problems);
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
                readFile(folder / TUNING_FILE), readFile(folder / FINDS_FILE));
}

Content loadText(const std::string& cards, const std::string& enemies,
                 const std::string& tuning, const std::string& finds)
{
    return load(cards, enemies, tuning, finds);
}

}
