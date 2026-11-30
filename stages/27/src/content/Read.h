// The readers of the data files, one for each file and for the pieces they
// share, which Load.cpp calls file by file.
#pragma once
#include <cstddef>   // std::size_t, for an option's place
#include <set>       // std::set, for the ids written in cards.json,
                     // enemies.json and finds.json
#include <string>    // std::string, for wheres, texts and notes
#include <vector>    // std::vector, for the problems, effects and notes
#include <nlohmann/json.hpp>
#include "Json.h"
#include "Load.h"
#include "rules/Catalog.h"
#include "rules/Effect.h"
#include "rules/Outcome.h"
#include "rules/Perk.h"
#include "rules/Trigger.h"

namespace content
{

// The readers of the data files, which Load.cpp calls file by file. Each
// adds what it reads to the catalog, and the problems it finds in the
// file's order. An entry with problems goes in the catalog too, since the
// catalog is handed over only when there are none.

// The ids written in cards.json's, enemies.json's and finds.json's lists,
// as they're written, which an add_card effect's card and a summon effect's
// enemy are checked against, wherever the effect is, and from Chapter 16 a
// card's mended form, an encounter's enemies and an outcome's card or find.
// Each is nullptr when its file isn't a list, and then no id of its kind is
// judged
struct KnownIds
{
    const std::set<std::string>* cards = nullptr;
    const std::set<std::string>* enemies = nullptr;
    const std::set<std::string>* finds = nullptr;
};

// What reading one of a discovery's options found: the option, and whether
// it could be read well enough to tell whether it can always be taken
struct OptionRead
{
    rules::OptionDef option;

    // Whether it's an object whose outcomes, if it has them, are a list of
    // objects, each with a do that's one of its words, whatever else is
    // wrong with them
    bool readable = false;
};

// Reads cards.json's list of cards into the catalog
void readCards(const Parsed& file, const KnownIds& known,
               rules::Catalog& catalog, std::vector<Problem>& problems);

// Reads enemies.json's list of enemies into the catalog
void readEnemies(const Parsed& file, const KnownIds& known,
                 rules::Catalog& catalog, std::vector<Problem>& problems);

// Reads tuning.json's object, adding its problems. The starting deck is
// checked against the ids written in cards.json's list, unless cards.json
// isn't a list, when known's cards are nullptr, and from Chapter 27 the
// starting finds against finds.json's in the same way
Tuning readTuning(const Parsed& file, const KnownIds& known,
                  std::vector<Problem>& problems);

// Reads finds.json's list of finds into the catalog
void readFinds(const Parsed& file, const KnownIds& known,
               rules::Catalog& catalog, std::vector<Problem>& problems);

// From Chapter 16: reads encounters.json's list of encounters into the
// catalog, and then adds what it lacks of the fights, hard fights and boss
// a run needs
void readEncounters(const Parsed& file, const KnownIds& known,
                    rules::Catalog& catalog, std::vector<Problem>& problems);

// From Chapter 16: reads discoveries.json's list of discoveries into the
// catalog
void readDiscoveries(const Parsed& file, const KnownIds& known,
                     rules::Catalog& catalog,
                     std::vector<Problem>& problems);

// From Chapter 16: reads the option at this place, from 1, in a discovery's
// list, noting what's wrong with it after "option 2: ", and with its
// outcomes after "option 2, outcome 1: "
OptionRead readOption(const nlohmann::json& value, std::size_t place,
                      const KnownIds& known,
                      std::vector<std::string>& notes);

// From Chapter 16: whether an outcome of this kind has an amount, which is
// then one of its option's numbers
bool outcomeHasAmount(rules::OutcomeKind kind);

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

// From Chapter 16: checks that the numbers in the text of the option at
// this place, from 1, match its outcomes' amounts, as "An Option's Text" in
// docs/DATA.md says, and notes each that doesn't
void checkOptionText(const std::string& text,
                     const std::vector<rules::Outcome>& outcomes,
                     std::size_t place, std::vector<std::string>& notes);

}
