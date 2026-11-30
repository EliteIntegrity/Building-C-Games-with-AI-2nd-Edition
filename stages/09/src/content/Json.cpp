#include "Json.h"
#include <algorithm> // std::count and std::min, to find the line reading
                     // stopped at
#include <cstddef>   // std::ptrdiff_t, for the text read so far
#include <iterator>  // std::next, for the text read so far
#include <map>       // std::map, for the names in each object being read
#include <utility>   // std::move, to put values in place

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
    // Hands over what was read, once the parser is done
    Parsed take(bool valid, const std::string& text);

    // A null was read
    bool null();

    // true or false was read
    bool boolean(bool value);

    // A whole number with a minus sign was read
    bool number_integer(json::number_integer_t value);

    // A whole number with no minus sign was read
    bool number_unsigned(json::number_unsigned_t value);

    // A number with a fraction or an exponent was read, or a whole number
    // too big for 64 bits
    bool number_float(json::number_float_t value, const json::string_t&);

    // Some text was read
    bool string(json::string_t& value);

    // Binary data was read, which JSON text never holds
    bool binary(json::binary_t& value);

    // An object starts
    bool start_object(std::size_t);

    // The name of an object's next field was read
    bool key(json::string_t& name);

    // The object being read ends
    bool end_object();

    // A list starts
    bool start_array(std::size_t);

    // The list being read ends
    bool end_array();

    // The text isn't JSON. Position is how many characters were read
    bool parse_error(std::size_t position, const std::string&,
                     const json::exception&);

private:
    // Puts a value in its place: as the whole, in the list being read, or
    // as the field being read, and returns where it went
    json* add(json value);

    json root_;
    std::vector<json*> open_;    // the lists and objects being read, the
                                 // innermost last
    std::string field_;          // the field whose value comes next
    std::size_t entries_ = 0;    // the values in the top-level list so far
    std::size_t stoppedAt_ = 0;  // how many characters reading took
    std::vector<Repeat> repeats_;

    // How often each field's name has come in each object being read, the
    // innermost last
    std::vector<std::map<std::string, int>> names_;
};

Parsed Builder::take(bool valid, const std::string& text)
{
    Parsed parsed;
    parsed.valid = valid;
    if (valid)
    {
        parsed.value = std::move(root_);
        parsed.repeats = std::move(repeats_);
        return parsed;
    }

    // The parser counts a line each time it reads a line break, so the line
    // it stopped at is one more than the line breaks it read
    const auto read =
        static_cast<std::ptrdiff_t>(std::min(stoppedAt_, text.size()));
    const auto end = std::next(text.begin(), read);
    parsed.line = 1 + static_cast<int>(std::count(text.begin(), end, '\n'));
    return parsed;
}

bool Builder::null()
{
    add(json(nullptr));
    return true;
}

bool Builder::boolean(bool value)
{
    add(json(value));
    return true;
}

bool Builder::number_integer(json::number_integer_t value)
{
    add(json(value));
    return true;
}

bool Builder::number_unsigned(json::number_unsigned_t value)
{
    add(json(value));
    return true;
}

bool Builder::number_float(json::number_float_t value, const json::string_t&)
{
    add(json(value));
    return true;
}

bool Builder::string(json::string_t& value)
{
    add(json(value));
    return true;
}

bool Builder::binary(json::binary_t& value)
{
    add(json::binary(value));
    return true;
}

bool Builder::start_object(std::size_t)
{
    open_.push_back(add(json::object()));
    names_.emplace_back();
    return true;
}

bool Builder::key(json::string_t& name)
{
    // A name that comes a third time is the same problem, so it's noted
    // only the second time
    int& count = names_.back()[name];
    ++count;
    if (count == 2)
    {
        repeats_.push_back(Repeat{entries_, name});
    }
    field_ = name;
    return true;
}

bool Builder::end_object()
{
    open_.pop_back();
    names_.pop_back();
    return true;
}

bool Builder::start_array(std::size_t)
{
    open_.push_back(add(json::array()));
    return true;
}

bool Builder::end_array()
{
    open_.pop_back();
    return true;
}

bool Builder::parse_error(std::size_t position, const std::string&,
                          const json::exception&)
{
    stoppedAt_ = position;
    return false;
}

json* Builder::add(json value)
{
    if (open_.empty())
    {
        root_ = std::move(value);
        return &root_;
    }

    // Only the innermost list or object grows, so the pointers to the ones
    // around it stay good
    json& parent = *open_.back();
    if (parent.is_array())
    {
        if (open_.size() == 1)
        {
            ++entries_;
        }
        parent.push_back(std::move(value));
        return &parent.back();
    }

    // A field named twice keeps its last value, as nlohmann/json's own
    // builder does
    json& slot = parent[field_];
    slot = std::move(value);
    return &slot;
}

}

Parsed parseJson(const std::string& text)
{
    // Strictly JSON: nothing may follow the value, and comments aren't
    // allowed. The parser skips a byte order mark at the start itself
    Builder builder;
    const bool valid = json::sax_parse(
        text, &builder, json::input_format_t::json, true, false);
    return builder.take(valid, text);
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
