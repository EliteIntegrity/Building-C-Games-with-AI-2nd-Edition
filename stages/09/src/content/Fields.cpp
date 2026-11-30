#include "Fields.h"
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

bool isId(const nlohmann::json& value)
{
    if (!value.is_string())
    {
        return false;
    }
    const std::string& text = value.get_ref<const std::string&>();
    if (text.empty() || text[0] < 'a' || text[0] > 'z')
    {
        return false;
    }
    for (const char letter : text)
    {
        const bool lower = letter >= 'a' && letter <= 'z';
        const bool digit = letter >= '0' && letter <= '9';
        if (!lower && !digit && letter != '_')
        {
            return false;
        }
    }
    return true;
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

std::vector<std::string> repeatNotes(const Parsed& file, std::size_t entry)
{
    std::vector<std::string> notes;
    for (const Repeat& repeat : file.repeats)
    {
        if (repeat.entry == entry)
        {
            notes.push_back(quoted(repeat.field.c_str()) +
                            " appears twice in one object");
        }
    }
    return notes;
}

std::string entryName(const nlohmann::json& entry, std::size_t place)
{
    if (entry.is_object())
    {
        const auto id = entry.find("id");
        if (id != entry.end() && isId(*id))
        {
            return id->get<std::string>();
        }
    }
    return "#" + std::to_string(place);
}

const std::string* writtenId(const nlohmann::json& value)
{
    if (!value.is_object())
    {
        return nullptr;
    }
    const auto id = value.find("id");
    if (id == value.end() || !id->is_string())
    {
        return nullptr;
    }
    return &id->get_ref<const std::string&>();
}

ObjectReader::ObjectReader(const nlohmann::json& object, std::string where,
                           std::vector<std::string>& notes)
    : object_(object), where_(std::move(where)), notes_(notes)
{
}

void ObjectReader::onlyFields(std::initializer_list<const char*> fields,
                              const std::string& owner)
{
    for (auto field = object_.begin(); field != object_.end(); ++field)
    {
        bool known = false;
        for (const char* name : fields)
        {
            known = known || field.key() == name;
        }
        if (!known)
        {
            note(quoted(field.key().c_str()) + " isn't a field of " + owner);
        }
    }
}

const nlohmann::json* ObjectReader::find(const char* field) const
{
    const auto found = object_.find(field);
    if (found == object_.end())
    {
        return nullptr;
    }
    return &*found;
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

std::optional<std::string> ObjectReader::id(const char* field)
{
    const nlohmann::json* value = need(field);
    if (value == nullptr)
    {
        return std::nullopt;
    }
    if (!isId(*value))
    {
        wrong(field,
              "lowercase letters, digits and underscores, starting with a "
              "letter",
              *value);
        return std::nullopt;
    }
    return value->get<std::string>();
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

const nlohmann::json* ObjectReader::list(const char* field,
                                         const std::string& rule)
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
    return value;
}

void ObjectReader::checkNames(const char* field, const nlohmann::json& list,
                              const std::set<std::string>& ids,
                              const std::string& whatTheyAre)
{
    std::set<std::string> noted;
    for (const nlohmann::json& named : list)
    {
        const bool known =
            named.is_string() &&
            ids.count(named.get_ref<const std::string&>()) > 0;
        if (!known && noted.insert(shown(named)).second)
        {
            note(quoted(field) + " names " + shown(named) + ", which isn't " +
                 whatTheyAre);
        }
    }
}

}
