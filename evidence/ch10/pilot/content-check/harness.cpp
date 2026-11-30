// A check that two builds of content behave the same. It loads a corpus of
// data, good and bad, with content::loadText() and content::loadFolder(),
// and writes what each load hands over. It's built once with the content
// sources from before a change and once with those after, and the two
// outputs must be the same, byte for byte.
//
//     check.exe <data folder> <work folder> <output file> <whats file>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <utility>
#include <vector>
#include <nlohmann/json.hpp>
#include "content/Load.h"
#include "rules/Hash.h"

namespace fs = std::filesystem;
using ojson = nlohmann::ordered_json;
using Pointer = ojson::json_pointer;

namespace
{

std::string readAll(const fs::path& path)
{
    std::ifstream file(path, std::ios::binary);
    std::ostringstream text;
    text << file.rdbuf();
    return text.str();
}

void writeAll(const fs::path& path, const std::string& text)
{
    std::ofstream file(path, std::ios::binary);
    file << text;
}

std::string hex(std::uint64_t value)
{
    char text[17];
    std::snprintf(text, sizeof text, "%016llx",
                  static_cast<unsigned long long>(value));
    return text;
}

std::string effectsText(const std::vector<rules::Effect>& effects)
{
    std::string text;
    for (const rules::Effect& e : effects)
    {
        text += std::to_string(static_cast<int>(e.kind)) + "," +
                std::to_string(e.amount) + "," + std::to_string(e.times) +
                "," + std::to_string(static_cast<int>(e.target)) + ";";
    }
    return text;
}

std::string catalogText(const content::Content& loaded)
{
    std::string text;
    for (const auto& [id, c] : loaded.catalog.cards)
    {
        text += "C " + id + "|" + c.id + "|" + c.name + "|" + c.text + "|" +
                std::to_string(static_cast<int>(c.kind)) + "|" +
                std::to_string(static_cast<int>(c.rarity)) + "|" +
                std::to_string(c.cost) + "|" + effectsText(c.effects) + "\n";
    }
    for (const auto& [id, e] : loaded.catalog.enemies)
    {
        text += "E " + id + "|" + e.id + "|" + e.name + "|" +
                std::to_string(e.health) + "|";
        for (const rules::MoveDef& m : e.moves)
        {
            text += "[" + m.id + "," + m.name + "," +
                    std::to_string(static_cast<int>(m.kind)) + "," +
                    effectsText(m.effects) + "]";
        }
        text += "|";
        for (const std::string& p : e.pattern)
        {
            text += p + ",";
        }
        text += "\n";
    }
    return text;
}

// Everything a load handed over. The catalog is written in full only when
// full is set, and otherwise as a hash, to keep the output small
std::string describe(const content::Content& loaded, bool full)
{
    std::string text;
    for (const content::Problem& p : loaded.problems)
    {
        text += "P " + p.file + "|" + p.entry + "|" + p.what + "\n";
    }
    text += "F " + hex(loaded.fingerprint) + "\n";
    text += "T " + std::to_string(loaded.tuning.startingHealth);
    for (const std::string& id : loaded.tuning.startingDeck)
    {
        text += " " + id;
    }
    text += "\n";
    const std::string catalog = catalogText(loaded);
    text += full ? catalog : "K " + hex(rules::fnv1a(catalog)) + " " +
                                 std::to_string(loaded.catalog.cards.size()) +
                                 " " +
                                 std::to_string(loaded.catalog.enemies.size()) +
                                 "\n";
    return text;
}

// A small fixed random number generator, so every build makes the same
// corpus
struct Random
{
    std::uint64_t state = 88172645463325252ull;

    std::uint64_t next()
    {
        state ^= state << 13;
        state ^= state >> 7;
        state ^= state << 17;
        return state;
    }

