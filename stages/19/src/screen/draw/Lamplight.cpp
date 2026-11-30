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

// How dark the whole screen gets in the Dark, wherever the lamp reaches
constexpr float DARK_DIMMING = 0.32f;

// How far out from the middle the lamp reaches before the dark begins, as a
// share of the way to the middle of an edge, at the most Light, and how
// much nearer the middle it comes in the Dark. The corners are about 1.41
// out, so at the most Light the dark begins past them
constexpr float FULL_REACH = 1.5f;
constexpr float REACH_LOST = 0.95f;

// How far the dark takes, past where it begins, to deepen fully
constexpr float SOFTNESS = 0.55f;

// How deep the dark at the edges is: some at the brightest it reaches, and
// more as the Light falls
constexpr float EDGE_DEPTH = 0.25f;
constexpr float EDGE_DEPTH_LOST = 0.7f;

// How many squares the mesh's grid has across the screen, and down it,
// each 40 game units on a side
constexpr int ACROSS = 32;
constexpr int DOWN = 18;

}

float darkness(float x, float y, int light)
{
    // How far the Light has fallen, from 0 at the brightest to 1 in the Dark
    const int kept = std::clamp(light, DARKEST, BRIGHTEST);
    const float fallen = static_cast<float>(BRIGHTEST - kept) /
                         static_cast<float>(BRIGHTEST - DARKEST);

    // How far out the point is: 0 in the middle, 1 at the middle of an edge
    const float halfWidth = static_cast<float>(SCREEN_WIDTH) / 2.0f;
    const float halfHeight = static_cast<float>(SCREEN_HEIGHT) / 2.0f;
    const float across = (x - halfWidth) / halfWidth;
    const float down = (y - halfHeight) / halfHeight;
    const float out = std::sqrt(across * across + down * down);

    // The dark at the edges begins nearer the middle as the Light falls,
    // deepens smoothly past there, and is deeper at a lower Light
    const float reach = FULL_REACH - REACH_LOST * fallen;
    const float past = std::clamp((out - reach) / SOFTNESS, 0.0f, 1.0f);
    const float smooth = past * past * (3.0f - 2.0f * past);
    const float edge = smooth * (EDGE_DEPTH + EDGE_DEPTH_LOST * fallen);

    // The whole screen dims as well, and the two darken it together, as one
    // shade over another would
    const float dimming = DARK_DIMMING * fallen;
    return 1.0f - (1.0f - dimming) * (1.0f - edge);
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
