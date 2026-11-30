// Not built. A flow file that reaches past the rules' front into one of
// its systems, and into two parts the flow may not use.
#include "flow/flow.h"
#include "rules/run.h"
#include "rules/crawlers.h"
#include "art/art.h"
#include "app/input.h"
#include <cmath>

// The flow isn't held to the rules' habits, so this is no fault.
float wobble(float t) { return std::sin(t) * std::sin(t * 2.0f); }
