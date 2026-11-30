// The runner's numbers command, carried out, as Numbers.h says.
#include "Numbers.h"
#include <chrono>       // std::chrono::steady_clock, for how fast it counted
#include <cstddef>      // std::size_t, for each way a run ends
#include <cstdint>      // std::uint64_t, for a summary's seeds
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

// The ways a run ends, in the order a summary counts them
constexpr const char* ENDS[] = {"won", "lost", "stuck", "endless"};

// From Part 5's review: what a batch's summary says after its runs, as
// docs/BOT.md gives it: its seeds, from the first to the last, and how many
// runs ended each way, in the order of ENDS
struct Summary
{
    unsigned long long first = 0;
    unsigned long long last = 0;
    long long ends[4] = {};
};

// The whole number on this line of a summary, after this word, as
// `<word> <n>`, or nothing if the line isn't that
std::optional<long long> countOn(const std::string& line, const char* word)
{
    std::istringstream words(line);
    std::string said;
    long long count = -1;
    std::string more;
    if (!(words >> said >> count) || said != word || count < 0 ||
        (words >> more) || line != said + " " + std::to_string(count))
    {
        return std::nullopt;
    }
    return count;
}

// What this summary says after its first line, its runs, or nothing if its
// next five lines aren't its seeds and how many runs ended each way
std::optional<Summary> summaryOf(const std::string& text)
{
    std::istringstream lines(text);
    std::string line;
    std::getline(lines, line);
    std::getline(lines, line);
    std::istringstream words(line);
    std::string seeds;
    std::string to;
    std::string more;
    Summary summary;
    if (!(words >> seeds >> summary.first >> to >> summary.last) ||
        (words >> more) ||
        line != "seeds " + std::to_string(summary.first) + " to " +
                    std::to_string(summary.last))
    {
        return std::nullopt;
    }
    for (std::size_t end = 0; end < 4; ++end)
    {
        std::getline(lines, line);
        const std::optional<long long> count = countOn(line, ENDS[end]);
        if (!count.has_value())
        {
            return std::nullopt;
        }
        summary.ends[end] = *count;
    }
    return summary;
}

// From Part 5's review: why the summary, of the batch in this folder,
// doesn't count these runs' lines, whose number it has been held to, or ""
// if it does: its seeds from the first line's to the last's, and each
// line's among them, and as many lines of each end as it says
std::string summaryMismatch(const std::string& folder,
                            const Summary& summary,
                            const std::vector<RunsLine>& runs)
{
    const std::string named = folder + "/summary.txt says ";
    const std::string range = std::to_string(summary.first) + " to " +
                              std::to_string(summary.last);
    if (summary.first != runs.front().seed ||
        summary.last != runs.back().seed)
    {
        return named + "seeds " + range +
               ", and runs.txt's first and last runs are of seeds " +
               std::to_string(runs.front().seed) + " and " +
               std::to_string(runs.back().seed);
    }
    long long ends[4] = {};
    for (const RunsLine& run : runs)
    {
        if (run.seed < summary.first || run.seed > summary.last)
        {
            return folder + "/runs.txt holds seed " +
                   std::to_string(run.seed) +
                   ", which isn't one of its summary's seeds " + range;
        }
        for (std::size_t end = 0; end < 4; ++end)
        {
            ends[end] += run.end == ENDS[end] ? 1 : 0;
        }
    }
    const auto counted = [](const long long (&counts)[4])
    {
        return std::string("won ") + std::to_string(counts[0]) + ", lost " +
               std::to_string(counts[1]) + ", stuck " +
               std::to_string(counts[2]) + " and endless " +
               std::to_string(counts[3]);
    };
    for (std::size_t end = 0; end < 4; ++end)
    {
        if (ends[end] != summary.ends[end])
        {
            return named + counted(summary.ends) +
                   ", and runs.txt's lines say " + counted(ends);
        }
    }
    return "";
}

// How a run ended, as its replay's View says, in the words of runs.txt's
// ends, or for one that didn't, where it is
std::string endOf(rules::RunPhase phase)
{
    switch (phase)
    {
    case rules::RunPhase::Won:
        return "won";
    case rules::RunPhase::Lost:
        return "lost";
    case rules::RunPhase::Fight:
        return "unfinished, in a fight,";
    default:
        return "unfinished, between fights,";
    }
}

// Why this run's record, in this folder, doesn't replay to its line with
// this data, counting it in the tally if it does, or "" if it does. From
// Part 5's review, it replays to its line's end and level as well as its
// hash: won or lost as it says, and stuck or endless only unfinished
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
    const std::optional<Tally::Replayed> replayed = tally.count(*record);
    if (!replayed.has_value())
    {
        return "the run refused one of its choices";
    }
    if (replayed->hash != run.hash)
    {
        return "it replays to " + hexOf(replayed->hash) +
               ", and runs.txt says " + hexOf(run.hash);
    }
    const std::string ended = endOf(replayed->phase);
    const bool unfinished = ended.rfind("unfinished", 0) == 0;
    const bool stopped = run.end == "stuck" || run.end == "endless";
    if ((unfinished ? !stopped : run.end != ended) ||
        replayed->level != run.level)
    {
        return "it ends " + ended + " on level " +
               std::to_string(replayed->level) + ", and runs.txt says " +
               run.end + " on level " + std::to_string(run.level);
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
    const std::optional<Summary> sums = summaryOf(summary);
    if (!sums.has_value())
    {
        std::fprintf(stderr, "%s/summary.txt doesn't say its seeds and how "
                             "its runs ended after its runs, as a batch "
                             "writes it\n",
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
    const std::string mismatch = summaryMismatch(folder, *sums, *runs);
    if (!mismatch.empty())
    {
        std::fprintf(stderr, "%s\n", mismatch.c_str());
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
