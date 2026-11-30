#pragma once
#include <optional>  // std::optional, for a save that isn't there
#include <string>    // std::string, for a file's name and text
#include "rules/Run.h"

namespace game
{

// From Chapter 16: the name of the file in the saves folder that the run
// is saved in after every choice, which the title carries on from
constexpr const char* RUN_SAVE = "run.txt";

// From Chapter 20: the name of the file in the saves folder that the two
// volumes are kept in, between runs, as screen::run::volumesText() writes
// them
constexpr const char* SETTINGS_SAVE = "settings.txt";

// The text of the file with this name in the saves folder, which
// platform::saveText() saves in, or nothing if it isn't there or can't be
// read
std::optional<std::string> loadSaved(const std::string& name);

// Whether the run is won or lost
bool isOver(const rules::Run& run);

}
