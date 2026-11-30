// The helpers for the tests of the data files, as DataHelpers.h gives
// them.
#include "DataHelpers.h"
#include <algorithm>   // std::reverse and std::sort, for fields and problems
#include <cstddef>     // std::size_t, for places in text
#include <fstream>     // std::ifstream, to read files
#include <sstream>     // std::ostringstream, to read a whole file
#include <tuple>       // std::tie, to sort problems

using namespace rules;

namespace
{

// The data's words for each of the vocabulary's lists, in the order the
// rules list their values
const char* const DO_WORDS[] = {"damage",       "guard",        "draw",
                                "gain_stamina", "change_light", "set_light",
                                "apply_status", "add_card",     "heal",
                                "summon"};
const char* const TARGET_WORDS[] = {"chosen", "self", "all_enemies",
                                    "random_enemy", "hero"};
const char* const STATUS_WORDS[] = {"might", "footing", "bleed", "shaken",
                                    "exposed"};
const char* const PILE_WORDS[] = {"hand", "discard_pile"};
const char* const CONDITION_WORDS[] = {"always",         "in_dark",
                                       "not_dark",       "light_at_least",
                                       "light_at_most",  "light_is"};
const char* const MOMENT_WORDS[] = {"fight_start",   "turn_start",
                                    "turn_end",      "card_played",
                                    "light_changed", "hurt",
                                    "enemy_died",    "fight_end",
                                    "place_entered", "light_fell"};
const char* const PERK_WORDS[] = {"ignore_dark_damage", "dark_hits_harder",
                                  "see_intentions_in_dim", "map_sight",
                                  "survive_once"};

// The data's word for a value, from its list's words, or the value's number
// if the list hasn't one for it
template <typename Value, std::size_t Count>
std::string wordOf(Value value, const char* const (&words)[Count])
{
    const auto place = static_cast<std::size_t>(value);
    if (place < Count)
    {
        return words[place];
    }
    return "value " + std::to_string(static_cast<int>(value));
}

// What an effect adds to its text in effectsText() for Chapter 11's and 12's
// fields: nothing, for an effect that has only Chapter 8's
std::string newFieldsText(const Effect& effect)
{
    std::string text;
    if (effect.kind == EffectKind::ApplyStatus)
    {
        text += " " + wordOf(effect.status, STATUS_WORDS);
    }
    if (effect.kind == EffectKind::AddCard)
    {
        text += " " + effect.card + " to " + wordOf(effect.pile, PILE_WORDS);
    }
    if (effect.kind == EffectKind::Summon)
    {
        text += " " + effect.enemy;
    }
    if (effect.condition != Condition::Always)
    {
        text += " if " + wordOf(effect.condition, CONDITION_WORDS);
        if (effect.condition != Condition::InDark &&
            effect.condition != Condition::NotDark)
        {
            text += " " + std::to_string(effect.conditionAmount);
        }
    }
    return text;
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

Fields triggerWith(const std::string& moment,
                   const std::vector<Fields>& effects)
{
    std::vector<std::string> list;
    for (const Fields& effect : effects)
    {
        list.push_back(objectText(effect));
    }
    return {{"moment", "\"" + moment + "\""}, {"effects", listText(list)}};
}

Fields testGear()
{
    return {{"id", R"("test_gear")"},
            {"name", R"("Test Gear")"},
            {"kind", R"("gear")"},
            {"rarity", R"("common")"},
            {"cost", "1"},
            {"text", R"("At the start of each of your turns, gain 2 Guard")"},
            {"effects", "[]"},
            {"triggers", listText({objectText(
                             triggerWith("turn_start", {testEffect()}))})}};
}

Fields testFind()
{
    return testFindWith({triggerWith("fight_start", {testEffect()})}, {},
                        "Start each fight with 2 Guard");
}

Fields testFindWith(const std::vector<Fields>& triggers,
                    const std::vector<Fields>& perks, const std::string& text)
{
    Fields find = {{"id", R"("test_find")"},
                   {"name", R"("Test Find")"},
                   {"text", "\"" + text + "\""}};
    std::vector<std::string> triggerList;
    for (const Fields& trigger : triggers)
    {
        triggerList.push_back(objectText(trigger));
    }
    std::vector<std::string> perkList;
    for (const Fields& perk : perks)
    {
        perkList.push_back(objectText(perk));
    }
    if (!triggerList.empty())
    {
        find.push_back({"triggers", listText(triggerList)});
    }
    if (!perkList.empty())
    {
        find.push_back({"perks", listText(perkList)});
    }
    return find;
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
                             dataText("tuning.json"), dataText("finds.json"));
}

content::Content loadWithEnemy(const std::string& enemy)
{
    return content::loadText(dataText("cards.json"),
                             withFirst(dataText("enemies.json"), enemy),
                             dataText("tuning.json"), dataText("finds.json"));
}

content::Content loadWithTuning(const std::string& tuning)
{
    return content::loadText(dataText("cards.json"),
                             dataText("enemies.json"), tuning,
                             dataText("finds.json"));
}

content::Content loadWithFind(const std::string& find)
{
    return content::loadText(dataText("cards.json"),
                             dataText("enemies.json"),
                             dataText("tuning.json"),
                             withFirst(dataText("finds.json"), find));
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
        text += wordOf(effect.kind, DO_WORDS) + " " +
                std::to_string(effect.amount) + " x" +
                std::to_string(effect.times) + " at " +
                wordOf(effect.target, TARGET_WORDS) + newFieldsText(effect);
    }
    return text;
}

std::string triggersText(const std::vector<Trigger>& triggers)
{
    std::string text;
    for (const Trigger& trigger : triggers)
    {
        if (!text.empty())
        {
            text += " | ";
        }
        text += wordOf(trigger.moment, MOMENT_WORDS) + ": " +
                effectsText(trigger.effects);
    }
    return text;
}

std::string perksText(const std::vector<Perk>& perks)
{
    std::string text;
    for (const Perk& perk : perks)
    {
        if (!text.empty())
        {
            text += ", ";
        }
        text += wordOf(perk.kind, PERK_WORDS);
        if (perk.amount != 0)
        {
            text += " " + std::to_string(perk.amount);
        }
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
