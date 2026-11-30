// The runner's show command, from the end of Chapter 26: a run as a player
// sees it at the end of its record, and the choices it allows there.
#pragma once
#include <string>    // std::string, for the record's path and text
#include "content/Load.h"

namespace runner
{

// From the end of Chapter 26: replays a run's record, the text of the file
// at this path, as replayRun() does, and prints the run as it stands at
// the end, as a player sees it, read through its Views and the catalog
// alone: in a fight, the hero, the Light, the enemies and what each will
// do as far as the lamp shows, the hand and the piles; between fights, the
// hero's health, silver, lamp, finds and deck, and on the map, the places
// as far as the lamplight reaches; at a place, what it offers; and once
// the run is over, that it's ended, and how. Each card, move, status and
// find is in the words the screens give it, which from Chapter 28 are the
// words part's, as docs/WORDS.md says: in a fight, under the lamp, what
// changed the Light in the last choice, and why, and the intentions said
// with a Field Journal made from the record's own fights, noted choice by
// choice as the replay makes them, as docs/JOURNAL.md says. Last come
// the choices rules::Run::allowed() gives, each on a line of its own that
// starts with the line the record writes for it, such as "play 0 1", so
// adding that line to the record makes it, and then what it does. The same
// record always shows the same text. Returns 1, and says why on stderr, as
// replayRun() does, if the record can't be replayed. Otherwise returns 0
int show(const content::Content& data, const std::string& path,
         const std::string& text);

}
