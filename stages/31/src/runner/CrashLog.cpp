// How the runner reads a crash log the game left, as CrashLog.h says.
#include "CrashLog.h"
#include <cstddef>   // std::size_t, for places in the text
#include <cstdio>    // std::snprintf, for the record's data
#include <vector>    // std::vector, for the log's first lines
#include "rules/Record.h"
#include "rules/SavedFight.h"

namespace runner
{

namespace
{

// This text with every "\r\n" made "\n"
std::string withPlainLines(const std::string& text)
{
    std::string plain;
    for (std::size_t at = 0; at < text.size(); ++at)
    {
        if (!(text[at] == '\r' && at + 1 < text.size() &&
              text[at + 1] == '\n'))
        {
            plain += text[at];
        }
    }
    return plain;
}

// The rest of this line after this word and a space, if it starts with
// them
std::optional<std::string> after(const std::string& line,
                                 const std::string& word)
{
    const std::string start = word + " ";
    if (line.rfind(start, 0) != 0)
    {
        return std::nullopt;
    }
    return line.substr(start.size());
}

}

std::optional<CrashLog> crashLogFrom(const std::string& text)
{
    // The six lines before the record, each ended by "\n", and then the
    // record, whatever it holds
    const std::string plain = withPlainLines(text);
    std::vector<std::string> lines;
    std::size_t at = 0;
    while (lines.size() < 6)
    {
        const std::size_t end = plain.find('\n', at);
        if (end == std::string::npos)
        {
            return std::nullopt;
        }
        lines.push_back(plain.substr(at, end - at));
        at = end + 1;
    }
    const std::optional<std::string> version = after(lines[1], "version");
    const std::optional<std::string> data = after(lines[2], "data");
    const std::optional<std::string> seed = after(lines[3], "seed");
    const std::optional<std::string> error = after(lines[4], "error");
    if (lines[0] != "crash" || !version || !data || !seed || !error ||
        lines[5] != "record")
    {
        return std::nullopt;
    }
    return CrashLog{*version, *seed, *error, plain.substr(at), *data};
}

namespace
{

// The record in this record so far, a run's or a practice fight's, as its
// save holds it, or nothing if it can't be read
std::optional<rules::Record> recordIn(const std::string& record)
{
    if (isRunRecord(record))
    {
        return rules::Record::fromText(record);
    }
    const std::optional<rules::SavedFight> saved =
        rules::SavedFight::fromText(record);
    if (!saved.has_value())
    {
        return std::nullopt;
    }
    return saved->record;
}

}

std::string crashLogMismatch(const CrashLog& log)
{
    if (log.record.empty())
    {
        return "";
    }
    const std::optional<rules::Record> record = recordIn(log.record);
    if (!record.has_value())
    {
        return "";
    }
    char data[17] = {};
    std::snprintf(data, sizeof data, "%016llx",
                  static_cast<unsigned long long>(record->fingerprint));
    const std::string seed = std::to_string(record->seed);
    if (seed == log.seed && data == log.data)
    {
        return "";
    }
    return "The crash log says seed " + log.seed + " and data " + log.data +
           ", but its record is of seed " + seed + " with data " + data +
           ", so it isn't one crash's, and isn't replayed";
}

std::size_t crashChoices(const std::string& record)
{
    const std::optional<rules::Record> read = recordIn(record);
    return read.has_value() ? read->choices.size() : 0;
}

bool isRunRecord(const std::string& record)
{
    return record == "run" || record.rfind("run\n", 0) == 0;
}

}
