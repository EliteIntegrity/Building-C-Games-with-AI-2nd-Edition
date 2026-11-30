// The helpers for Chapter 27's tests, as Chapter27Helpers.h says: the
// runner's commands, and batches and data put together for a test. A
// batch's numbers are counted again in Chapter27Count.cpp.
#include "Chapter27Helpers.h"
#include <algorithm> // std::sort, for a batch's runs by seed
#include <cstdlib>   // std::system, to run the runner
#include <regex>     // std::regex, to read runs.txt and the tuning
#include <string>    // std::string, for paths, words and texts
#include "doctest/doctest.h"
#include "Chapter26Helpers.h"
#include "DataHelpers.h"

Checked runRunner(const std::string& words, const std::string& saidFile)
{
    // The line starts with a command of no quotes, so Windows' own command
    // prompt keeps every quote after it, as a POSIX shell does
    const std::string command = "cd . && \"" + std::string(RUNNER_PROGRAM) +
                                "\" " + words + " > \"" + saidFile +
                                "\" 2>&1";
    Checked checked;
    checked.code = std::system(command.c_str());
    checked.said = fileText(saidFile);
    return checked;
}

std::string quotedWord(const std::string& text)
{
    return "\"" + text + "\"";
}

std::vector<RunLine> runLinesOf(const std::string& text)
{
    static const std::regex form(
        "^([0-9]+) (won|lost|stuck|endless) ([0-9]+) ([0-9a-f]{16})$");
    std::vector<RunLine> lines;
    for (const std::string& line : linesOf(text))
    {
        std::smatch parts;
        REQUIRE_MESSAGE(std::regex_match(line, parts, form), line);
        lines.push_back(RunLine{std::stoull(parts[1]), parts[2],
                                std::stoi(parts[3]), parts[4]});
    }
    return lines;
}

std::string runsText(const std::vector<RunLine>& lines)
{
    std::string text;
    for (const RunLine& line : lines)
    {
        text += std::to_string(line.seed) + " " + line.end + " " +
                std::to_string(line.level) + " " + line.hash + "\n";
    }
    return text;
}

std::string batchOf(const std::string& name, const std::string& from,
                    const std::vector<RunLine>& runs)
{
    REQUIRE_FALSE(runs.empty());
    std::vector<RunLine> ordered = runs;
    std::sort(ordered.begin(), ordered.end(),
              [](const RunLine& a, const RunLine& b)
              {
                  return a.seed < b.seed;
              });
    const std::string folder = freshFolder(name);
    long long ends[4] = {};
    for (const RunLine& run : ordered)
    {
        const std::string record = "run-" + std::to_string(run.seed) + ".txt";
        writeFile(folder, record, fileText(from + "/" + record));
        ends[0] += run.end == "won";
        ends[1] += run.end == "lost";
        ends[2] += run.end == "stuck";
        ends[3] += run.end == "endless";
    }
    writeFile(folder, "runs.txt", runsText(ordered));
    writeFile(folder, "summary.txt",
              "runs " + std::to_string(runs.size()) + "\nseeds " +
                  std::to_string(ordered.front().seed) + " to " +
                  std::to_string(ordered.back().seed) + "\nwon " +
                  std::to_string(ends[0]) + "\nlost " +
                  std::to_string(ends[1]) + "\nstuck " +
                  std::to_string(ends[2]) + "\nendless " +
                  std::to_string(ends[3]) + "\n");
    return folder;
}

std::string dataStartingWith(const std::string& name,
                             const std::vector<std::string>& finds)
{
    const std::string folder = freshFolder(name) + "/data";
    for (const char* file : {"cards.json", "enemies.json", "finds.json",
                             "encounters.json", "discoveries.json"})
    {
        writeFile(folder, file, dataText(file));
    }
    std::vector<std::string> ids;
    for (const std::string& find : finds)
    {
        ids.push_back("\"" + find + "\"");
    }
    const std::regex open("^\\s*\\{");
    writeFile(folder, "tuning.json",
              std::regex_replace(dataText("tuning.json"), open,
                                 "{\n  \"startingFinds\": " + listText(ids) +
                                     ",",
                                 std::regex_constants::format_first_only));
    return folder;
}

std::string numbersLine(const std::string& numbers,
                        const std::string& words)
{
    for (const std::string& line : linesOf(numbers))
    {
        if (line.rfind(words + " ", 0) == 0)
        {
            return line.substr(words.size() + 1);
        }
    }
    return "";
}
