// How a batch's runs.txt is read back, as RunsFile.h says.
#include "RunsFile.h"
#include <cstddef>   // std::size_t, for places in a line
#include <cstdio>    // std::fprintf and std::snprintf
#include <fstream>   // std::ifstream, to read a file
#include <iterator>  // std::istreambuf_iterator, to read a whole file
#include <set>       // std::set, for the seeds already read
#include <sstream>   // std::istringstream, to read the lines

namespace runner
{

namespace
{

// The whole number these digits are, of at most digits of them, in this
// base, 10 or 16, with nothing else, or nothing. Hexadecimal digits are in
// lower case
std::optional<std::uint64_t> numberIn(const std::string& word,
                                      std::size_t digits, int base)
{
    if (word.empty() || word.size() > digits)
    {
        return std::nullopt;
    }
    std::uint64_t number = 0;
    for (const char digit : word)
    {
        int value = -1;
        if (digit >= '0' && digit <= '9')
        {
            value = digit - '0';
        }
        else if (base == 16 && digit >= 'a' && digit <= 'f')
        {
            value = digit - 'a' + 10;
        }
        if (value < 0)
        {
            return std::nullopt;
        }
        number = number * static_cast<std::uint64_t>(base) +
                 static_cast<std::uint64_t>(value);
    }
    return number;
}

// The biggest seed a batch plays, as docs/BOT.md says
constexpr std::uint64_t LAST_SEED = 4294967295;

// The run this line of runs.txt says, or nothing if it isn't one, as one
// with a seed bigger than a batch plays isn't
std::optional<RunsLine> runOn(const std::string& line)
{
    std::istringstream words(line);
    std::string seed;
    std::string end;
    std::string level;
    std::string hash;
    std::string more;
    if (!(words >> seed >> end >> level >> hash) || (words >> more) ||
        line != seed + " " + end + " " + level + " " + hash)
    {
        return std::nullopt;
    }
    const std::optional<std::uint64_t> seedNumber = numberIn(seed, 10, 10);
    const std::optional<std::uint64_t> levelNumber = numberIn(level, 3, 10);
    const std::optional<std::uint64_t> hashNumber = numberIn(hash, 16, 16);
    const bool ends = end == "won" || end == "lost" || end == "stuck" ||
                      end == "endless";
    if (!seedNumber.has_value() || *seedNumber > LAST_SEED ||
        !levelNumber.has_value() || !hashNumber.has_value() ||
        hash.size() != 16 || !ends)
    {
        return std::nullopt;
    }
    return RunsLine{*seedNumber, end, static_cast<int>(*levelNumber),
                    *hashNumber};
}

}

std::optional<std::string> fileText(const std::string& path)
{
    std::ifstream file(path, std::ios::binary);
    if (!file)
    {
        return std::nullopt;
    }
    return std::string(std::istreambuf_iterator<char>(file),
                       std::istreambuf_iterator<char>());
}

std::optional<std::vector<RunsLine>> runsIn(const std::string& folder)
{
    const std::optional<std::string> text = fileText(folder + "/runs.txt");
    if (!text.has_value())
    {
        std::fprintf(stderr, "%s holds no runs.txt\n", folder.c_str());
        return std::nullopt;
    }
    std::vector<RunsLine> runs;
    std::set<std::uint64_t> seeds;
    std::istringstream lines(*text);
    std::string line;
    while (std::getline(lines, line))
    {
        const std::optional<RunsLine> run = runOn(line);
        if (!run.has_value())
        {
            std::fprintf(stderr, "%s/runs.txt has a line that isn't a run's: "
                                 "%s\n",
                         folder.c_str(), line.c_str());
            return std::nullopt;
        }

        // From Part 5's review: a batch plays each seed once, so a seed
        // there twice would count one run as two
        if (!seeds.insert(run->seed).second)
        {
            std::fprintf(stderr, "%s/runs.txt holds seed %llu more than "
                                 "once\n",
                         folder.c_str(),
                         static_cast<unsigned long long>(run->seed));
            return std::nullopt;
        }
        runs.push_back(*run);
    }
    if (runs.empty())
    {
        std::fprintf(stderr, "%s/runs.txt holds no runs\n", folder.c_str());
        return std::nullopt;
    }
    return runs;
}

std::string hexOf(std::uint64_t value)
{
    char text[17] = {};
    std::snprintf(text, sizeof text, "%016llx",
                  static_cast<unsigned long long>(value));
    return text;
}

}