    std::size_t below(std::size_t count)
    {
        return static_cast<std::size_t>(next() % count);
    }
};

// Raw JSON a value can become
const std::vector<std::string> TOKENS = {
    "null", "true", "false",
    "0", "1", "2", "3", "4", "5", "6", "8", "9", "10", "11", "12", "24", "50",
    "-1", "-2", "-9", "-10", "-11", "-999", "998", "999", "1000",
    "4294967297", "-4294967295", "4294967298", "4294967346",
    "9223372036854775807", "9223372036854775808",
    "-9223372036854775808", "-9223372036854775809",
    "18446744073709551615", "18446744073709551616", "18446744073709551617",
    "1.5", "1.0", "0.0", "-0.0", "-0", "1e2", "5e1", "1E0", "2.5", "50.5",
    "1e400", "-1e400", "1e-400",
    R"("")", R"("x")", R"("a")", R"("Bad Id")", R"("Test_Card")",
    R"("test-card")", R"("_card")", R"("2nd_card")", R"("card_2")",
    R"("attack")", R"("skill")", R"("gear")", R"("Attack")", R"("guard")",
    R"("trick")", R"("starter")", R"("common")", R"("uncommon")",
    R"("rare")", R"("legendary")",
    R"("damage")", R"("draw")", R"("gain_stamina")", R"("change_light")",
    R"("set_light")", R"("heal")", R"("Damage")",
    R"("chosen")", R"("self")", R"("all_enemies")", R"("random_enemy")",
    R"("hero")", R"("enemy")",
    R"("jab")", R"("bite")", R"("hunker")", R"("swoop")", R"("brace")",
    R"("pick_swing")", R"("trim_the_wick")", R"("pale_crawler")",
    R"("drip_bat")", R"("test_card")", R"("test_enemy")", R"("Jab")",
    R"("Deal 5 damage")", R"("Gain 4 Guard")", R"("Gain 2 Guard")",
    R"("Deal 2 damage 3 times")", R"("Draw 07 cards")", R"("Lose 2 Light")",
    R"("Wait 0")", R"("007 and 7 and 1")", R"("Gain 1 Light, then draw a card")",
    R"("Deal 6 damage, 6 or 06")", R"("Gain 8 Guard")", R"("Deal 3 damage")",
    R"("x18446744073709551617y")", R"("10 Light and 999")",
    R"("Brace\"Up")", R"("back\\slash")", R"("\u00e9t\u00e9")",
    R"("line\nbreak")", R"("\u0000")", R"("Brace Up")", R"("Gain 4 Guard ")",
    "[]", "{}", "[1]", R"(["x"])", R"(["jab"])", R"(["jab", "jab"])",
    R"(["brace"])", R"(["brace", "spade", 7, "spade", null])", "[null]",
    "[{}]", R"({"a": 1})", R"({"id": "x"})", "[[]]",
    R"([{"do": "draw", "amount": 1}])",
    R"({"do": "damage", "amount": 2, "target": "chosen"})",
    R"({"do": "guard", "amount": 0, "target": "self"})",
    R"({"do": "change_light", "amount": -2})",
    R"({"do": "set_light", "amount": 0})",
    R"({"do": "gain_stamina", "amount": 3, "times": 2})",
    R"({"do": "draw", "amount": 2, "target": "self"})",
    R"({"do": "heal", "amount": -5, "times": 0, "target": "everyone"})",
    R"({"id": "jab", "name": "Jab", "kind": "attack", "effects": []})",
    R"({"id": "feint", "name": "Feint", "kind": "trick", "effects": )"
    R"([{"do": "change_light", "amount": -1}]})",
    R"([{"id": "a", "name": "A", "kind": "guard", "effects": )"
    R"([{"do": "guard", "amount": 3, "target": "self"}]}])",
};

// Names a field can be given, as they're written inside double quotes
const std::vector<std::string> NAMES = {
    "id", "name", "kind", "rarity", "cost", "text", "effects", "do",
    "amount", "times", "target", "health", "moves", "pattern",
    "startingHealth", "startingDeck", "Cost", "amout", "keywords", "frenzy",
    "when", "size", "startingLight", "", R"(a\"b)", "x y", R"(\u0000)",
    "ID",
};

