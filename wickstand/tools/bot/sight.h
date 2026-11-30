// What the bot sees of a run: only what the screen shows a player, as plain
// data, so that the bot can never read the rules' state behind it.
//
// It holds the screen that's up; where the caver is and its health, as the
// HUD counts it; how far the lamp's light always reaches; how far the pick
// reaches, as its arc around the caver shows it; the creatures the screen
// shows, in the light or as eyes in the dark, with what a bat is seen
// doing, or where one whose eyes are shut in a blink was last seen; the
// sparks; and, while the cards are up, the three cards and the levels
// taken, which the cards show beneath them. The check of borders holds the
// bot to it: this header may include only base and the standard library,
// and the bot's rules only this header, flow's commands and base, but
// never base's random numbers, so the bot has no chance of its own.
#pragma once

#include <array>
#include <cstdint>
#include <vector>

#include "base/vec2.h"

// The screen that's up, as a player sees it.
enum class Screen : uint8_t {
    Title,   // the title, where any key lights the lamp
    Play,    // the run, with its lamp lit and the caver walking
    Cards,   // a new level's cards, waiting for one to be taken
    Paused,  // the pause screen
    End,     // the caver fallen, or the dark drawn back
};

// What a creature looks like: a Pale Crawler, an Elder, bigger and grayer,
// or a Drip Bat, with its wings.
enum class Shape : uint8_t {
    Pale,
    Elder,
    Bat,
};

// What a Drip Bat is seen doing.
enum class Wings : uint8_t {
    Flying,      // circling at the edge of the light, or flying to it
    Hanging,     // hanging still, eyes flaring, as a ring closes in on it
    Swooping,    // swooping, its wings swept back and a streak behind it
    Fluttering,  // fluttering low and slow after its swoop
};

// A creature the screen shows, in the lamp's light or as eyes in the dark.
struct Seen {
    // Which creature it is, as a person follows one by eye from one screen
    // to the next, so that two screens' sightings of it are known for one.
    int32_t id = 0;
    Shape shape = Shape::Pale;
    Vec2 at;                      // where its middle is
    float size = 0.0f;            // from its middle to its edge, as drawn
    Wings wings = Wings::Flying;  // a bat's: what it's doing
    Vec2 way;            // a swooping bat's: the way its streak points
    float ring = 0.0f;   // a hanging bat's: how much of its ring is left to
                         // close, from 1 as it begins to hang to 0 as it
                         // swoops

    // Says whether two creatures look the same.
    bool operator==(const Seen&) const = default;
};

// A spark the screen shows, glowing on the floor or flying in.
struct SeenSpark {
    Vec2 at;           // where it is
    bool big = false;  // whether it's an elder's big spark

    // Says whether two sparks look the same.
    bool operator==(const SeenSpark&) const = default;
};

// The upgrades a card can name, in the order of the design's table, with
// Field Dressing last, as the rules' own list has them.
enum class Card : uint8_t {
    quick_hands,
    heavy_pick,
    bright_lamp,
    wide_swing,
    long_haft,
    light_boots,
    stout_heart,
    lodestone,
    hot_wick,
    backswing,
    second_wind,
    field_dressing,
};

// How many upgrades a card can name, Field Dressing among them.
inline constexpr int32_t kCardNames = 12;

// What the screen shows a player, which is all the bot sees. Places are in
// the view's pixels, from the middle of the chamber, where the caver starts.
struct Sight {
    Screen screen = Screen::Title;
    Vec2 caver;               // where the caver's middle is
    float caverSize = 0.0f;   // from its middle to its edge, as drawn
    int32_t health = 0;       // its health, as the HUD counts it
    int32_t mostHealth = 0;   // the most it can have, as the HUD counts it
    float light = 0.0f;       // how far the lamp's light always reaches,
                              // its flicker at its least
    // How far the pick reaches from the caver's middle, to a creature's
    // edge, as its arc shows it while the run is up, and 0 on the title
    // and at the run's end, where no arc is drawn.
    float reach = 0.0f;
    std::vector<Seen> creatures;    // those the screen shows
    std::vector<SeenSpark> sparks;  // those the screen shows
    // The cards, from the left to the right, while they're up.
    std::array<Card, 3> cards{};
    // The levels taken of each upgrade, by its place in Card, which the
    // cards show beneath them while they're up, and are 0 otherwise.
    std::array<int32_t, kCardNames> taken{};

    // Says whether two screens show the same.
    bool operator==(const Sight&) const = default;
};
