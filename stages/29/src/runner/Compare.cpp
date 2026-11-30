// The runner's compare command, carried out, as Compare.h says.
#include "Compare.h"
#include <cstddef>   // std::size_t, for places in the batches
#include <cstdio>    // std::printf and std::fprintf, for what it says
#include <optional>  // std::optional, for a batch that can't be read
#include "RunsFile.h"

namespace runner
{

namespace
{

// What it says of words it can't judge
constexpr const char* COMPARE_USAGE =
    "Usage: runner compare <first folder> <second folder>\n"
    "judges two batches of the same seeds, in the same order, from their\n"
    "runs.txt\n";

// The verdict on these runs, of which the first batch alone won a and the
// second alone b, over this many seeds, as docs/BALANCE.md gives it: the
// difference means something when (b - a) squared is at least 4 times
// (a + b), two standard deviations, in whole numbers
const char* verdictOn(long long seeds, long long a, long long b)
{
    if (seeds < FEWEST_JUDGED)
    {
        return "too few";
    }
    const long long difference = b - a;
    const bool means = difference * difference >= 4 * (a + b);
    if (means && b > a)
    {
        return "better";
    }
    if (means && a > b)
    {
        return "worse";
    }
    return "same";
}

}

int compare(const std::vector<std::string>& words)
{
    if (words.size() != 2)
    {
        std::fprintf(stderr, "%s", COMPARE_USAGE);
        return 1;
    }
    const std::optional<std::vector<RunsLine>> first = runsIn(words[0]);
    const std::optional<std::vector<RunsLine>> second = runsIn(words[1]);
    if (!first.has_value() || !second.has_value())
    {
        return 1;
    }
    bool same = first->size() == second->size();
    for (std::size_t place = 0; same && place < first->size(); ++place)
    {
        same = (*first)[place].seed == (*second)[place].seed;
    }
    if (!same)
    {
        std::fprintf(stderr, "The two batches aren't of the same seeds, in "
                             "the same order\n");
        return 1;
    }

    // Only the seeds one batch won and the other didn't say anything of
    // the difference, and every end but won is no win
    long long firstWon = 0;
    long long secondWon = 0;
    long long onlyFirst = 0;
    long long onlySecond = 0;
    for (std::size_t place = 0; place < first->size(); ++place)
    {
        const bool a = (*first)[place].end == "won";
        const bool b = (*second)[place].end == "won";
        firstWon += a ? 1 : 0;
        secondWon += b ? 1 : 0;
        onlyFirst += a && !b ? 1 : 0;
        onlySecond += b && !a ? 1 : 0;
    }
    const long long seeds = static_cast<long long>(first->size());
    std::printf("seeds %lld\nwon %lld %lld\nonly first %lld\n"
                "only second %lld\nverdict %s\n",
                seeds, firstWon, secondWon, onlyFirst, onlySecond,
                verdictOn(seeds, onlyFirst, onlySecond));
    return 0;
}

}
