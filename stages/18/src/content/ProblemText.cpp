#include "ProblemText.h"

namespace content
{

std::string problemText(const Problem& problem)
{
    if (problem.entry.empty())
    {
        return problem.file + ": " + problem.what;
    }
    return problem.file + ", " + problem.entry + ": " + problem.what;
}

}
