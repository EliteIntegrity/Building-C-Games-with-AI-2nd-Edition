// problemText(), a problem with the data as a line of text, as
// ProblemText.h says.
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
