// From Part 5's review: what the title makes of the run's save as the game
// starts, a run to carry on or a note saying why there's none, which the
// game asks once, and the tests ask as the game does; and from Part 6's
// review, a finished run it holds, for the expedition log.
#pragma once
#include <cstdint>     // std::uint32_t, for a run's seed
#include <functional>  // std::function, to make a run and set a save aside
#include <optional>    // std::optional, for a save and a run there may not be
#include <string>      // std::string, for the save's text and the note
#include <vector>      // std::vector, for the expedition log
#include "Expeditions.h"
#include "rules/Catalog.h"
#include "rules/Run.h"

namespace screen::run
{

// From Part 5's review: what the title makes of the run's save: the run,
// replayed from it, if it's one to carry on, and what the title says of the
// save, if anything, as TitleInfo's note. From Part 6's review, a run that's
// over, won or lost, is kept apart, as finished, for the expedition log
struct SavedRun
{
    std::optional<rules::Run> run;   // none if there's none to carry on
    std::string note;                // such as why it can't be carried on
    std::optional<rules::Run> finished;   // from Part 6's review: the run
                                          // replayed, if it's over
};

// From Part 6's review: the expedition log, newest first, with the
// expedition of the finished run in this save added to it, as
// withExpedition() adds one, if the log lacks it, as when the game closed
// between keeping the finished run and keeping the log, or the log's save
// failed; or the log as it is, with no finished run or one it has. The
// expedition names this version of the game, as the run's end would have
std::vector<Expedition> withFinishedRun(const std::vector<Expedition>& log,
                                        const SavedRun& saved,
                                        const std::string& version);

// From Part 5's review, moved here from the game: what the title makes of
// the run's save, whose text this is, or nothing if there's none. A run's
// record from these rules is replayed in the run that setupFor() makes for
// its seed, with this catalog, which must outlive the run, and the data's
// fingerprint, and is carried on if it replays and isn't over. A run's
// record from another version of the rules is set aside before any of its
// choices is made, by setAside(), which renames the save to the name it's
// given, run-<seed>-version-<its version>.txt, and returns "" if that
// worked, or what went wrong; or, with no setAside(), as in a browser,
// which keeps no other save, it's left where it is until a new expedition
// saves over it. Either way, the note says so, as it does for a save that
// can't be read, or that its run refuses, as one from other data is
SavedRun savedRun(
    const std::optional<std::string>& text, const rules::Catalog& catalog,
    const std::function<rules::RunSetup(std::uint32_t)>& setupFor,
    const std::function<std::string(const std::string&)>& setAside);

}
