// A problem with the data as a line a program shows: its file, its entry
// and what's wrong.
#pragma once
#include <string>    // std::string, for the problem as text
#include "Load.h"

namespace content
{

// A problem as a line a program shows: its file, its entry if it has one,
// and what's wrong, as in cards.json, brace: "cost" is missing
std::string problemText(const Problem& problem);

}
