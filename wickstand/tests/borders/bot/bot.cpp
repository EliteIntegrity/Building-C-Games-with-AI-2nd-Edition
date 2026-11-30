// Not built. The bot's rules, with each kind of fault the check of borders
// and habits looks for in them, which tests/borders/expected.txt lists:
// reading the world behind the screen, a chance and a clock of their own,
// and math that can differ between builds.
#include "bot/bot.h"
#include "bot/sight.h"
#include "flow/commands.h"
#include "base/vec2.h"
#include <vector>
#include "rules/world.h"
#include "flow/flow.h"
#include <flow/flow.h>
#include <rules/run.h>
#include "bot/batch.h"
#include "base/rng.h"
#include <chrono>

// Returns the way a bat is, which the bot may work out only exactly.
float wayTo(Vec2 from, Vec2 to) {
    return std::atan2(to.y - from.y, to.x - from.x);
}
