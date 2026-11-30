// The runner's numbers command, carried out, as Numbers.h says.
#include "Numbers.h"
#include <chrono>       // std::chrono::steady_clock, for how fast it counted
#include <cstdio>       // std::printf and std::fprintf, for what it says
#include <filesystem>   // std::filesystem, for numbers.txt
#include <fstream>      // std::ofstream, to write numbers.txt
#include <optional>     // std::optional, for what can't be read
#include <sstream>      // std::istringstream, to read the summary
#include "Data.h"
#include "RunsFile.h"
#include "Tally.h"
#include "rules/Record.h"

namespace runner
{

namespace
{

// What it says of words it can't count
constexpr const char* NUMBERS_USAGE =
    "Usage: runner numbers <folder> [--data <folder>]\n"
    "counts the numbers of the finished batch in the folder, played with\n"
    "the data in the folder --data names, or else the project's data/, into\n"
    "numbers.txt there\n";

// The runs a batch's summary says it played, by its first line, `runs <n>`,
// or nothing if its first line isn't that
std::optional<long long> runsSaid(const std::string& summary)
{
    std::istringstream text(summary);
    std::string line;
    std::getline(text, line);
    std::istringstream words(line);
    std::string word;
    long long runs = -1;
    std::string more;
    if (!(words >> word >> runs) || word != "runs" || runs < 0 ||
        (words >> more) || line != "runs " + std::to_string(runs))
    {
        return std::nullopt;
    }
    return runs;
}

// Why this run's record, in this folder, doesn't replay to the hash on its
// line with this data, counting it in the tally if it does, or "" if it does
std::string countRecord(const std::string& folder, const RunsLine& run,
                        const content::Content& data, Tally& tally)
{
    const std::string path =
        folder + "/run-" + std::to_string(run.seed) + ".txt";
    const std::optional<std::string> text = fileText(path);
    if (!text.has_value())
    {
        return path + " isn't there";
    }
    const std::optional<rules::Record> record = rules::Record::fromText(*text);
    if (!record.has_value() || !record->run)
    {
        return path + " isn't a run's record";
    }
    if (record->version != rules::RULES_VERSION)
    {
        return "it was made with version " + std::to_string(record->version) +
               " of the rules, and these are version " +
               std::to_string(rules::RULES_VERSION);
    }
    if (record->fingerprint != data.fingerprint)
    {
        return "it was played with other data files, whose fingerprint is " +
               hexOf(record->fingerprint) + ", and these data files' is " +
               hexOf(data.fingerprint);
    }
    if (record->seed != run.seed)
    {
        return "its seed is " + std::to_string(record->seed);
    }
    const std::optional<std::uint64_t> hash =
        tally.count(*record, run.end, run.level);
    if (!hash.has_value())
    {
        return "the run refused one of its choices";
    }
    if (*hash != run.hash)
    {
        return "it replays to " + hexOf(*hash) + ", and runs.txt says " +
               hexOf(run.hash);
    }
    return "";
}

// Counts the batch in this folder, whose summary this is, with this data,
// and writes numbers.txt there. Returns 1 if it can't, saying why
int count(const std::string& folder, std::string summary,
          const content::Content& data)
{
    const std::optional<long long> said = runsSaid(summary);
    if (!said.has_value())
    {
        std::fprintf(stderr, "%s/summary.txt doesn't start with its runs\n",
                     folder.c_str());
        return 1;
    }
    const std::optional<std::vector<RunsLine>> runs = runsIn(folder);
    if (!runs.has_value())
    {
        return 1;
    }
    if (static_cast<long long>(runs->size()) != *said)
    {
        std::fprintf(stderr, "%s/runs.txt holds %zu runs, and its summary "
                             "says %lld\n",
                     folder.c_str(), runs->size(), *said);
        return 1;
    }

    const auto start = std::chrono::steady_clock::now();
    Tally tally(data);
    for (const RunsLine& run : *runs)
    {
        const std::string why = countRecord(folder, run, data, tally);
        if (!why.empty())
        {
            std::fprintf(stderr, "Run %llu's record doesn't replay: %s\n",
                         static_cast<unsigned long long>(run.seed),
                         why.c_str());
            return 1;
        }
    }
    if (!summary.empty() && summary.back() != '\n')
    {
        summary += "\n";
    }
    const std::string path = folder + "/numbers.txt";
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    file << summary << "data " << hexOf(data.fingerprint) << "\n"
         << tally.lines();
    file.close();
    if (!file)
    {
        std::fprintf(stderr, "Couldn't write %s\n", path.c_str());
        std::error_code ignored;
        std::filesystem::remove(path, ignored);
        return 1;
    }

    const auto took = std::chrono::steady_clock::now() - start;
    long long ms =
        std::chrono::duration_cast<std::chrono::milliseconds>(took).count();
    ms = ms < 1 ? 1 : ms;
    std::printf("Counted %zu runs in %lld ms, %lld a minute, into %s\n",
                runs->size(), ms,
                static_cast<long long>(runs->size()) * 60000 / ms,
                path.c_str());
    return 0;
}

}

int numbers(const std::vector<std::string>& words)
{
    const bool dataNamed = words.size() == 3 && words[1] == "--data";
    if (words.size() != 1 && !dataNamed)
    {
        std::fprintf(stderr, "%s", NUMBERS_USAGE);
        return 1;
    }
    const std::string& folder = words[0];

    // Any numbers.txt already there goes first, so an old one can't pass
    // for a new one when these can't be counted
    std::error_code ignored;
    std::filesystem::remove(std::filesystem::path(folder) / "numbers.txt",
                            ignored);
    const std::optional<std::string> summary =
        fileText(folder + "/summary.txt");
    if (!summary.has_value())
    {
        std::fprintf(stderr, "%s holds no finished batch: it has no "
                             "summary.txt\n",
                     folder.c_str());
        return 1;
    }
    const std::optional<content::Content> data =
        loadData(dataNamed ? words[2] : std::string(DATA_DIR));
    if (!data.has_value())
    {
        return 1;
    }
    return count(folder, *summary, *data);
}

}
