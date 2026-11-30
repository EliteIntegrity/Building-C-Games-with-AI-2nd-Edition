// Every Choice a player could make now, in a fight or a run, for the bot's
// callers and the tests, as docs/BOT.md says. The fronts don't list their
// Choices themselves: this tries each one they could take through their
// canApply(), as the card table does
#pragma once
#include <vector>    // std::vector, for the Choices
#include "Choice.h"
#include "Fight.h"
#include "Run.h"

namespace rules
{

// Every Choice the fight allows now, as a player would make them, so no
// dev command. Each is one that the fight's canApply() allows. They come
// in this order: each card in the hand from the left, first with no target
// and then at each enemy from the left, and then ending the turn. Empty
// once the fight is over
std::vector<Choice> legalChoices(const Fight& fight);

// Every Choice the run allows now, as a player would make them, so no dev
// command. In a fight they're the fight's, as legalChoices() gives them for
// it. Each is one that the run's canApply() allows. Between fights they
// come in the order ChoiceKind lists their kinds, and within a kind from
// the first place in the map, the first card or the first option. Empty
// once the run is over
std::vector<Choice> legalChoices(const Run& run);

}
