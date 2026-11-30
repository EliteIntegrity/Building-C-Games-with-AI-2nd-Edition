// Loading the data files, from Chapter 26, as every one of the runner's
// commands does: from the project's data/, or from the folder --data names.
#pragma once
#include <optional>  // std::optional, for data with problems
#include <string>    // std::string, for the folder
#include "content/Load.h"

namespace runner
{

// From Chapter 26: the data files in this folder, as content loads them,
// or nothing once every problem with them is printed on stderr, with the
// folder they're in, so that nothing is played with data that has any
std::optional<content::Content> loadData(const std::string& folder);

}
