// Makes what the bot sees from the flow: only what the screen would show a
// player at that moment, as a Sight, which is all the bot is ever given.
#pragma once

#include "bot/sight.h"
#include "flow/flow.h"
#include "flow/shown.h"
#include "rules/tuning.h"
#include "rules/world.h"

// Returns what the screen shows of the flow: the screen that's up, and the
// run as it's drawn there, as seeWorld gives it, in the least view the
// screen always shows, from leastDrawn in flow/shown.h. Given the last
// sight, it remembers where each creature whose eyes are now shut in a
// blink was last seen, until the blink ends, as a person would.
Sight see(const Flow& flow, const Sight* last = nullptr);

// Returns what the screen shows of a world in play, on a screen, with the
// view drawn as drawn says: the caver, its health as the HUD counts it, up
// to a whole number, and how far the light always reaches; every creature
// that glimpseOf shows, in the light or as eyes in the dark, and where one
// was last seen on the last sight, if one is given, while its eyes are
// shut in a blink; every bat hanging still whose ring shows any of itself
// on the view; every spark on the view, since sparks glow; and on the
// cards' screen, the cards and the levels taken. Nothing else of the world
// reaches it.
Sight seeWorld(const World& world, const Tuning& tuning, Screen screen,
               const Drawn& drawn, const Sight* last = nullptr);

// Returns what the screen shows of a world in play, on a screen, as the
// bot sees it with the lamp on the caver, at the run's first step, with
// nothing remembered.
Sight seeWorld(const World& world, const Tuning& tuning, Screen screen);
