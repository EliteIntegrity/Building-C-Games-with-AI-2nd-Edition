#pragma once
#include <set>       // std::set, for the ids written in cards.json and
                     // enemies.json
#include <string>    // std::string, for wheres, texts and notes
#include <vector>    // std::vector, for the problems, effects and notes
#include <nlohmann/json.hpp>
#include "Json.h"
#include "Load.h"
#include "rules/Catalog.h"
#include "rules/Effect.h"
#include "rules/Perk.h"
#include "rules/Trigger.h"

namespace content
{

// The readers of the data files, which Load.cpp calls file by file. Each
// adds what it reads to the catalog, and the problems it finds in the
// file's order. An entry with problems goes in the catalog too, since the
// catalog is handed over only when there are none.

// The ids written in cards.json's and enemies.json's lists, as they're
// written, which an add_card effect's card and a summon effect's enemy are
// checked against, wherever the effect is. Each is nullptr when its file
// isn't a list, and then no id of its kind is judged
struct KnownIds
{
    const std::set<std::string>* cards = nullptr;
    const std::set<std::string>* enemies = nullptr;
};

// Reads cards.json's list of cards into the catalog
void readCards(const Parsed& file, const KnownIds& known,
               rules::Catalog& catalog, std::vector<Problem>& problems);

// Reads enemies.json's list of enemies into the catalog
void readEnemies(const Parsed& file, const KnownIds& known,
                 rules::Catalog& catalog, std::vector<Problem>& problems);

// Reads tuning.json's object, adding its problems. The starting deck is
// checked against the ids written in cards.json's list, unless cards.json
// isn't a list, when cardIds is nullptr
Tuning readTuning(const Parsed& file, const std::set<std::string>* cardIds,
                  std::vector<Problem>& problems);

// Reads finds.json's list of finds into the catalog
void readFinds(const Parsed& file, const KnownIds& known,
               rules::Catalog& catalog, std::vector<Problem>& problems);

// Reads the effects in a list of a card's, a move's or a trigger's,
// noting what's wrong with each after where and its place, as in "effect 2:
// " when where is "". Only a card's may be aimed at the chosen enemy, which
// onCard says. The list is nullptr when there isn't one to read. Returns
// whether the list and every effect in it are fine
bool readEffects(const nlohmann::json* list, const std::string& where,
                 bool onCard, const KnownIds& known,
                 std::vector<rules::Effect>& effects,
                 std::vector<std::string>& notes);

// Reads the triggers in a gear card's, an enemy's or a find's list,
// noting what's wrong with each after its place, as in "trigger 2: ". The
// list is nullptr when there isn't one to read. Returns whether every
// trigger in it is fine
bool readTriggers(const nlohmann::json* list, const KnownIds& known,
                  std::vector<rules::Trigger>& triggers,
                  std::vector<std::string>& notes);

// Reads the perks in a gear card's or, when onFind, a find's list, noting
// what's wrong with each after its place, as in "perk 1: ". The list is
// nullptr when there isn't one to read. Returns whether every perk in it is
// fine
bool readPerks(const nlohmann::json* list, bool onFind,
               std::vector<rules::Perk>& perks,
               std::vector<std::string>& notes);

// Checks that the numbers in a card's or a find's text match its effects,
// its triggers' effects and its perks, as "A Card's or a Find's Text" in
// docs/DATA.md says, and notes each that doesn't
void checkText(const std::string& text,
               const std::vector<rules::Effect>& effects,
               const std::vector<rules::Trigger>& triggers,
               const std::vector<rules::Perk>& perks,
               std::vector<std::string>& notes);

}
