// Loading the data files, as Data.h says.
#include "Data.h"
#include <cstddef>   // std::size_t, for counting the problems
#include <cstdio>    // std::fprintf, for the problems
#include "content/ProblemText.h"

namespace runner
{

std::optional<content::Content> loadData(const std::string& folder)
{
    content::Content data = content::loadFolder(folder);
    if (data.problems.empty())
    {
        return data;
    }
    const std::size_t count = data.problems.size();
    std::fprintf(stderr, "The data files in %s have %zu problem%s:\n",
                 folder.c_str(), count, count == 1 ? "" : "s");
    for (const content::Problem& problem : data.problems)
    {
        std::fprintf(stderr, "  %s\n", content::problemText(problem).c_str());
    }
    return std::nullopt;
}

}
