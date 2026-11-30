// A batch's runs.txt read back, from Chapter 27, as runner numbers and
// runner compare read it: a line for each run, as docs/BOT.md gives it.
#pragma once
#include <cstdint>   // std::uint64_t, for a seed and a hash
#include <optional>  // std::optional, for a file that can't be read
#include <string>    // std::string, for paths, ends and texts
#include <vector>    // std::vector, for the runs' lines

namespace runner
{

// From Chapter 27: one line of a batch's runs.txt, read back
struct RunsLine
{
    std::uint64_t seed = 0;
    std::string end;          // won, lost, stuck or endless
    int level = 0;            // the hero's level as the run ended
    std::uint64_t hash = 0;   // the run's hash as it ended
};

// From Chapter 27: the whole of the file at this path, read byte for byte,
// or nothing if it can't be read
std::optional<std::string> fileText(const std::string& path);

// From Chapter 27: the lines of the runs.txt in this folder, each as
// docs/BOT.md gives it, `<seed> <end> <level> <hash>`, or nothing once it
// has said on stderr that the folder has none, or which line isn't a run's.
// From Part 5's review, a seed bigger than a batch plays makes a line no
// run's, and it says so too of a seed there more than once, and of a
// runs.txt with no runs
std::optional<std::vector<RunsLine>> runsIn(const std::string& folder);

// From Chapter 27: a hash or a fingerprint as runs.txt and numbers.txt
// write it, as 16 hexadecimal digits in lower case
std::string hexOf(std::uint64_t value);

}