std::size_t nameIndex(const std::string& name)
{
    for (std::size_t at = 0; at < NAMES.size(); ++at)
    {
        if (NAMES[at] == name)
        {
            return at;
        }
    }
    return NAMES.size();
}

std::string valueMark(std::size_t token)
{
    return "@@V" + std::to_string(token) + "@@";
}

std::string keyMark(std::size_t name)
{
    return "@@K" + std::to_string(name) + "@@";
}

// The text with each mark, in double quotes, replaced by what it stands for
std::string unmark(const std::string& text)
{
    std::string out;
    std::size_t at = 0;
    while (true)
    {
        const std::size_t start = text.find("\"@@", at);
        if (start == std::string::npos)
        {
            return out + text.substr(at);
        }
        const std::size_t end = text.find("@@\"", start + 3);
        out += text.substr(at, start - at);
        const char kind = text[start + 3];
        const std::size_t index =
            std::stoul(text.substr(start + 4, end - start - 4));
        out += kind == 'V' ? TOKENS[index] : "\"" + NAMES[index] + "\"";
        at = end + 3;
    }
}

void allPointers(const ojson& value, const Pointer& at,
                 std::vector<Pointer>& out)
{
    out.push_back(at);
    if (value.is_object())
    {
        for (const auto& item : value.items())
        {
            allPointers(item.value(), at / item.key(), out);
        }
    }
    else if (value.is_array())
    {
        for (std::size_t i = 0; i < value.size(); ++i)
        {
            allPointers(value[i], at / i, out);
        }
    }
}

// The kinds of change made to one value in a document
enum class Op
{
    Token,
    Remove,
    DuplicateBefore,
    DuplicateAfter,
    Rename,
    AddField,
    CopyElement,
    Swap,
    Reverse,
    Clear,
};

constexpr int OP_COUNT = 10;

// Changes the value at this pointer in the document, if the change fits it.
// Argument picks a token or a name
bool change(ojson& doc, const Pointer& at, Op op, std::size_t argument)
{
    if (op == Op::Token)
    {
        doc[at] = valueMark(argument % TOKENS.size());
        return true;
    }
    if (op == Op::Reverse || op == Op::Clear)
    {
        ojson& value = doc[at];
        if (!value.is_structured())
        {
            return false;
        }
        if (op == Op::Clear)
        {
            value = value.is_array() ? ojson::array() : ojson::object();
            return true;
        }
        if (value.is_array())
        {
            ojson reversed = ojson::array();
            for (std::size_t i = value.size(); i > 0; --i)
            {
                reversed.push_back(value[i - 1]);
            }
            value = reversed;
            return true;
        }
        ojson reversed = ojson::object();
        std::vector<std::pair<std::string, ojson>> items;
        for (const auto& item : value.items())
        {
            items.emplace_back(item.key(), item.value());
        }
        for (std::size_t i = items.size(); i > 0; --i)
        {
            reversed[items[i - 1].first] = items[i - 1].second;
        }
        value = reversed;
        return true;
    }
    if (op == Op::AddField)
    {
        ojson& value = doc[at];
        if (!value.is_object())
        {
            return false;
        }
        const std::size_t name = argument % NAMES.size();
        const std::size_t token = (argument / NAMES.size()) % TOKENS.size();
        value[keyMark(name)] = valueMark(token);
        return true;
    }
    if (at.empty())
    {
        return false;
    }

    const Pointer parentAt = at.parent_pointer();
    const std::string key = at.back();
    ojson& parent = doc[parentAt];
    if (op == Op::Remove)
    {
        if (parent.is_object())
        {
            parent.erase(key);
        }
        else
        {
            parent.erase(std::stoul(key));
        }
        return true;
    }
    if (parent.is_array())
    {
        const std::size_t index = std::stoul(key);
        if (op == Op::CopyElement)
        {
            const ojson copy = parent[index];
            parent.insert(parent.begin() + static_cast<std::ptrdiff_t>(index),
                          copy);
            return true;
        }
        if (op == Op::Swap && index + 1 < parent.size())
        {
            std::swap(parent[index], parent[index + 1]);
            return true;
        }
        return false;
    }
    if (op == Op::DuplicateBefore || op == Op::DuplicateAfter ||
        op == Op::Rename)
    {
        const std::size_t same = nameIndex(key);
        if (same == NAMES.size())
        {
            return false;
        }
        ojson rebuilt = ojson::object();
        for (const auto& item : parent.items())
        {
            if (item.key() != key)
            {
                rebuilt[item.key()] = item.value();
                continue;
            }
            if (op == Op::Rename)
            {
                rebuilt[keyMark(argument % NAMES.size())] = item.value();
                continue;
            }
            // The copy has the same value, or a token
            const ojson copy = argument % 3 == 0
                                   ? item.value()
                                   : ojson(valueMark(argument % TOKENS.size()));
            if (op == Op::DuplicateBefore)
            {
                rebuilt[keyMark(same)] = copy;
                rebuilt[item.key()] = item.value();
            }
            else
            {
                rebuilt[item.key()] = item.value();
                rebuilt[keyMark(same)] = copy;
            }
        }
        parent = rebuilt;
        return true;
    }
    return false;
}

