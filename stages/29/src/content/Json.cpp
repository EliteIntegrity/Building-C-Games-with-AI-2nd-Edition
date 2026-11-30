// How parseJson() reads a data file's JSON with nlohmann/json, noting each
// field named twice and where reading stopped, as Json.h says.
#include "Json.h"
#include <algorithm>     // std::count, to count the lines read
#include <map>           // std::map, for the names in each object being read
#include <string_view>   // std::string_view, for the text read so far
#include <utility>       // std::move, to put values in place

namespace content
{

namespace
{

using nlohmann::json;

// Builds the value nlohmann/json's parser reads, one piece at a time, as
// its own builder does, and notes what that one doesn't: every field named
// twice in one object, and where reading stopped when the text isn't JSON.
// The parser calls the functions named in its own words, such as
// start_object(), so those keep its names
class Builder
{
public:
    // Builds what the text holds into parsed
    Builder(const std::string& text, Parsed& parsed)
        : text_(text), parsed_(parsed)
    {
    }

    // A null was read
    bool null()
    {
        return add(nullptr);
    }

    // true or false was read
    bool boolean(bool value)
    {
        return add(value);
    }

    // A whole number with a minus sign was read
    bool number_integer(json::number_integer_t value)
    {
        return add(value);
    }

    // A whole number with no minus sign was read
    bool number_unsigned(json::number_unsigned_t value)
    {
        return add(value);
    }

    // A number with a fraction or an exponent was read, or a whole number
    // too big for 64 bits
    bool number_float(json::number_float_t value, const json::string_t&)
    {
        return add(value);
    }

    // Some text was read
    bool string(json::string_t& value)
    {
        return add(value);
    }

    // Binary data was read, which JSON text never holds
    bool binary(json::binary_t& value)
    {
        return add(json::binary(value));
    }

    // An object starts
    bool start_object(std::size_t)
    {
        names_.emplace_back();
        return open(json::object());
    }

    // The name of an object's next field was read. A name that comes a
    // third time is the same problem, so it's noted only the second time.
    // In a top-level list, the entry being read is the last in it so far
    bool key(json::string_t& name)
    {
        if (++names_.back()[name] == 2)
        {
            const json& whole = parsed_.value;
            parsed_.repeats.push_back(
                Repeat{whole.is_array() ? whole.size() : 0, name});
        }
        field_ = name;
        return true;
    }

    // The object being read ends
    bool end_object()
    {
        names_.pop_back();
        open_.pop_back();
        return true;
    }

    // A list starts
    bool start_array(std::size_t)
    {
        return open(json::array());
    }

    // The list being read ends
    bool end_array()
    {
        open_.pop_back();
        return true;
    }

    // The text isn't JSON. Position is how many characters were read, and
    // the parser counts a line each time it reads a line break, so the line
    // it stopped at is one more than the line breaks it read
    bool parse_error(std::size_t position, const std::string&,
                     const json::exception&)
    {
        const std::string_view read =
            std::string_view(text_).substr(0, position);
        parsed_.line =
            1 + static_cast<int>(std::count(read.begin(), read.end(), '\n'));
        return false;
    }

private:
    // Puts a value in its place: as the whole, in the list being read, or
    // as the field being read, and returns where it went. A field named
    // twice keeps its last value, as nlohmann/json's own builder does
    json& place(json value)
    {
        if (open_.empty())
        {
            parsed_.value = std::move(value);
            return parsed_.value;
        }
        json& parent = *open_.back();
        if (parent.is_object())
        {
            return parent[field_] = std::move(value);
        }
        parent.push_back(std::move(value));
        return parent.back();
    }

    // Puts a value that was read in its place
    bool add(json value)
    {
        place(std::move(value));
        return true;
    }

    // Puts a list or an object in its place, to read what it holds into.
    // Only the innermost one grows, so the pointers to the ones around it
    // stay good
    bool open(json value)
    {
        open_.push_back(&place(std::move(value)));
        return true;
    }

    const std::string& text_;
    Parsed& parsed_;
    std::vector<json*> open_;   // the lists and objects being read, the
                                // innermost last
    std::string field_;         // the field whose value comes next

    // How often each field's name has come in each object being read, the
    // innermost last
    std::vector<std::map<std::string, int>> names_;
};

}

Parsed parseJson(const std::string& text)
{
    // Strictly JSON: nothing may follow the value, and comments aren't
    // allowed. The parser skips a byte order mark at the start itself
    Parsed parsed;
    Builder builder(text, parsed);
    parsed.valid = json::sax_parse(text, &builder, json::input_format_t::json,
                                   true, false);
    return parsed;
}

std::string shown(const json& value)
{
    if (value.is_array())
    {
        return "a list";
    }
    if (value.is_object())
    {
        return "an object";
    }

    // Replacing any bytes that aren't UTF-8 means dump() never throws,
    // though text that's been read is always UTF-8
    return value.dump(-1, ' ', false, json::error_handler_t::replace);
}

}
