#pragma once
#include <array>             // std::array, for a field's words
#include <cstddef>           // std::size_t, for places and counts
#include <initializer_list>  // std::initializer_list, for an object's fields
#include <optional>          // std::optional, for a value that's wrong
#include <set>               // std::set, for the ids a list may name
#include <string>            // std::string, for fields, wheres and notes
#include <vector>            // std::vector, for the notes
#include <nlohmann/json.hpp>
#include "Json.h"
#include "Words.h"

namespace content
{

// The most any number in the data may be, so the sums a fight makes stay
// well within the rules' whole numbers
constexpr int MOST_NUMBER = 999;

// Whether the value is an id: text made of the lowercase letters a to z,
// the digits 0 to 9 and underscores, starting with a letter
bool isId(const nlohmann::json& value);

// The whole number the value holds, if it's one from least to most: a JSON
// number written without a fraction or an exponent
std::optional<int> wholeNumber(const nlohmann::json& value, int least,
                               int most);

// The rule for a whole number from least to most, as a problem says it:
// "a whole number from 0 to 999"
std::string numberRule(int least, int most);

// What's wrong with each field named twice in one object in the entry at
// this place, from 1, in a file's top-level list, or with each in the whole
// file when the place is 0, as tuning.json's are
std::vector<std::string> repeatNotes(const Parsed& file, std::size_t entry);

// How a problem names the entry at this place, from 1, in a file's
// top-level list: by its id, if it has a usable one, or else by its place,
// as in "#3"
std::string entryName(const nlohmann::json& entry, std::size_t place);

// The id of a card, an enemy or a move as it's written, if it's an object
// with an id that's text, usable or not. Otherwise nullptr
const std::string* writtenId(const nlohmann::json& value);

// Reads one JSON object's fields as the data's rules have them, and notes
// what's wrong with each after the object's where, such as "effect 2: "
class ObjectReader
{
public:
    // Reads this object, adding what's wrong with it to these notes
    ObjectReader(const nlohmann::json& object, std::string where,
                 std::vector<std::string>& notes);

    // Notes each field that isn't one of these, as one that isn't a field
    // of the owner, such as "a card"
    void onlyFields(std::initializer_list<const char*> fields,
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

    // The needed field's id, or nothing after noting why not
    std::optional<std::string> id(const char* field);

    // The needed field's whole number from least to most, or nothing after
    // noting why not
    std::optional<int> number(const char* field, int least, int most);

    // The needed field's list, or nullptr after noting why not. The rule is
    // what it must be, as in "a list of effects"
    const nlohmann::json* list(const char* field, const std::string& rule);

    // Notes each value in the field's list that isn't one of these ids,
    // once however often it's there, as in "pattern" names "jbb", which
    // isn't one of its moves. The ids are as they're written, so a value is
    // one of them if it's the same text
    void checkNames(const char* field, const nlohmann::json& list,
                    const std::set<std::string>& ids,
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
