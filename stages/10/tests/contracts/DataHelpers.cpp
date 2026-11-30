#include "DataHelpers.h"
#include <algorithm>   // std::reverse and std::sort, for fields and problems
#include <cstddef>     // std::size_t, for places in text
#include <fstream>     // std::ifstream, to read files
#include <sstream>     // std::ostringstream, to read a whole file
#include <tuple>       // std::tie, to sort problems

using namespace rules;

namespace
{

// The data's word for a kind of effect
std::string doWord(EffectKind kind)
{
    switch (kind)
    {
    case EffectKind::Damage:
        return "damage";
    case EffectKind::Guard:
        return "guard";
    case EffectKind::Draw:
        return "draw";
    case EffectKind::GainStamina:
        return "gain_stamina";
    case EffectKind::ChangeLight:
        return "change_light";
    case EffectKind::SetLight:
        return "set_light";
    }
    return "kind " + std::to_string(static_cast<int>(kind));
}

// The data's word for a target
std::string targetWord(Target target)
{
    switch (target)
    {
    case Target::Chosen:
        return "chosen";
    case Target::Self:
        return "self";
    case Target::AllEnemies:
        return "all_enemies";
    case Target::RandomEnemy:
        return "random_enemy";
    case Target::Hero:
        return "hero";
    }
    return "target " + std::to_string(static_cast<int>(target));
}

// The problems as text, one to a line, or "no problems"
std::string problemsText(const std::vector<content::Problem>& problems)
{
    if (problems.empty())
    {
        return "no problems";
    }
    std::string text;
    for (const content::Problem& problem : problems)
    {
        text += "\n  " + problem.file + ", " + problem.entry + ": " +
                problem.what;
    }
    return text;
}

// Fails the test it's in, and lists the problems, if data/ has any
const content::Content& checkedRealData()
{
    const content::Content& data = realData();
    REQUIRE_MESSAGE(data.problems.empty(), "data/ has problems:",
                    problemsText(data.problems));
    return data;
}

}

const content::Content& realData()
{
    static const content::Content data = content::loadFolder(DATA_DIR);
    return data;
}

Catalog starterCatalog()
{
    return checkedRealData().catalog;
}

std::vector<std::string> starterDeck()
{
    return checkedRealData().tuning.startingDeck;
}

std::string readText(const std::string& path)
{
    std::ifstream file(path, std::ios::binary);
    std::ostringstream text;
    text << file.rdbuf();
    return text.str();
}

std::string dataText(const std::string& file)
{
    const std::string text = readText(std::string(DATA_DIR) + "/" + file);
    REQUIRE_MESSAGE(!text.empty(), "data/", file, " is missing or empty");
    return text;
}

std::string objectText(const Fields& fields)
{
    std::string text = "{";
    for (std::size_t place = 0; place < fields.size(); ++place)
    {
        if (place > 0)
        {
            text += ", ";
        }
        text += "\"" + fields[place].first + "\": " + fields[place].second;
    }
    return text + "}";
}

std::string listText(const std::vector<std::string>& values)
{
    std::string text = "[";
    for (std::size_t place = 0; place < values.size(); ++place)
    {
        if (place > 0)
        {
            text += ", ";
        }
        text += values[place];
    }
    return text + "]";
}

Fields with(Fields fields, const std::string& name, const std::string& value)
{
    for (auto& field : fields)
    {
        if (field.first == name)
        {
            field.second = value;
            return fields;
        }
    }
    fields.push_back({name, value});
    return fields;
}

Fields without(Fields fields, const std::string& name)
{
    for (auto field = fields.begin(); field != fields.end(); ++field)
    {
        if (field->first == name)
        {
            fields.erase(field);
            return fields;
        }
    }
    return fields;
}

Fields reversed(Fields fields)
{
    std::reverse(fields.begin(), fields.end());
    return fields;
}

Fields testCard()
{
    return testCardWith({testEffect()});
}

Fields testEffect()
{
    return {{"do", R"("guard")"}, {"amount", "2"}, {"target", R"("self")"}};
}

