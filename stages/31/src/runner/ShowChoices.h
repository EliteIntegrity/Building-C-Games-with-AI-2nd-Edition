// The choices the runner's show command lists, from the end of Chapter 26:
// each as the record writes it, and what it does.
#pragma once
#include "rules/Catalog.h"
#include "rules/Run.h"

namespace runner
{

// Prints the choices rules::Run::allowed() gives now, in its order, under
// a heading, each on a line of its own: two spaces, the line the record
// writes for it, such as "play 0 1", padded with spaces to 14 characters,
// two spaces, and what it does in a few words, as in "Play Pick Swing at
// the Pale Crawler." Or, once the run is over, a line that says there are
// none
void sayChoices(const rules::Run& run, const rules::Catalog& catalog);

}
