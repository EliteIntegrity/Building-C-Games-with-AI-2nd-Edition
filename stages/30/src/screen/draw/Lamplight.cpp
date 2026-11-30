// How dark the lamplight leaves each point of the screen, and the mesh that
// lays it over the screen, as Lamplight.h says
#include "Lamplight.h"
#include <algorithm>   // std::clamp, for the Light and the dark's edge
#include <cmath>       // std::sqrt, for how far out a point is
#include "Canvas.h"

namespace screen::draw
{

namespace
{

// How the lamp lights the screen at a Light: how dark the whole screen
// gets, wherever the lamp reaches; how far out from the middle the lamp
// reaches before the dark begins, as a share of the way to the middle of an
// edge, the corners being about 1.41 out; and how deep the dark at the
// edges gets, past there
struct Lit
{
    float dimming = 0.0f;
    float reach = 0.0f;
    float depth = 0.0f;
};

// How the lamp lights the screen at a Light in the Bright, from 4 up, as
// it always has: as the Light falls from the most, the whole screen dims,
// by DARK_DIMMING at a Light of 0, the lamp's reach shrinks from FULL_REACH,
// by REACH_LOST at 0, and the dark at the edges deepens from EDGE_DEPTH, by
// EDGE_DEPTH_LOST at 0, each in step with how far the Light has fallen
constexpr float DARK_DIMMING = 0.32f;
constexpr float FULL_REACH = 1.5f;
constexpr float REACH_LOST = 0.95f;
constexpr float EDGE_DEPTH = 0.25f;
constexpr float EDGE_DEPTH_LOST = 0.7f;

// The lamplight in the Bright at this Light, as above
constexpr Lit gentle(int light)
{
    const float fallen = static_cast<float>(BRIGHTEST - light) /
                         static_cast<float>(BRIGHTEST - DARKEST);
    return {DARK_DIMMING * fallen, FULL_REACH - REACH_LOST * fallen,
            EDGE_DEPTH + EDGE_DEPTH_LOST * fallen};
}

// From the look survey's Job 4, how the lamp lights the screen at each
// Light, from 0 up, so the design's bands read at a glance, as the first
// build's do: the Bright, from 4 up, as it always has, gently darker as the
// Light falls; the Dim, from 1 to 3, a step darker all over, the middle
// too, near the first build's, with 40% of its light left at 2, and the
// dark at the edges closer in; and the Dark, at 0, darker again, with 28%
// left in the middle, which still shows, dimly, behind the creatures
constexpr Lit LIT[] = {
    {0.72f, 0.70f, 0.90f},   // 0, the Dark
    {0.66f, 0.74f, 0.85f},   // 1, the Dim
    {0.60f, 0.78f, 0.80f},
    {0.52f, 0.82f, 0.75f},
    gentle(4),               // the Bright
    gentle(5),
    gentle(6),
    gentle(7),
    gentle(8),
    gentle(9),
    gentle(10),
};
static_assert(sizeof(LIT) / sizeof(LIT[0]) == BRIGHTEST - DARKEST + 1);

// How far the dark takes, past where it begins, to deepen fully
constexpr float SOFTNESS = 0.55f;

// How many squares the mesh's grid has across the screen, and down it,
// each 40 game units on a side
constexpr int ACROSS = 32;
constexpr int DOWN = 18;

}

float darkness(float x, float y, int light)
{
    const Lit& lit = LIT[std::clamp(light, DARKEST, BRIGHTEST) - DARKEST];

    // How far out the point is: 0 in the middle, 1 at the middle of an edge
    const float halfWidth = static_cast<float>(SCREEN_WIDTH) / 2.0f;
    const float halfHeight = static_cast<float>(SCREEN_HEIGHT) / 2.0f;
    const float across = (x - halfWidth) / halfWidth;
    const float down = (y - halfHeight) / halfHeight;
    const float out = std::sqrt(across * across + down * down);

    // The dark at the edges begins where the lamp's reach ends, and
    // deepens smoothly past there
    const float past = std::clamp((out - lit.reach) / SOFTNESS, 0.0f, 1.0f);
    const float smooth = past * past * (3.0f - 2.0f * past);
    const float edge = smooth * lit.depth;

    // The whole screen dims as well, and the two darken it together, as one
    // shade over another would
    return 1.0f - (1.0f - lit.dimming) * (1.0f - edge);
}

LampMesh lampMesh(int light)
{
    LampMesh mesh;
    const float step = static_cast<float>(SCREEN_WIDTH) / ACROSS;
    for (int row = 0; row <= DOWN; ++row)
    {
        for (int column = 0; column <= ACROSS; ++column)
        {
            const float x = static_cast<float>(column) * step;
            const float y = static_cast<float>(row) * step;
            SDL_Vertex corner{};
            corner.position = SDL_FPoint{x, y};
            corner.color = SDL_FColor{0.0f, 0.0f, 0.0f,
                                      darkness(x, y, light)};
            mesh.corners.push_back(corner);
        }
    }

    // Each square's two triangles: its top left, top right and bottom left
    // corners, and its top right, bottom right and bottom left
    const int perRow = ACROSS + 1;
    for (int row = 0; row < DOWN; ++row)
    {
        for (int column = 0; column < ACROSS; ++column)
        {
            const int topLeft = row * perRow + column;
            const int bottomLeft = topLeft + perRow;
            mesh.triangles.insert(mesh.triangles.end(),
                                  {topLeft, topLeft + 1, bottomLeft,
                                   topLeft + 1, bottomLeft + 1, bottomLeft});
        }
    }
    return mesh;
}

}
