// Reading a data file's JSON: the value it holds, every field named twice in
// one object, and where the text stopped being JSON.
#pragma once
#include <cstddef>   // std::size_t, for places in a list
#include <string>    // std::string, for the text and field names
#include <vector>    // std::vector, for the fields named twice
#include <nlohmann/json.hpp>

namespace content
{

// A field named twice in one object. nlohmann/json keeps the last value
struct Repeat
{
    // The place, from 1, of the entry in the file's top-level list that
    // holds the object, or 0 when the file's top level isn't a list
    std::size_t entry = 0;

    std::string field;   // the field's name
};

// What reading a file's text as JSON found
struct Parsed
{
    bool valid = false;      // whether the text is JSON
    int line = 0;            // if not, the line, from 1, reading stopped at
    nlohmann::json value;    // if so, the value it holds

    // Each field named twice in one object, in the order they were read
    std::vector<Repeat> repeats;
};

// Reads the text as JSON, as its standard, RFC 8259, has it: in UTF-8, with
// or without a byte order mark at the start, and with no comments and no
// comma after the last item of a list or an object. It never throws
Parsed parseJson(const std::string& text);

// The value as a problem shows it: "a list" or "an object", or as
// nlohmann/json's dump() writes it, so text keeps its double quotes
std::string shown(const nlohmann::json& value);

}
