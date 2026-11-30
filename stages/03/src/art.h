#pragma once

#include "battle.h"
#include "canvas.h"

#include <vector>

// The width of a card at its normal size.
inline constexpr float cardWidth = 150.0f;

// The height of a card at its normal size.
inline constexpr float cardHeight = 210.0f;

// The height of the cave floor where the fighters stand.
inline constexpr float groundY = 452.0f;

// A spike of rock hanging from the roof or standing on the floor.
struct Spike {
    float x;
    float width;
    float length;
    float lean;
};

// A soft patch of lighter or darker rock on the back wall.
struct WallPatch {
    float x;
    float y;
    float rx;
    float ry;
    float tone;
};

// A stone lying on the cave floor.
struct Stone {
    float x;
    float y;
    float rx;
    float ry;
};

// The fixed rock shapes of the cave.
struct Cave {
    std::vector<Spike> stalactites;
    std::vector<Spike> stalagmites;
    std::vector<WallPatch> patches;
    std::vector<Stone> stones;
    std::vector<float> floor;
    std::vector<float> leftWall;
    std::vector<float> rightWall;
};

// Builds the cave's rock shapes from a seed, so it looks the same each time.
Cave makeCave(unsigned seed);

// Draws the back wall of the cave.
void drawCaveWall(Canvas& c, const Cave& cave);

// Draws the rocks in front of the wall, with edges lit by the lamp.
void drawCaveRocks(Canvas& c, const Cave& cave, SDL_FPoint lamp,
                   float light);

// How the caver stands in one frame.
struct CaverPose {
    float x;
    float y;
    float time;
    float swing;
    float hurt;
};

// Draws the caver as a dark figure with a pick and a helmet lamp.
void drawCaver(Canvas& c, const CaverPose& pose);

// Returns where the caver's helmet lamp shines from.
SDL_FPoint lampSpot(const CaverPose& pose);

// How the Pale Crawler looks in one frame; most values run from 0 to 1.
struct CrawlerPose {
    float x;
    float y;
    float time;
    float lunge;
    float hunker;
    float guard;
    float flash;
    float flinch;
    float death;
    float light;
    float jaw;
};

// Draws the Pale Crawler: a pale, eyeless, many-legged cave creature.
void drawCrawler(Canvas& c, const CrawlerPose& pose);

// Returns the point between the Crawler's jaws.
SDL_FPoint crawlerHead(const CrawlerPose& pose);

// How a Drip Bat looks in one frame; most values run from 0 to 1.
struct BatPose {
    float x;
    float y;
    float time;
    float tilt;
    float flash;
    float death;
    float light;
    float anger;
    bool fangs;
};

// Draws a Drip Bat: a wet cave bat on leathery wings, whose eyes catch the
// lamplight even in the dark.
void drawBat(Canvas& c, const BatPose& pose);

// How The Unlit looks in one frame; most values run from 0 to 1, and grab
// is where its reaching hand is headed.
struct UnlitPose {
    float x;
    float y;
    float time;
    float reach;
    float clench;
    float flash;
    float flinch;
    float death;
    float light;
    SDL_FPoint grab;
};

// Draws The Unlit: a hunched shape of darkness with smoke for hair, two
// cold eyes in an empty face, and one long arm that reaches across the cave.
void drawUnlit(Canvas& c, const UnlitPose& pose);

// Returns the middle of The Unlit's face.
SDL_FPoint unlitFace(const UnlitPose& pose);

// Draws a soft cone of light from a point, angles in radians.
void drawBeam(Canvas& c, SDL_FPoint from, float angle, float spread,
              float length, Color color);

// Draws the face of a card centered on the canvas origin; time makes the
// flame on Trim the Wick flicker.
void drawCardFace(Canvas& c, CardKind kind, bool affordable, float time);

// Draws the back of a card centered on the canvas origin.
void drawCardBack(Canvas& c);

// Draws a pair of fangs, the sign for a bite.
void drawFangs(Canvas& c, float x, float y, float size, Color color);

// Draws three claw marks, the sign for a swoop or a grasp.
void drawClaws(Canvas& c, float x, float y, float size, Color color);

// Draws a flame struck through, the sign for a lamp put out.
void drawSnuffed(Canvas& c, float x, float y, float size, float time);

// Draws a shield, the sign for Guard.
void drawShield(Canvas& c, float x, float y, float size, Color top,
                Color bottom);

// Draws a flickering flame standing on the point (x, y), the sign for Light.
void drawFlame(Canvas& c, float x, float y, float size, float time);

// Draws a flat ring spreading on the floor where a drop landed.
void drawRipple(Canvas& c, float x, float y, float radius, Color color);
