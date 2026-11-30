// Not built. A file of the bot's that isn't its rules, which may use the
// fronts of the flow, the rules and base, but no more, and keeps the rules'
// habits, as tests/borders/expected.txt lists.
#include "bot/see.h"
#include "flow/flow.h"
#include "flow/layout.h"
#include "rules/run.h"
#include "base/rng.h"
#include "rules/systems.h"
#include "look/look.h"
#include <SDL3/SDL.h>
#include "helper.h"

// Draws twice in one statement, which builds may order differently.
float twice(Rng& rng) { return rng.unit() + rng.unit(); }
