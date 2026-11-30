// The runner's numbers command, from Chapter 27: a finished batch's numbers,
// counted from its files and written as numbers.txt in its folder, as "The
// Numbers" in docs/BALANCE.md says.
#pragma once
#include <string>    // std::string, for the command's words
#include <vector>    // std::vector, for the command's words

namespace runner
{

// From Chapter 27: counts the numbers of the finished batch in the folder
// these words, the ones after "numbers", name, `<folder> [--data <folder>]`,
// from its summary.txt, its runs.txt and each run's record, replayed in the
// run's front with the data in the folder --data names, or else the
// project's data/, and writes them into the folder as numbers.txt, as
// docs/BALANCE.md says, saying how fast it counted. First it takes away any
// numbers.txt already there, so on its errors it leaves none: words it
// can't count, data with problems, a folder that holds no finished batch,
// a runs.txt that doesn't hold as many runs as the summary says, and a
// run's record that isn't there, or doesn't replay to the hash on its line
// with this data. From Part 5's review, also a summary whose seeds and
// ends don't count the lines of runs.txt, and a record that doesn't replay
// to its line's end and level: won or lost as it says, and stuck or endless
// only unfinished. Then it returns 1, saying why on stderr, and otherwise 0
int numbers(const std::vector<std::string>& words);

}