std::string withCrlf(const std::string& text)
{
    std::string out;
    for (const char letter : text)
    {
        if (letter == '\n')
        {
            out += '\r';
        }
        out += letter;
    }
    return out;
}

// One load's three texts
struct Case
{
    std::string cards;
    std::string enemies;
    std::string tuning;
};

struct Output
{
    std::ofstream out;
    std::set<std::string> whats;
    std::size_t cases = 0;
    std::size_t good = 0;
    std::uint64_t all = 14695981039346656037ull;

    void add(const content::Content& loaded, const std::string& label,
             bool full)
    {
        const std::string text = describe(loaded, full);
        out << "# " << cases << " " << label << "\n" << text;
        for (const unsigned char c : text)
        {
            all ^= c;
            all *= 1099511628211ull;
        }
        for (const content::Problem& p : loaded.problems)
        {
            whats.insert(p.file + " | " + p.what);
        }
        ++cases;
        good += loaded.problems.empty() ? 1 : 0;
    }

    void addText(const Case& c, bool full = false)
    {
        const std::string label =
            hex(rules::fnv1a(c.cards + '\x1f' + c.enemies + '\x1f' +
                             c.tuning));
        add(content::loadText(c.cards, c.enemies, c.tuning), label, full);
    }
};

std::string dumped(const ojson& doc, int indent = 2, char with = ' ')
{
    return unmark(doc.dump(indent, with, false));
}

}

