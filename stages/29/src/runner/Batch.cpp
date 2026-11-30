// The runner's batch command, as Batch.h says.
#include "Batch.h"
#include <chrono>       // std::chrono::steady_clock, for how fast it played
#include <cstddef>      // std::size_t, for places among the words
#include <cstdint>      // std::uint32_t and std::uint64_t, for seeds
#include <cstdio>       // std::printf and std::fprintf, for what it says
#include <cstdlib>      // std::_Exit, for the contract's crash
#include <filesystem>   // std::filesystem, for the folder and its files
#include <fstream>      // std::ofstream, to write the files
#include <optional>     // std::optional, for words it can't play
#include "BotRun.h"
#include "Data.h"
#include "rules/Record.h"

namespace runner
{

namespace
{

// The most runs a batch plays, as docs/BOT.md says
constexpr std::uint64_t MOST_RUNS = 1000000;

// The highest seed there is
constexpr std::uint64_t LAST_SEED = 4294967295;

// What it says of words it can't play
constexpr const char* BATCH_USAGE =
    "Usage: runner batch <runs> <first seed> <folder> [--take <card>]...\n"
    "                    [--never <card>]... [--data <folder>] [--stall]\n"
    "plays from 1 to 1,000,000 runs with the bot, from the first seed, each\n"
    "from 0 to 4294967295, writing what they did into the folder\n";

// What the batch was asked to play
struct BatchCommand
{
    std::uint64_t runs = 0;
    std::uint64_t first = 0;
    std::string folder;
    bot::Leanings leanings;
    std::string data = DATA_DIR;
    bool stall = false;                     // from Chapter 27, --stall
    std::optional<std::uint64_t> crashAt;   // for the contract's test
};

// The whole number these words are, of at most ten digits and nothing
// else, or nothing
std::optional<std::uint64_t> wholeNumber(const std::string& word)
{
    if (word.empty() || word.size() > 10)
    {
        return std::nullopt;
    }
    std::uint64_t number = 0;
    for (const char digit : word)
    {
        if (digit < '0' || digit > '9')
        {
            return std::nullopt;
        }
        number = number * 10 + static_cast<std::uint64_t>(digit - '0');
    }
    return number;
}

// The batch these words ask for, as Batch.h gives them, or nothing if they
// ask for none: too few or too many runs, a seed past the last, or a word
// that isn't one of its options
std::optional<BatchCommand> batchIn(const std::vector<std::string>& words)
{
    if (words.size() < 3)
    {
        return std::nullopt;
    }
    BatchCommand command;
    const std::optional<std::uint64_t> runs = wholeNumber(words[0]);
    const std::optional<std::uint64_t> first = wholeNumber(words[1]);
    if (!runs.has_value() || *runs < 1 || *runs > MOST_RUNS ||
        !first.has_value() || *first + *runs - 1 > LAST_SEED)
    {
        return std::nullopt;
    }
    command.runs = *runs;
    command.first = *first;
    command.folder = words[2];
    bool dataNamed = false;
    for (std::size_t place = 3; place < words.size(); place += 2)
    {
        // From Chapter 27, --stall, which has no value after it, once
        if (words[place] == "--stall" && !command.stall)
        {
            command.stall = true;
            --place;
            continue;
        }
        if (place + 1 >= words.size())
        {
            return std::nullopt;
        }
        const std::string& option = words[place];
        const std::string& value = words[place + 1];
        if (option == "--take")
        {
            command.leanings.take.push_back(value);
        }
        else if (option == "--never")
        {
            command.leanings.never.push_back(value);
        }
        else if (option == "--data" && !dataNamed)
        {
            command.data = value;
            dataNamed = true;
        }
        else if (option == "--crash-at" && !command.crashAt.has_value() &&
                 wholeNumber(value).has_value())
        {
            command.crashAt = wholeNumber(value);
        }
        else
        {
            return std::nullopt;
        }
    }
    return command;
}

// Writes this text, byte for byte, as the file at this path, replacing any
// there. Returns false if it couldn't
bool writeText(const std::filesystem::path& path, const std::string& text)
{
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    file << text;
    file.close();
    return static_cast<bool>(file);
}

// The summary docs/BOT.md gives, from these counts of each end
std::string summaryOf(const BatchCommand& command,
                      const std::uint64_t (&ends)[4])
{
    const std::uint64_t last = command.first + command.runs - 1;
    std::string text = "runs " + std::to_string(command.runs) + "\n" +
                       "seeds " + std::to_string(command.first) + " to " +
                       std::to_string(last) + "\n";
    const End order[] = {End::Won, End::Lost, End::Stuck, End::Endless};
    for (const End end : order)
    {
        text += std::string(endName(end)) + " " +
                std::to_string(ends[static_cast<int>(end)]) + "\n";
    }
    for (const std::string& card : command.leanings.take)
    {
        text += "take " + card + "\n";
    }
    for (const std::string& card : command.leanings.never)
    {
        text += "never " + card + "\n";
    }
    if (command.stall)
    {
        text += "stall\n";
    }
    return text;
}

// A run's line in runs.txt: its seed, how it ended, its level and its hash
std::string lineOf(std::uint64_t seed, const BotRun& played)
{
    char hash[17];
    std::snprintf(hash, sizeof hash, "%016llx",
                  static_cast<unsigned long long>(played.hash));
    return std::to_string(seed) + " " + endName(played.end) + " " +
           std::to_string(played.level) + " " + hash + "\n";
}

// Plays the batch, with this data, into its folder, which must be there.
// Returns 1 if a file can't be written or any run was stopped
int play(const BatchCommand& command, const content::Content& data)
{
    namespace fs = std::filesystem;
    const fs::path folder(command.folder);
    const fs::path playing = folder / "playing.txt";
    std::ofstream runs(folder / "runs.txt",
                       std::ios::binary | std::ios::trunc);
    if (!runs)
    {
        std::fprintf(stderr, "Couldn't write %s/runs.txt\n",
                     command.folder.c_str());
        return 1;
    }
    const auto start = std::chrono::steady_clock::now();
    std::uint64_t ends[4] = {};
    for (std::uint64_t place = 0; place < command.runs; ++place)
    {
        const std::uint64_t seed = command.first + place;
        const std::string seedText = std::to_string(seed);
        if (!writeText(playing, seedText + "\n"))
        {
            std::fprintf(stderr, "Couldn't write %s/playing.txt\n",
                         command.folder.c_str());
            return 1;
        }
        if (command.crashAt == seed)
        {
            std::_Exit(3);
        }
        const BotRun played =
            playByBot(data, static_cast<std::uint32_t>(seed),
                      command.leanings, command.stall);
        const std::string record = "run-" + seedText + ".txt";
        if (!writeText(folder / record, played.record.toText()))
        {
            std::fprintf(stderr, "Couldn't write %s/%s\n",
                         command.folder.c_str(), record.c_str());
            return 1;
        }
        runs << lineOf(seed, played) << std::flush;
        ++ends[static_cast<int>(played.end)];
        if (played.end == End::Stuck || played.end == End::Endless)
        {
            std::fprintf(stderr, "Run %s was stopped, %s: %s\n",
                         seedText.c_str(), endName(played.end),
                         played.why.c_str());
        }
    }
    runs.close();
    if (!runs || !writeText(folder / "summary.txt", summaryOf(command, ends)))
    {
        std::fprintf(stderr, "Couldn't write %s/summary.txt\n",
                     command.folder.c_str());
        return 1;
    }
    std::error_code ignored;
    fs::remove(playing, ignored);

    const auto took = std::chrono::steady_clock::now() - start;
    long long ms =
        std::chrono::duration_cast<std::chrono::milliseconds>(took).count();
    ms = ms < 1 ? 1 : ms;
    const unsigned long long runsMade = command.runs;
    std::printf("Played %llu runs in %lld ms, %llu a minute\n", runsMade, ms,
                runsMade * 60000 / static_cast<unsigned long long>(ms));
    const bool stopped = ends[static_cast<int>(End::Stuck)] > 0 ||
                         ends[static_cast<int>(End::Endless)] > 0;
    return stopped ? 1 : 0;
}

}

int batch(const std::vector<std::string>& words)
{
    const std::optional<BatchCommand> command = batchIn(words);
    if (!command.has_value())
    {
        std::fprintf(stderr, "%s", BATCH_USAGE);
        return 1;
    }
    const std::optional<content::Content> data = loadData(command->data);
    if (!data.has_value())
    {
        return 1;
    }
    for (const auto* cards : {&command->leanings.take,
                              &command->leanings.never})
    {
        for (const std::string& card : *cards)
        {
            if (data->catalog.findCard(card) == nullptr)
            {
                std::fprintf(stderr, "The catalog has no card %s\n",
                             card.c_str());
                return 1;
            }
        }
    }

    // A summary is written only once a batch is done, so one left by an
    // earlier batch goes first, and a batch that crashes leaves none
    std::error_code failed;
    std::filesystem::create_directories(command->folder, failed);
    std::filesystem::remove(
        std::filesystem::path(command->folder) / "summary.txt", failed);
    return play(*command, *data);
}

}
