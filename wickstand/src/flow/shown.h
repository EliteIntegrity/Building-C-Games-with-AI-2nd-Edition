// What the screen shows of a run, worked out apart from the drawing, so
// that the look draws by it and the bot sees by it, and the two can never
// disagree: where the view is, where the light is and how far it reaches,
// which creatures show, in the light or as eyes in the dark, whose eyes are
// shut in a blink, and whether a bat's tell shows any of its ring. It needs
// no SDL and no clock: the eyes blink by the run's own steps.
//
// The look gives it the view as it draws it, flickering and shaking. The
// bot is given the least that the flicker and the shake always show, by
// leastDrawn, so that it never sees what the screen may not show.
#pragma once

#include <cstdint>

#include "base/vec2.h"
#include "rules/run.h"
#include "rules/world.h"

// How the view is drawn, as far as what it shows.
struct Drawn {
    Vec2 corner;         // the chamber's place at the view's top left
    float inset = 0.0f;  // how far in from each edge the view counts as
                         // showing, for a view that may be jolted that far
    Vec2 lamp;           // where the light's middle is
    float light = 0.0f;  // how far the light reaches
    int64_t steps = 0;   // the run's steps so far, which the eyes blink by
};

// What shows of a creature at its place.
enum class Glimpse : uint8_t {
    None,  // nothing: off the view, or out in the dark past its eyes
    Seen,  // the creature, in the light, or its eyes shining in the dark
    Shut,  // nothing, for now, since its eyes are shut in a blink, and in
           // the dark they're all that shows of it
};

// "Creatures show only as their eyes, out to 1.7 times the light's reach
// plus 36 pixels."
inline constexpr float kEyeShare = 1.7f;
inline constexpr float kEyeMore = 36.0f;

// How far the helmet rolls from the fallen caver, where the light's
// middle is after a fall.
inline constexpr float kHelmetRolled = 9.0f;

// The most a shake jolts the view, in whole pixels, across or down, which
// each of the look's shakes keeps within.
inline constexpr float kMostJolt = 6.0f;

// How high a Drip Bat hangs above its shadow through its tell, where its
// eyes and its ring are drawn.
inline constexpr float kHangHeight = 7.0f;

// How wide a tell's ring is across, in pixels, as the tell begins and as
// the bat swoops.
inline constexpr float kTellWidest = 48.0f;
inline constexpr float kTellNarrowest = 12.0f;

// Returns how much the lamp's flicker can take from its reach, or add to
// it, as a share of it: a little at first, and more as the oil runs low.
float flickerShare(const World& world);

// Returns where the light's middle is: the lamp on the caver's helmet, or
// where the helmet rolled, a step away, after a fall.
Vec2 lampOf(const Run& run);

// Returns the chamber's place at the view's top left as it follows the
// caver in whole pixels, before any shake.
Vec2 viewCorner(Vec2 caver);

// Returns the view of a world as the bot is held to it, the least that the
// screen always shows: around the caver, unshaken but counted only from
// kMostJolt in from each edge, and lit from the lamp, as far as its
// flicker always lights, at its least, at a step of the run.
Drawn leastDrawn(const World& world, Vec2 lamp, int64_t steps);

// Says whether a place is on the view, as it's drawn.
bool onTheView(const Drawn& drawn, Vec2 at);

// Returns how far from the light's middle the eyes shine, for a light that
// reaches so far.
float eyesReach(float light);

// Says whether a creature's eyes are shut in a blink at a step, each
// creature blinking in its own time, by its id.
bool eyesShut(int32_t id, int64_t steps);

// Returns what shows of a creature at a place, by its id: the creature, in
// the light; its eyes, in the dark out to where they shine, unless they're
// shut in a blink; or nothing.
Glimpse glimpseOf(const Drawn& drawn, Vec2 at, int32_t id);

// Returns how wide a tell's ring is across, by how much of the tell is
// left, from 1 as it begins to 0 as the bat swoops, closing evenly from
// kTellWidest to kTellNarrowest.
float tellAcross(float left);

// Returns the middle of a hanging bat's eyes and ring, above its shadow.
Vec2 tellMiddle(const Bat& bat);

// Says whether any of a tell's ring shows on the view: a ring so wide
// across around its middle.
bool ringShows(const Drawn& drawn, Vec2 middle, float across);
