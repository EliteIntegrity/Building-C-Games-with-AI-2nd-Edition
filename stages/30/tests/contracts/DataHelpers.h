// The helpers for the tests of the data files, from Chapter 8: the real
// data's catalog, and bad data written as JSON a field at a time.
#pragma once
#include <string>    // std::string, for JSON as text and for ids
#include <utility>   // std::pair, for an object's fields
#include <vector>    // std::vector, for fields, lists, decks and problems
#include "content/Load.h"
#include "doctest/doctest.h"
#include "rules/Catalog.h"
#include "rules/Effect.h"
#include "rules/Perk.h"
#include "rules/Trigger.h"

// The helpers for the data files, from Chapter 8, with Chapter 11's finds
// and triggers. The real data folder is data/, which DATA_DIR names. Tests
// can't use nlohmann/json, so the helpers write the JSON for bad data as
// text, a field at a time

// The real data folder, as content::loadFolder() loads it the first time
// it's asked for
const content::Content& realData();

// The catalog in the real data folder: the design's cards, enemies and
// finds so far. It stands in for the rules' own starterCatalog(), which
// Chapter 8 moved into data/, and fails the test it's in if data/ has any
// problems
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

// A trigger at this moment, such as "turn_start", with these effects
Fields triggerWith(const std::string& moment,
                   const std::vector<Fields>& effects);

// Test Gear, from Chapter 11, which breaks no rule: the id test_gear, the
// name Test Gear, a common gear card costing 1 whose text is "At the start
// of each of your turns, gain 2 Guard", no effects, and one trigger, at
// turn_start, of testEffect()
Fields testGear();

// Test Find, from Chapter 11, which breaks no rule: the id test_find, the
// name Test Find, the text "Start each fight with 2 Guard", and one
// trigger, at fight_start, of testEffect()
Fields testFind();

// Test Find with these triggers and perks instead. Either is left out when
// it's empty, and its text is the one given
Fields testFindWith(const std::vector<Fields>& triggers,
                    const std::vector<Fields>& perks, const std::string& text);

// The text of a JSON list with this entry put first
std::string withFirst(const std::string& list, const std::string& entry);

// The text of a JSON list with this entry put last
std::string withLast(const std::string& list, const std::string& entry);

// The real data, with this card first in cards.json
content::Content loadWithCard(const std::string& card);

// The real data, with this enemy first in enemies.json
content::Content loadWithEnemy(const std::string& enemy);

// The real cards, enemies and finds, with this as tuning.json
content::Content loadWithTuning(const std::string& tuning);

// The real data, with this find first in finds.json
content::Content loadWithFind(const std::string& find);

// The problems sorted by file, entry and what's wrong, to compare problems
// whose order is the code's
std::vector<content::Problem> sorted(std::vector<content::Problem> problems);

// Effects as text, in the data's words, such as "damage 5 x1 at chosen",
// with "; " between them. From Chapter 11, an apply_status adds its status,
// as in "apply_status 3 x1 at chosen bleed", an add_card its card and pile,
// as in "add_card 2 x1 at self rock to hand", and a condition other than
// always is added after "if", as in "guard 5 x1 at self if light_is 3".
// From Chapter 12, a summon adds its enemy, as in "summon 2 x1 at self
// drip_bat"
std::string effectsText(const std::vector<rules::Effect>& effects);

// Triggers as text: each one's moment, a colon and its effects as
// effectsText() writes them, with " | " between them, as in
// "turn_start: guard 3 x1 at self"
std::string triggersText(const std::vector<rules::Trigger>& triggers);

// Perks as text: each one's kind, and its amount if it isn't 0, with ", "
// between them, as in "ignore_dark_damage, dark_hits_harder 2"
std::string perksText(const std::vector<rules::Perk>& perks);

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
