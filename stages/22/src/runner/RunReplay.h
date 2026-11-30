// Replaying a run's save, from Chapter 19, as the runner's replay command
// does.
#pragma once
#include <string>    // std::string, for the save's path and text
#include "content/Load.h"

namespace runner
{

// From Chapter 19: replays a run's save, the text of the file at this
// path, such as the saves folder's run.txt, which the game saves after
// every choice, or the run so far that the dev screen saves in a run. It
// makes the run as the game does, from the data files' catalog, tuning and
// fingerprint and the save's seed, makes the save's choices in it, and
// prints the run's hash, as 16 hexadecimal digits in lower case, as
// "runner replay" prints a fight's. A run is saved after every choice, so
// its hash is printed whether or not the run is over. Returns 1, and says
// why on stderr, if the text isn't a run's record, is from another version
// of the rules, or was saved with other data files, or if the run refuses
// one of its choices. Otherwise returns 0
int replayRun(const content::Content& data, const std::string& path,
              const std::string& text);

}
