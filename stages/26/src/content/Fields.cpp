// The helpers every reader of a data file shares, as Fields.h says: whole
// numbers, ids, the problems' words, and ObjectReader.
#include "Fields.h"
#include <algorithm> // std::find, to look for a field among an object's
#include <cstdint>   // std::int64_t and std::uint64_t, for numbers as read
#include <utility>   // std::move, to keep the where

namespace content
{

namespace
{

// A field's name as a problem writes it, in double quotes
std::string quoted(const char* field)
{
    return std::string("\"") + field + "\"";
}

}

std::optional<int> wholeNumber(const nlohmann::json& value, int least,
                               int most)
{
    // nlohmann/json reads a number with a fraction or an exponent as a
    // float, and so too one too big for 64 bits, so neither is whole. A
    // number from 0 up is kept unsigned, and may be too big to be signed
    std::int64_t number = 0;
    if (value.is_number_unsigned())
    {
        const auto big = value.get<std::uint64_t>();
        if (most < 0 || big > static_cast<std::uint64_t>(most))
        {
            return std::nullopt;
        }
        number = static_cast<std::int64_t>(big);
    }
    else if (value.is_number_integer())
    {
        number = value.get<std::int64_t>();
    }
    else
    {
        return std::nullopt;
    }

    if (number < least || number > most)
    {
        return std::nullopt;
    }
    return static_cast<int>(number);
}

std::string numberRule(int least, int most)
{
    return "a whole number from " + std::to_string(least) + " to " +
           std::to_string(most);
}

std::optional<std::string> usableId(const nlohmann::json& value)
{
    const auto id = value.find("id");
    if (id == value.end() || !id->is_string())
    {
        return std::nullopt;
    }
    const std::string& text = id->get_ref<const std::string&>();
    if (text.empty() || text[0] < 'a' || text[0] > 'z' ||
        text.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789_") !=
            std::string::npos)
    {
        return std::nullopt;
    }
    return text;
}

std::set<std::string> writtenIds(const nlohmann::json& list)
{
    std::set<std::string> written;
    for (const nlohmann::json& object : list)
    {
        if (!object.is_object())
        {
            continue;
        }
        const auto id = object.find("id");
        if (id != object.end() && id->is_string())
        {
            written.insert(id->get<std::string>());
        }
    }
    return written;
}

std::string aOrAn(const std::string& word)
{
    const bool vowel = !word.empty() &&
                       std::string("aeiou").find(word[0]) != std::string::npos;
    return (vowel ? "an " : "a ") + word;
}

void addProblems(const Parsed& parsed, const char* file, std::size_t place,
                 const std::vector<std::string>& notes,
                 std::vector<Problem>& problems)
{
    std::string entry;
    if (place > 0)
    {
        entry = usableId(parsed.value[place - 1])
                    .value_or("#" + std::to_string(place));
    }
    for (const Repeat& repeat : parsed.repeats)
    {
        if (repeat.entry == place)
        {
            const std::string what =
                quoted(repeat.field.c_str()) + " appears twice in one object";
            problems.push_back(Problem{file, entry, what});
        }
    }
    for (const std::string& what : notes)
    {
        problems.push_back(Problem{file, entry, what});
    }
}

ObjectReader::ObjectReader(const nlohmann::json& value, std::string where,
                           std::vector<std::string>& notes)
    : object_(value), where_(std::move(where)), notes_(notes)
{
}

bool ObjectReader::isObject()
{
    if (!object_.is_object())
    {
        note("must be an object, not " + shown(object_));
    }
    return object_.is_object();
}

void ObjectReader::onlyFields(const std::vector<const char*>& fields,
                              const std::string& owner)
{
    for (auto field = object_.begin(); field != object_.end(); ++field)
    {
        if (std::find(fields.begin(), fields.end(), field.key()) ==
            fields.end())
        {
            note(quoted(field.key().c_str()) + " isn't a field of " + owner);
        }
    }
}

const nlohmann::json* ObjectReader::find(const char* field) const
{
    const auto found = object_.find(field);
    return found == object_.end() ? nullptr : &*found;
}

const nlohmann::json* ObjectReader::need(const char* field)
{
    const nlohmann::json* value = find(field);
    if (value == nullptr)
    {
        note(quoted(field) + " is missing");
    }
    return value;
}

void ObjectReader::note(const std::string& what)
{
    notes_.push_back(where_ + what);
}

void ObjectReader::wrong(const char* field, const std::string& rule,
                         const nlohmann::json& value)
{
    note(quoted(field) + " must be " + rule + ", not " + shown(value));
}

std::optional<std::string> ObjectReader::text(const char* field)
{
    const nlohmann::json* value = need(field);
    if (value == nullptr)
    {
        return std::nullopt;
    }
    if (!value->is_string() || value->get_ref<const std::string&>().empty())
    {
        wrong(field, "some text", *value);
        return std::nullopt;
    }
    return value->get<std::string>();
}

std::string ObjectReader::id(std::set<std::string>& earlier,
                             const std::string& repeated)
{
    const nlohmann::json* value = need("id");
    const std::optional<std::string> usable = usableId(object_);
    if (value != nullptr && !usable.has_value())
    {
        wrong("id",
              "lowercase letters, digits and underscores, starting with a "
              "letter",
              *value);
    }
    if (usable.has_value() && !earlier.insert(*usable).second)
    {
        note(repeated);
    }
    return usable.value_or("");
}

std::optional<int> ObjectReader::number(const char* field, int least,
                                        int most)
{
    const nlohmann::json* value = need(field);
    if (value == nullptr)
    {
        return std::nullopt;
    }
    const std::optional<int> number = wholeNumber(*value, least, most);
    if (!number.has_value())
    {
        wrong(field, numberRule(least, most), *value);
    }
    return number;
}

std::string ObjectReader::namedId(const char* field,
                                  const std::set<std::string>* known,
                                  const std::string& rule)
{
    const nlohmann::json* value = need(field);
    if (value == nullptr)
    {
        return "";
    }
    const std::string id = value->is_string() ? value->get<std::string>() : "";
    if (known != nullptr && (!value->is_string() || known->count(id) == 0))
    {
        wrong(field, rule, *value);
    }
    return id;
}

const nlohmann::json* ObjectReader::list(const char* field,
                                         const std::string& rule,
                                         const std::string& whenEmpty)
{
    const nlohmann::json* value = need(field);
    if (value == nullptr)
    {
        return nullptr;
    }
    if (!value->is_array())
    {
        wrong(field, rule, *value);
        return nullptr;
    }
    if (value->empty() && !whenEmpty.empty())
    {
        note(whenEmpty);
    }
    return value;
}

const nlohmann::json* ObjectReader::optionalList(const char* field,
                                                 const std::string& rule)
{
    const nlohmann::json* value = find(field);
    if (value == nullptr)
    {
        return nullptr;
    }
    if (!value->is_array())
    {
        wrong(field, rule, *value);
        return nullptr;
    }
    return value;
}

bool ObjectReader::leftOutOrEmpty(const char* field) const
{
    const nlohmann::json* value = find(field);
    return value == nullptr || (value->is_array() && value->empty());
}

bool ObjectReader::flag(const char* field)
{
    const nlohmann::json* value = find(field);
    if (value == nullptr)
    {
        return false;
    }
    if (!value->is_boolean())
    {
        wrong(field, "true or false", *value);
        return false;
    }
    return value->get<bool>();
}

std::vector<std::string> ObjectReader::ids(const char* field,
                                           const nlohmann::json& list,
                                           const std::set<std::string>* named,
                                           const std::string& whatTheyAre)
{
    std::vector<std::string> texts;
    for (const nlohmann::json& value : list)
    {
        if (value.is_string())
        {
            texts.push_back(value.get<std::string>());
        }
    }
    if (named == nullptr)
    {
        return texts;
    }

    std::set<std::string> noted;
    for (const nlohmann::json& value : list)
    {
        const bool known =
            value.is_string() &&
            named->count(value.get_ref<const std::string&>()) > 0;
        if (!known && noted.insert(shown(value)).second)
        {
            note(quoted(field) + " names " + shown(value) +
                 ", which isn't " + whatTheyAre);
        }
    }
    return texts;
}

}
