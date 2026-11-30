// What the look shows so that the run reads at a glance, worked out apart
// from the drawing, so that a test can check it: a bat's tell, with its
// red eyes and its white ring blinking as it closes; the stretches of the
// pick's arc around the caver, and the way it's drawn aimed as it turns;
// and each Pale Crawler's own tint.
#pragma once

#include <array>
#include <cstdint>

#include "flow/arc.h"
#include "flow/shown.h"

// The look's own names for its signs, kept apart from every other part's.
namespace signs {

// How many times a tell's ring blinks before the bat swoops.
inline constexpr int32_t kTellBlinks = 4;

// How brightly a tell's ring shines between its blinks, against 1 as it
// blinks on, so that it never quite goes.
inline constexpr float kTellDim = 0.3f;

// A bat's tell as it's drawn: its eyes flaring red, and a white ring that
// closes in on it, blinking, as its swoop comes.
struct Tell {
    float across = 0.0f;  // how wide the ring is across, in pixels
    float shine = 0.0f;   // how brightly the ring shines, from 0 to 1
    uint32_t ring = 0;    // the ring's color, as 0xRRGGBB
    uint32_t eyes = 0;    // the eyes' color, as 0xRRGGBB
};

// Returns a bat's tell as it's drawn, by how much of it is left, from 1 as
// it begins to hang still to 0 as it swoops. The ring closes evenly from
// kTellWidest to kTellNarrowest, as tellAcross in flow/shown.h has it, by
// which the bot sees the ring too, and blinks on kTellBlinks times, each
// on for as long as it's off, on as the tell begins.
Tell tellOf(float left);

// A stretch of the pick's arc, from one angle to a greater one, in radians.
struct Span {
    float from = 0.0f;
    float to = 0.0f;
};

// The stretches of the pick's arc to draw around the caver: the swing's,
// centered on its aim, and the backswing's, behind it, if it has one.
struct Spans {
    int32_t count = 0;            // how many of the spans there are, 1 or 2
    std::array<Span, 2> spans{};  // the swing's first
    bool closed = false;  // whether the one span is a whole turn, a ring
                          // with no sides, however its ends round
};

// Returns the stretches of the pick's arc to draw: one whole turn, from
// half a turn behind its aim, once Wide Swing has made it round, or once
// a backswing's stretch meets the swing's behind; or else the swing's
// stretch, and the backswing's if it has one.
Spans spansOf(const PickArc& arc);

// How quickly the arc turns to a new aim: in this many seconds it turns
// most of the way, so that it never jumps from one creature to the next.
inline constexpr float kArcTurn = 0.05f;

// The way the pick's arc is drawn aimed, turning quickly toward each new
// aim the next swing has, never jumping, from the aim it's first given.
class ArcAim {
public:
    // Forgets the way it was aimed, so that the next aim is taken at once,
    // as when the arc isn't drawn, or a new run starts.
    void reset() { up_ = false; }

    // Returns the way to draw the arc aimed, turning toward an aim over the
    // seconds since the last frame, or at once if it was reset.
    float follow(float aim, float seconds);

private:
    float aim_ = 0.0f;  // the way it's drawn aimed
    bool up_ = false;   // whether it was drawn last frame
};

// How much a Pale Crawler's tint lightens or darkens it at most, and how
// much it warms or cools it, as shares of its own color.
inline constexpr float kTintLight = 0.12f;
inline constexpr float kTintWarm = 0.08f;

// Returns the share of red, green and blue a Pale Crawler is drawn with,
// each near 1, by its id, so that each one keeps its own tint for its whole
// life, a little lighter or darker and warmer or cooler than the next, and
// the swarm can be told apart at a glance.
std::array<float, 3> paleTint(int32_t id);

} // namespace signs
