// Not built. A look file whose includes are all allowed, and which may use
// <cmath> freely and draw twice in one statement, so the check finds
// nothing here.
#include <SDL3/SDL.h>
#include <cmath>

#include "art/art.h"
#include "base/rng.h"
#include "flow/layout.h"
#include "look/look.h"
#include "look/words.h"
#include "rules/run.h"

// Returns a shimmer that only the eye sees.
float shimmer(Rng& rng) { return std::sin(rng.unit()) * rng.unit(); }