Fields testCardWith(const std::vector<Fields>& effects)
{
    std::vector<std::string> list;
    for (const Fields& effect : effects)
    {
        list.push_back(objectText(effect));
    }
    return {{"id", R"("test_card")"},
            {"name", R"("Test Card")"},
            {"kind", R"("skill")"},
            {"rarity", R"("common")"},
            {"cost", "1"},
            {"text", R"("Gain 2 Guard")"},
            {"effects", listText(list)}};
}

Fields testEnemy()
{
    return testEnemyWith({testMove()}, {"jab"});
}

Fields testMove()
{
    return {{"id", R"("jab")"},
            {"name", R"("Jab")"},
            {"kind", R"("attack")"},
            {"effects", listText({objectText(jabEffect())})}};
}

Fields jabEffect()
{
    return {{"do", R"("damage")"}, {"amount", "2"}, {"target", R"("hero")"}};
}

Fields testEnemyWith(const std::vector<Fields>& moves,
                     const std::vector<std::string>& pattern)
{
    std::vector<std::string> moveList;
    for (const Fields& move : moves)
    {
        moveList.push_back(objectText(move));
    }
    std::vector<std::string> ids;
    for (const std::string& id : pattern)
    {
        ids.push_back("\"" + id + "\"");
    }
    return {{"id", R"("test_enemy")"},
            {"name", R"("Test Enemy")"},
            {"health", "12"},
            {"moves", listText(moveList)},
            {"pattern", listText(ids)}};
}

Fields testTuning()
{
    return {{"startingHealth", "50"},
            {"startingDeck", R"(["brace", "pick_swing"])"}};
}

std::string withFirst(const std::string& list, const std::string& entry)
{
    const std::size_t open = list.find('[');
    REQUIRE(open != std::string::npos);
    const std::size_t next = list.find_first_not_of(" \t\r\n", open + 1);
    REQUIRE(next != std::string::npos);
    const std::string between = list[next] == ']' ? "" : ", ";
    return list.substr(0, open + 1) + entry + between +
           list.substr(open + 1);
}

std::string withLast(const std::string& list, const std::string& entry)
{
    const std::size_t close = list.rfind(']');
    REQUIRE(close != std::string::npos);
    REQUIRE(close > 0);
    const std::size_t before = list.find_last_not_of(" \t\r\n", close - 1);
    REQUIRE(before != std::string::npos);
    const std::string between = list[before] == '[' ? "" : ", ";
    return list.substr(0, close) + between + entry + list.substr(close);
}

content::Content loadWithCard(const std::string& card)
{
    return content::loadText(withFirst(dataText("cards.json"), card),
                             dataText("enemies.json"),
                             dataText("tuning.json"));
}

content::Content loadWithEnemy(const std::string& enemy)
{
    return content::loadText(dataText("cards.json"),
                             withFirst(dataText("enemies.json"), enemy),
                             dataText("tuning.json"));
}

content::Content loadWithTuning(const std::string& tuning)
{
    return content::loadText(dataText("cards.json"),
                             dataText("enemies.json"), tuning);
}

std::vector<content::Problem> sorted(std::vector<content::Problem> problems)
{
    std::sort(problems.begin(), problems.end(),
              [](const content::Problem& a, const content::Problem& b)
              {
                  return std::tie(a.file, a.entry, a.what) <
                         std::tie(b.file, b.entry, b.what);
              });
    return problems;
}

std::string effectsText(const std::vector<Effect>& effects)
{
    std::string text;
    for (const Effect& effect : effects)
    {
        if (!text.empty())
        {
            text += "; ";
        }
        text += doWord(effect.kind) + " " + std::to_string(effect.amount) +
                " x" + std::to_string(effect.times) + " at " +
                targetWord(effect.target);
    }
    return text;
}

namespace doctest
{

String StringMaker<content::Problem>::convert(
    const content::Problem& problem)
{
    const std::string text =
        "{" + problem.file + ", " + problem.entry + ", " + problem.what + "}";
    return String(text.c_str());
}

String StringMaker<std::vector<content::Problem>>::convert(
    const std::vector<content::Problem>& problems)
{
    return String(problemsText(problems).c_str());
}

}
