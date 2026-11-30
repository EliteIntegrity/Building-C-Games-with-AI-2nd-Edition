// The names of the run's save and the volumes' file in the saves folder,
// and whether a run is over.
#pragma once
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

// Whether the run is won or lost, as its View says
bool isOver(const rules::Run& run);

}