int main(int argc, char** argv)
{
    if (argc != 5)
    {
        std::cerr << "check.exe <data folder> <work folder> <output file> "
                     "<whats file>\n";
        return 2;
    }
    const fs::path data = argv[1];
    const fs::path work = argv[2];
    Output output;
    output.out.open(argv[3], std::ios::binary);

    const std::string realCards = readAll(data / "cards.json");
    const std::string realEnemies = readAll(data / "enemies.json");
    const std::string realTuning = readAll(data / "tuning.json");

    // The real data, written out in full, which fixes its fingerprint
    output.addText({realCards, realEnemies, realTuning}, true);

    // The test data from tests/contracts/DataHelpers.cpp and the book's
    const std::string testCard =
        R"({"id": "test_card", "name": "Test Card", "kind": "skill", )"
        R"("rarity": "common", "cost": 1, "text": "Gain 2 Guard", )"
        R"("effects": [{"do": "guard", "amount": 2, "target": "self"}]})";
    const std::string testEnemy =
        R"({"id": "test_enemy", "name": "Test Enemy", "health": 12, )"
        R"("moves": [{"id": "jab", "name": "Jab", "kind": "attack", )"
        R"("effects": [{"do": "damage", "amount": 2, "target": "hero"}]}], )"
        R"("pattern": ["jab"]})";
    const std::string testTuning =
        R"({"startingHealth": 50, "startingDeck": ["brace", "pick_swing"]})";
    const std::string goodCards =
        R"([{ "id": "jab", "name": "Jab", "kind": "attack", )"
        R"("rarity": "common", "cost": 1, "text": "Deal 3 damage.", )"
        R"("effects": [ { "do": "damage", "amount": 3, )"
        R"("target": "chosen" } ] } ])";
    const std::string goodEnemies =
        R"([{ "id": "rat", "name": "Rat", "health": 5, "moves": [ )"
        R"({ "id": "nip", "name": "Nip", "kind": "attack", "effects": )"
        R"([ { "do": "damage", "amount": 1, "target": "hero" } ] } ], )"
        R"("pattern": [ "nip" ] } ])";
    const std::string goodTuning =
        R"({ "startingHealth": 30, "startingDeck": [ "jab" ] })";

    std::vector<std::vector<ojson>> bases;
    {
        const ojson cards = ojson::parse(realCards);
        const ojson enemies = ojson::parse(realEnemies);
        const ojson tuning = ojson::parse(realTuning);
        bases.push_back({cards, enemies, tuning});

        ojson withTest = cards;
        withTest.insert(withTest.begin(), ojson::parse(testCard));
        ojson withEnemy = enemies;
        withEnemy.insert(withEnemy.begin(), ojson::parse(testEnemy));
        bases.push_back({withTest, withEnemy, ojson::parse(testTuning)});

        bases.push_back({ojson::parse(goodCards), ojson::parse(goodEnemies),
                         ojson::parse(goodTuning)});

        // Every kind of effect, target and move, all of them fine
        const std::string allCards = R"([
 {"id": "all_six", "name": "All Six", "kind": "attack", "rarity": "rare",
  "cost": 3, "text": "Deal 2 damage 3 times, gain 0 Guard, draw 2, gain 4 Stamina, lose 3 Light, set it to 7",
  "effects": [
    {"do": "damage", "amount": 2, "times": 3, "target": "random_enemy"},
    {"do": "guard", "amount": 0, "target": "hero"},
    {"do": "draw", "amount": 2},
    {"do": "gain_stamina", "amount": 4},
    {"do": "change_light", "amount": -3},
    {"do": "set_light", "amount": 7}]},
 {"id": "nothing", "name": "Nothing", "kind": "skill", "rarity": "uncommon",
  "cost": 0, "text": "Wait", "effects": []},
 {"id": "sweep", "name": "Sweep", "kind": "attack", "rarity": "starter",
  "cost": 2, "text": "Deal 9 damage to all, then 1 more to all",
  "effects": [
    {"do": "damage", "amount": 9, "target": "all_enemies"},
    {"do": "damage", "amount": 1, "target": "all_enemies", "times": 1}]}
])";
        const std::string allEnemies = R"([
 {"id": "shifter", "name": "Shifter", "health": 999, "moves": [
    {"id": "hit", "name": "Hit", "kind": "attack", "effects": [
       {"do": "guard", "amount": 3, "target": "self"},
       {"do": "damage", "amount": 4, "target": "all_enemies"}]},
    {"id": "wall", "name": "Wall", "kind": "guard", "effects": [
       {"do": "guard", "amount": 5, "target": "random_enemy"},
       {"do": "set_light", "amount": 0}]},
    {"id": "dim", "name": "Dim", "kind": "trick", "effects": [
       {"do": "change_light", "amount": 2},
       {"do": "draw", "amount": 1, "times": 2},
       {"do": "gain_stamina", "amount": 1}]},
    {"id": "idle", "name": "Idle", "kind": "trick", "effects": []}],
  "pattern": ["hit", "wall", "dim", "idle", "hit"]},
 {"id": "lone", "name": "Lone", "health": 1, "moves": [
    {"id": "hit", "name": "Hit", "kind": "attack", "effects": [
       {"do": "damage", "amount": 0, "target": "hero"}]}],
  "pattern": ["hit"]}
])";
        const std::string allTuning =
            R"({"startingDeck": ["all_six", "nothing", "all_six", "sweep"],)"
            R"( "startingHealth": 1})";
        bases.push_back({ojson::parse(allCards), ojson::parse(allEnemies),
                         ojson::parse(allTuning)});
    }

    // Every single change to every value of every base
    for (const std::vector<ojson>& base : bases)
    {
        for (std::size_t file = 0; file < 3; ++file)
        {
            std::vector<Pointer> pointers;
            allPointers(base[file], Pointer(), pointers);
            for (const Pointer& at : pointers)
            {
                for (int opNumber = 0; opNumber < OP_COUNT; ++opNumber)
                {
                    const Op op = static_cast<Op>(opNumber);
                    std::size_t arguments = 1;
                    if (op == Op::Token)
                    {
                        arguments = TOKENS.size();
                    }
                    else if (op == Op::Rename)
                    {
                        arguments = NAMES.size();
                    }
                    else if (op == Op::AddField)
                    {
                        arguments = NAMES.size() * 3;
                    }
                    else if (op == Op::DuplicateBefore ||
                             op == Op::DuplicateAfter)
                    {
                        arguments = 6;
                    }
                    for (std::size_t argument = 0; argument < arguments;
                         ++argument)
                    {
                        std::vector<ojson> docs = base;
                        if (!change(docs[file], at, op,
                                    op == Op::AddField
                                        ? argument +
                                              (argument / NAMES.size()) * 37 *
                                                  NAMES.size()
                                        : argument))
                        {
                            break;
                        }
                        output.addText(
                            {dumped(docs[0]), dumped(docs[1]), dumped(docs[2])});
                    }
                }
            }
        }
    }

    // Random runs of a few changes, written in different ways
    Random random;
    for (int run = 0; run < 60000; ++run)
    {
        std::vector<ojson> docs = bases[random.below(bases.size())];
        const std::size_t changes = 1 + random.below(4);
        for (std::size_t made = 0; made < changes; ++made)
        {
            const std::size_t file = random.below(3);
            std::vector<Pointer> pointers;
            allPointers(docs[file], Pointer(), pointers);
            const Pointer& at = pointers[random.below(pointers.size())];
            const Op op = static_cast<Op>(random.below(OP_COUNT));
            change(docs[file], at, op, static_cast<std::size_t>(random.next()));
        }
        const int indents[] = {-1, 0, 1, 2, 4};
        const int indent = indents[random.below(5)];
        const char with = random.below(2) == 0 ? ' ' : '\t';
        std::string texts[3];
        for (std::size_t file = 0; file < 3; ++file)
        {
            texts[file] = dumped(docs[file], indent, with);
            if (random.below(4) == 0)
            {
                texts[file] = withCrlf(texts[file]);
            }
            if (random.below(6) == 0)
            {
                texts[file] = "\xEF\xBB\xBF" + texts[file];
            }
        }
        output.addText({texts[0], texts[1], texts[2]});
    }

    // Every one-character change to the real files' text and the book's
    const std::vector<std::string> inserts = {
        ",", "]", "}", "[", "{", "\"", "/", "x", "\n", " ", "0", "\\", ":",
        "\r", "\t", "-", ".", "e", "\xEF\xBB\xBF", "\xFF"};
    const std::vector<std::vector<std::string>> textBases = {
        {realCards, realEnemies, realTuning},
        {goodCards, goodEnemies, goodTuning}};
    for (const std::vector<std::string>& texts : textBases)
    {
        for (std::size_t file = 0; file < 3; ++file)
        {
            const std::string& text = texts[file];
            for (std::size_t at = 0; at <= text.size(); ++at)
            {
                std::vector<std::string> variants;
                if (at < text.size())
                {
                    variants.push_back(text.substr(0, at) +
                                       text.substr(at + 1));
                }
                for (const std::string& insert : inserts)
                {
                    variants.push_back(text.substr(0, at) + insert +
                                       text.substr(at));
                }
                for (const std::string& variant : variants)
                {
                    std::vector<std::string> changed = texts;
                    changed[file] = variant;
                    output.addText({changed[0], changed[1], changed[2]});
                }
            }
        }
    }

    // Whole texts that are odd in themselves, in each file's place
    const std::vector<std::string> odd = {
        "", " ", "\n\n", "\xEF\xBB\xBF", "\xEF\xBB\xBF[]", "[]\xEF\xBB\xBF",
        "\xEF\xBB", "\xEF\xBB\xBF\xEF\xBB\xBF[]", "\xFE\xFF[]",
        "[\"\xFF\"]", "[\"\xC3\x28\"]", "[] x", "[]]", "{}{}", "[1e400]",
        "[-1e400]", "\n\n[1e400]", "[\n1,\n1e999]", "{\"a\":\n1e400}",
        "[{\"a\":1,\"a\":2,\"a\":3}]", "{\"a\":1,\"a\":2,\"a\":3}", "null",
        "true", "\"str\"", "5", "-0", "{\"id\":1}", "[[[[[[[[[[1]]]]]]]]]]",
        std::string(500, '[') + std::string(500, ']'), "[\n\n\n", "{\"a\"",
        "[{\"id\": \"a\", \"id\": \"b\", \"id\": 5}]",
        "[{\"effects\": [{\"do\": \"draw\", \"do\": \"draw\"}], "
        "\"effects\": 5}]",
        "/* c */ []", "[] // c", "[1,]", "{\"a\":1,}", "[01]", "[1.]",
        "[.5]", "[+1]", "[\"\\u0000\"]", "[\"\\ud800\"]", "[\"\\x\"]",
        "[\"tab\there\"]", "\r\n\r\n[\r\n1e400]"};
    for (std::size_t file = 0; file < 3; ++file)
    {
        for (const std::string& text : odd)
        {
            std::vector<std::string> changed = {realCards, realEnemies,
                                                realTuning};
            changed[file] = text;
            output.addText({changed[0], changed[1], changed[2]});
        }
    }

    // loadFolder(), from folders made here
    fs::create_directories(work);
    const fs::path real = work / "real";
    const fs::path dir = work / "dir";
    const fs::path partial = work / "partial";
    const fs::path empty = work / "empty";
    for (const fs::path& folder : {real, dir, partial, empty})
    {
        fs::create_directories(folder);
    }
    writeAll(real / "cards.json", realCards);
    writeAll(real / "enemies.json", realEnemies);
    writeAll(real / "tuning.json", realTuning);
    fs::create_directories(dir / "cards.json");
    writeAll(dir / "enemies.json", realEnemies);
    writeAll(dir / "tuning.json", realTuning);
    writeAll(partial / "tuning.json", realTuning);
    writeAll(empty / "cards.json", "");
    writeAll(empty / "enemies.json", "");
    writeAll(empty / "tuning.json", "");
    for (const fs::path& folder :
         {real, dir, partial, empty, work / "no_such_folder"})
    {
        output.add(content::loadFolder(folder),
                   "folder " + folder.filename().string(), true);
    }
    output.add(content::loadFolder(data), "folder data", true);

    std::ofstream whats(argv[4], std::ios::binary);
    for (const std::string& what : output.whats)
    {
        whats << what << "\n";
    }
    std::cout << output.cases << " loads, " << output.good
              << " with no problems, " << output.whats.size()
              << " different problems; all " << hex(output.all) << "\n";
    return 0;
}
