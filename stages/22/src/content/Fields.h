// The helpers every reader of a data file shares: whole numbers within their
// limits, usable ids, the problems' words, and ObjectReader, which reads one
// JSON object's fields.
#pragma once
#include <array>             // std::array, for a field's words
#include <cstddef>           // std::size_t, for places and counts
#include <optional>          // std::optional, for a value that's wrong
#include <set>               // std::set, for the ids an id mustn't repeat
#include <string>            // std::string, for fields, wheres and notes
#include <vector>            // std::vector, for an object's fields, the
                             // notes, ids and problems
#include <nlohmann/json.hpp>
#include "Json.h"
#include "Load.h"
#include "Words.h"

namespace content
{

// The most any number in the data may be, so the sums a fight makes stay
// well within the rules' whole numbers
constexpr int MOST_NUMBER = 999;

// The whole number the value holds, if it's one from least to most: a JSON
// number written without a fraction or an exponent
std::optional<int> wholeNumber(const nlohmann::json& value, int least,
                               int most);

// The rule for a whole number from least to most, as a problem says it:
// "a whole number from 0 to 999"
std::string numberRule(int least, int most);

// The id of a card, an enemy, a move or a find, if it's an object whose id
// is usable: text made of the lowercase letters a to z, the digits 0 to 9
// and underscores, starting with a letter
std::optional<std::string> usableId(const nlohmann::json& value);

// The ids written in a list's objects, as they're written, whenever
// they're text, even in objects with problems of their own
std::set<std::string> writtenIds(const nlohmann::json& list);

// A word with "a" or "an" before it, as a problem writes it: "a draw", but
// "an add_card"
std::string aOrAn(const std::string& word);

// Adds the problems with the entry at this place, from 1, in the file's
// top-level list, or with the whole file when the place is 0, as
// tuning.json's are: first each field named twice in it, then the notes on
// the rest. An entry is named by its usable id, or else by its place, as
// in "#3"
void addProblems(const Parsed& parsed, const char* file, std::size_t place,
                 const std::vector<std::string>& notes,
                 std::vector<Problem>& problems);

// Reads one JSON object's fields as the data's rules have them, and notes
// what's wrong with each after the object's where, such as "effect 2: "
class ObjectReader
{
public:
    // Reads this value, adding what's wrong with it to these notes
    ObjectReader(const nlohmann::json& value, std::string where,
                 std::vector<std::string>& notes);

    // Whether the value is an object, after noting that it must be one if
    // it isn't. Nothing else may be asked of a value that isn't
    bool isObject();

    // Notes each field that isn't one of these, as one that isn't a field
    // of the owner, such as "a card"
    void onlyFields(const std::vector<const char*>& fields,
                    const std::string& owner);

    // The field's value, or nullptr if it isn't there
    const nlohmann::json* find(const char* field) const;

    // The field's value, or nullptr after noting that it's missing
    const nlohmann::json* need(const char* field);

    // Notes a problem with the object, after its where
    void note(const std::string& what);

    // Notes that the field's value breaks its rule, as in "cost" must be a
    // whole number from 0 to 999, not -1
    void wrong(const char* field, const std::string& rule,
               const nlohmann::json& value);

    // The needed field's text, or nothing after noting why not
    std::optional<std::string> text(const char* field);

    // The needed id, or "" after noting why not. It's added to the earlier
    // ids, or if it's one of them already, noted with repeated, as in "an
    // earlier card has the same id"
    std::string id(std::set<std::string>& earlier,
                   const std::string& repeated);

    // The needed field's whole number from least to most, or nothing after
    // noting why not
    std::optional<int> number(const char* field, int least, int most);

    // The text in the needed field that names a card, an enemy or a find,
    // such as an add_card effect's card, or "" if it isn't text. It must be
    // one of the ids known has, as they're written in their file, or it's
    // noted with the rule, as in "the id of a card in cards.json". When
    // known is nullptr, its file isn't a list, and it isn't judged
    std::string namedId(const char* field, const std::set<std::string>* known,
                        const std::string& rule);

    // The needed field's list, or nullptr after noting why not. The rule is
    // what it must be, as in "a list of effects", and whenEmpty, unless it's
    // "", is noted when the list is empty
    const nlohmann::json* list(const char* field, const std::string& rule,
                               const std::string& whenEmpty = "");

    // The list in a field that may be left out, or nullptr when it is, or
    // after noting that it must be the rule, as in "a list of triggers",
    // when it's there but isn't a list
    const nlohmann::json* optionalList(const char* field,
                                       const std::string& rule);

    // Whether a field that may be left out is, or is an empty list, which
    // is all a find or a gear card is told it has none of
    bool leftOutOrEmpty(const char* field) const;

    // The true or false in a field that may be left out, for false, or
    // false after noting that it must be true or false
    bool flag(const char* field);

    // The text in the field's list of ids. Unless named is nullptr, each
    // value that isn't one of the ids in named is noted once however often
    // it's there, as in "pattern" names "jbb", which isn't one of its moves
    // or chances. Named holds the ids as they're written in their objects,
    // as writtenIds() gives them, so an object's id counts even when the
    // object has problems of its own
    std::vector<std::string> ids(const char* field,
                                 const nlohmann::json& list,
                                 const std::set<std::string>* named,
                                 const std::string& whatTheyAre);

    // What the needed field's word means, or nothing after noting why not
    template <typename Value, std::size_t Count>
    std::optional<Value> word(const char* field,
                              const std::array<Word<Value>, Count>& words)
    {
        const nlohmann::json* value = need(field);
        if (value == nullptr)
        {
            return std::nullopt;
        }
        if (value->is_string())
        {
            const std::optional<Value> meant =
                valueOf(value->get_ref<const std::string&>(), words);
            if (meant.has_value())
            {
                return meant;
            }
        }
        wrong(field, anyOf(words), *value);
        return std::nullopt;
    }

private:
    const nlohmann::json& object_;
    std::string where_;
    std::vector<std::string>& notes_;
};

}
