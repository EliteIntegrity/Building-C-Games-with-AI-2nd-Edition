// How the loader reads the data folder's six files, hands each to its
// reader, and gives back the catalog or every problem, as Load.h says.
#include "Load.h"
#include <fstream>       // std::ifstream, to read a file
#include <iterator>      // std::istreambuf_iterator, to read a whole file
#include <optional>      // std::optional, for a file that can't be read
#include <set>           // std::set, for the ids written in cards.json,
                         // enemies.json and finds.json
#include <system_error>  // std::error_code, so checking a file never throws
#include <utility>       // std::move, to keep what a file holds
#include "Fields.h"
#include "Fingerprint.h"
#include "Json.h"
#include "Read.h"

namespace content
{

namespace
{

// The six files' names, as the folder has them and the problems say them
constexpr const char* CARDS_FILE = "cards.json";
constexpr const char* ENEMIES_FILE = "enemies.json";
constexpr const char* TUNING_FILE = "tuning.json";
constexpr const char* FINDS_FILE = "finds.json";
constexpr const char* ENCOUNTERS_FILE = "encounters.json";
constexpr const char* DISCOVERIES_FILE = "discoveries.json";

// The six files' text, as the loader is handed it: each one's text, or
// nothing for one that couldn't be read
struct Texts
{
    std::optional<std::string> cards;
    std::optional<std::string> enemies;
    std::optional<std::string> tuning;
    std::optional<std::string> finds;
    std::optional<std::string> encounters;
    std::optional<std::string> discoveries;

    // From Chapter 16: whether encounters.json and discoveries.json were
    // handed over at all. loadText() may be handed neither, and then nothing
    // is checked of it
    bool hasEncounters = true;
    bool hasDiscoveries = true;
};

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

// A file read as JSON, before it's checked
struct ParsedFile
{
    // The JSON it holds, if it's the shape the file must be
    std::optional<Parsed> parsed;

    // Otherwise its one problem, which waits for its turn, so the problems
    // still come file by file
    std::vector<Problem> problems;
};

// The JSON in a file's text, if it's the shape the file must be: a list, or
// for tuning.json an object. Otherwise nothing, with the whole file's one
// problem: that it couldn't be read, isn't JSON, or isn't that shape, which
// mustBe names, as in "must be a list of cards". A file that wasn't handed
// over at all has nothing and no problem, since nothing is checked of it
ParsedFile parseFile(const char* file, const std::optional<std::string>& text,
                     nlohmann::json::value_t shape, const std::string& mustBe,
                     bool handed = true)
{
    ParsedFile read;
    if (!handed)
    {
        return read;
    }
    if (!text.has_value())
    {
        read.problems.push_back(
            Problem{file, "", "is missing, or can't be read"});
        return read;
    }
    Parsed parsed = parseJson(*text);
    if (!parsed.valid)
    {
        read.problems.push_back(
            Problem{file, "",
                    "isn't valid JSON: reading stopped at line " +
                        std::to_string(parsed.line)});
        return read;
    }
    if (parsed.value.type() != shape)
    {
        read.problems.push_back(
            Problem{file, "", mustBe + ", not " + shown(parsed.value)});
        return read;
    }
    read.parsed = std::move(parsed);
    return read;
}

// Adds a file's own problem, if it has one, to the problems so far
void addFileProblems(const ParsedFile& file, std::vector<Problem>& problems)
{
    problems.insert(problems.end(), file.problems.begin(),
                    file.problems.end());
}

// The ids written in a file's list, if it's a list, which then become the
// known ids of their kind. Otherwise none are known, and none are judged
const std::set<std::string>* knownIds(const ParsedFile& file,
                                      std::set<std::string>& ids)
{
    if (!file.parsed.has_value())
    {
        return nullptr;
    }
    ids = writtenIds(file.parsed->value);
    return &ids;
}

// Checks the six files' text against every rule in docs/DATA.md, file by
// file, and hands over what they hold, or every problem with them
Content load(const Texts& texts)
{
    using Shape = nlohmann::json::value_t;
    Content loaded;
    std::vector<Problem>& problems = loaded.problems;

    // Every file is read as JSON first, since an effect in any of them may
    // name a card in cards.json or an enemy in enemies.json, and from
    // Chapter 16 an outcome may name a find in finds.json
    const ParsedFile cards = parseFile(CARDS_FILE, texts.cards, Shape::array,
                                       "must be a list of cards");
    const ParsedFile enemies =
        parseFile(ENEMIES_FILE, texts.enemies, Shape::array,
                  "must be a list of enemies");
    const ParsedFile tuning = parseFile(TUNING_FILE, texts.tuning,
                                        Shape::object, "must be an object");
    const ParsedFile finds = parseFile(FINDS_FILE, texts.finds, Shape::array,
                                       "must be a list of finds");
    const ParsedFile encounters =
        parseFile(ENCOUNTERS_FILE, texts.encounters, Shape::array,
                  "must be a list of encounters", texts.hasEncounters);
    const ParsedFile discoveries =
        parseFile(DISCOVERIES_FILE, texts.discoveries, Shape::array,
                  "must be a list of discoveries", texts.hasDiscoveries);

    // A card, an enemy or a find named anywhere is checked against the ids
    // written in its file, only when that file is a list
    std::set<std::string> cardIds;
    std::set<std::string> enemyIds;
    std::set<std::string> findIds;
    KnownIds known;
    known.cards = knownIds(cards, cardIds);
    known.enemies = knownIds(enemies, enemyIds);
    known.finds = knownIds(finds, findIds);

    addFileProblems(cards, problems);
    if (cards.parsed.has_value())
    {
        readCards(*cards.parsed, known, loaded.catalog, problems);
    }
    addFileProblems(enemies, problems);
    if (enemies.parsed.has_value())
    {
        readEnemies(*enemies.parsed, known, loaded.catalog, problems);
    }
    addFileProblems(tuning, problems);
    if (tuning.parsed.has_value())
    {
        loaded.tuning = readTuning(*tuning.parsed, known.cards, problems);
    }
    addFileProblems(finds, problems);
    if (finds.parsed.has_value())
    {
        readFinds(*finds.parsed, known, loaded.catalog, problems);
    }
    addFileProblems(encounters, problems);
    if (encounters.parsed.has_value())
    {
        readEncounters(*encounters.parsed, known, loaded.catalog, problems);
    }
    addFileProblems(discoveries, problems);
    if (discoveries.parsed.has_value())
    {
        readDiscoveries(*discoveries.parsed, known, loaded.catalog,
                        problems);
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
    Texts texts;
    texts.cards = readFile(folder / CARDS_FILE);
    texts.enemies = readFile(folder / ENEMIES_FILE);
    texts.tuning = readFile(folder / TUNING_FILE);
    texts.finds = readFile(folder / FINDS_FILE);
    texts.encounters = readFile(folder / ENCOUNTERS_FILE);
    texts.discoveries = readFile(folder / DISCOVERIES_FILE);
    return load(texts);
}

Content loadText(const std::string& cards, const std::string& enemies,
                 const std::string& tuning, const std::string& finds,
                 const std::optional<std::string>& encounters,
                 const std::optional<std::string>& discoveries)
{
    Texts texts;
    texts.cards = cards;
    texts.enemies = enemies;
    texts.tuning = tuning;
    texts.finds = finds;
    texts.encounters = encounters;
    texts.discoveries = discoveries;
    texts.hasEncounters = encounters.has_value();
    texts.hasDiscoveries = discoveries.has_value();
    return load(texts);
}

}
