// The palette every screen draws with: one color for each meaning, the same
// on every screen.
#pragma once
#include "rules/Enemy.h"
#include "rules/Status.h"
#include "screen/draw/Canvas.h"

namespace screen
{

// The palette every screen draws with, the card table's, the run's and the
// debug screens': one color for each meaning, so a number, an icon and a
// word that mean the same thing are always the same color, on every
// screen, and red never means anything but damage, or the health it takes.
// They're drawn over a dark cave, by lamplight, so every color is warm or
// bright enough to read on it

// The cave behind the table and the run's screens, which the lamp lights
constexpr draw::Color CAVE = {46, 38, 30};

// From Chapter 23: black, as the bars at the window's edges are, behind
// the note to turn a phone sideways
constexpr draw::Color BLACK = {0, 0, 0};

// Text, and text that matters less or can't be used now
constexpr draw::Color TEXT = {232, 222, 200};
constexpr draw::Color DIM = {140, 132, 120};

// The panels the numbers are drawn on, a little see-through, and their
// edges
constexpr draw::Color PANEL = {24, 22, 26, 228};
constexpr draw::Color PANEL_EDGE = {96, 84, 66};

// A card's or a button's leather face, lighter while it's picked up or
// pressed, and its brass edge, bright when it can be used now and dull when
// it can't. Brass is also the color of the cards a run gains, mends and
// leaves behind
constexpr draw::Color LEATHER = {86, 60, 40};
constexpr draw::Color LEATHER_LIFTED = {118, 84, 56};
constexpr draw::Color BRASS = {214, 176, 102};
constexpr draw::Color BRASS_DULL = {112, 94, 68};

// From playtest 4, the rest of a button's looks, as Buttons.h draws them:
// the upper part of its leather, where the lamp catches it, and lit, as
// it's pointed at; the line of shine along its top, and brass made bright
// by the lamp; its leather pushed in, and spent, when it can't be used;
// and the shadow a raised button casts
constexpr draw::Color LEATHER_UPPER = {100, 71, 48};
constexpr draw::Color LEATHER_LIT = {140, 102, 66};
constexpr draw::Color LEATHER_SHINE = {170, 132, 88};
constexpr draw::Color BRASS_BRIGHT = {246, 214, 140};
constexpr draw::Color LEATHER_DARK = {58, 40, 27};
constexpr draw::Color LEATHER_SPENT = {44, 38, 34, 236};
constexpr draw::Color SHADOW = {0, 0, 0, 120};

// What the veil over the table is, while a pile is looked through
constexpr draw::Color VEIL = {0, 0, 0, 200};

// The meanings of the numbers. Health itself isn't one of them, but from
// the look survey's Job 6 its bar is red, as the first build's is, a deep
// red, darker than damage's, so its numbers read on it in the text's color
constexpr draw::Color HEALTH = {160, 44, 38};
constexpr draw::Color HEALTH_LOST = {48, 42, 38};
constexpr draw::Color DAMAGE = {232, 88, 66};
constexpr draw::Color HEALING = {118, 196, 98};
constexpr draw::Color GUARD = {100, 154, 226};
constexpr draw::Color STAMINA = {240, 178, 58};
constexpr draw::Color LIGHT = {250, 218, 128};
constexpr draw::Color SILVER = {200, 204, 212};

// A find, which a run gains and a fight wakes: a teal of its own, apart
// from Guard's blue
constexpr draw::Color FIND = {104, 198, 190};

// The kinds of intention: an attack is damage's red and a Guard move
// Guard's blue, since that's what they bring, and a trick has a lime of its
// own. What the Dark hides is dim
constexpr draw::Color TRICK = {176, 214, 74};
constexpr draw::Color HIDDEN = {128, 122, 136};

// The statuses, each its own
constexpr draw::Color MIGHT = {236, 124, 48};
constexpr draw::Color FOOTING = {186, 148, 96};
constexpr draw::Color BLEED = {196, 44, 82};
constexpr draw::Color SHAKEN = {172, 132, 214};
constexpr draw::Color EXPOSED = {236, 146, 178};

// The color of a status
constexpr draw::Color colorOf(rules::Status status)
{
    switch (status)
    {
    case rules::Status::Might:
        return MIGHT;
    case rules::Status::Footing:
        return FOOTING;
    case rules::Status::Bleed:
        return BLEED;
    case rules::Status::Shaken:
        return SHAKEN;
    case rules::Status::Exposed:
        return EXPOSED;
    }
    return TEXT;
}

// The color of a kind of intention
constexpr draw::Color colorOf(rules::MoveKind kind)
{
    switch (kind)
    {
    case rules::MoveKind::Attack:
        return DAMAGE;
    case rules::MoveKind::Guard:
        return GUARD;
    case rules::MoveKind::Trick:
        return TRICK;
    }
    return TEXT;
}

// The color with its alpha scaled to this many thousandths of what it is,
// for what fades in or out
constexpr draw::Color faded(draw::Color color, int thousandths)
{
    const int kept = thousandths < 0 ? 0 : (thousandths > 1000 ? 1000
                                                                : thousandths);
    color.a = static_cast<std::uint8_t>(color.a * kept / 1000);
    return color;
}

}
