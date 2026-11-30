// The runner's compare command, from Chapter 27: two batches over the same
// seeds judged against each other, run by run, as "Judging One Card or One
// Find" in docs/BALANCE.md says.
#pragma once
#include <string>    // std::string, for the command's words
#include <vector>    // std::vector, for the command's words

namespace runner
{

// From Chapter 27: the fewest seeds a judgment is made on, as
// docs/BALANCE.md says: with fewer, the verdict is "too few"
constexpr long long FEWEST_JUDGED = 1000;

// From Chapter 27: judges the two batches these words, the ones after
// "compare", name, `<first folder> <second folder>`, from each folder's
// runs.txt alone, as docs/BALANCE.md says, and says its five lines, from
// "seeds" to "verdict", on stdout. Returns 1, saying why on stderr, for
// words it can't judge, a folder with no runs.txt or a line in it that
// isn't a run's, or batches that aren't of the same seeds, in the same
// order, and otherwise 0
int compare(const std::vector<std::string>& words);

}
