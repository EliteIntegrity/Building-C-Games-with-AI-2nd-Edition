// The names of the run's save and the volumes' file in the saves folder,
// and whether a run is over.
#pragma once
#include "platform/Saves.h"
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

// From Chapter 23: these two are the saves a browser keeps, as the
// platform keeps them, and as docs/PLATFORM.md says
static_assert(platform::keeps(RUN_SAVE, true) &&
              platform::keeps(SETTINGS_SAVE, true));

// From Chapter 23: what the dev screen's Save says in a browser, which
// keeps no records, rather than saving one, as docs/PLATFORM.md says
constexpr const char* NO_RECORDS =
    "A browser keeps no records, so nothing is saved";

// Whether the run is won or lost, as its View says
bool isOver(const rules::Run& run);

}
