#pragma once
#include <string>    // std::string, for JSON as text and for ids
#include <utility>   // std::pair, for an object's fields
#include <vector>    // std::vector, for fields, lists, decks and problems
#include "content/Load.h"
#include "doctest/doctest.h"
#include "rules/Catalog.h"
#include "rules/Effect.h"

// The helpers for the data files, from Chapter 8. The real data folder is
// data/, which DATA_DIR names. Tests can't use nlohmann/json, so the helpers
// write the JSON for bad data as text, a field at a time

// The real data folder, as content::loadFolder() loads it the first time
// it's asked for
const content::Content& realData();

// The catalog in the real data folder: the design's cards and enemies so
// far. It stands in for the rules' own starterCatalog(), which Chapter 8
// moved into data/, and fails the test it's in if data/ has any problems
rules::Catalog starterCatalog();

// The starting deck in the real data folder: 4 Pick Swing, then 4 Brace,
// then 2 Trim the Wick. It stands in for the rules' own starterDeck(), and
// fails the test it's in if data/ has any problems
std::vector<std::string> starterDeck();

// The whole of a file, or "" if it can't be read
std::string readText(const std::string& path);

// The text of a file in the real data folder, such as "cards.json"
std::string dataText(const std::string& file);

// A JSON object's fields, in order: each one's name, and its value as JSON,
// such as {"cost", "1"} or {"kind", "\"skill\""}
using Fields = std::vector<std::pair<std::string, std::string>>;

// A value that's wrong: as it's written in a file, and as a problem shows
// it, which is as nlohmann/json's dump() writes it
struct Wrong
{
    std::string written;
    std::string shown;
};

// The object with these fields, as JSON
std::string objectText(const Fields& fields);

// A JSON list of these values, each written as JSON
std::string listText(const std::vector<std::string>& values);

// The fields with this one's value changed, in its place, or with it added
// at the end if it isn't there
Fields with(Fields fields, const std::string& name, const std::string& value);

// The fields without this one
Fields without(Fields fields, const std::string& name);

// The fields in the opposite order
Fields reversed(Fields fields);

// Test Card, which breaks no rule, so a test can break one at a time: the
// id test_card, the name Test Card, a common skill costing 1 whose text is
// "Gain 2 Guard", and one effect, testEffect()
Fields testCard();

// Test Card's effect: gain 2 Guard, aimed at self
Fields testEffect();

// Test Card with these effects instead
Fields testCardWith(const std::vector<Fields>& effects);

// Test Enemy, which breaks no rule: the id test_enemy, the name Test Enemy,
// 12 health, one move, testMove(), and the pattern ["jab"]
Fields testEnemy();

// Test Enemy's move: the id jab, the name Jab, an attack, and one effect,
// jabEffect()
Fields testMove();

// Jab's effect: 2 damage to the hero
Fields jabEffect();

// Test Enemy with these moves and this pattern instead, the pattern as ids
Fields testEnemyWith(const std::vector<Fields>& moves,
                     const std::vector<std::string>& pattern);

// A tuning.json that breaks no rule: 50 health, and a deck of a Brace and a
// Pick Swing
Fields testTuning();

// The text of a JSON list with this entry put first
std::string withFirst(const std::string& list, const std::string& entry);

// The text of a JSON list with this entry put last
std::string withLast(const std::string& list, const std::string& entry);

// The real data, with this card first in cards.json
content::Content loadWithCard(const std::string& card);

// The real data, with this enemy first in enemies.json
content::Content loadWithEnemy(const std::string& enemy);

// The real cards and enemies, with this as tuning.json
content::Content loadWithTuning(const std::string& tuning);

// The problems sorted by file, entry and what's wrong, to compare problems
// whose order is the code's
std::vector<content::Problem> sorted(std::vector<content::Problem> problems);

// Effects as text, in the data's words, such as "damage 5 x1 at chosen",
// with "; " between them
std::string effectsText(const std::vector<rules::Effect>& effects);

namespace doctest
{

// Shows a problem in a failed check as its file, its entry and what's wrong
template <>
struct StringMaker<content::Problem>
{
    // The problem as text
    static String convert(const content::Problem& problem);
};

// Shows a list of problems in a failed check, one to a line
template <>
struct StringMaker<std::vector<content::Problem>>
{
    // The problems as text
    static String convert(const std::vector<content::Problem>& problems);
};

}
