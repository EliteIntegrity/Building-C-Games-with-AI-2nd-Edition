// The lamplight: how dark it leaves each point of the screen at each
// Light, and the mesh the real canvas lays over the screen.
#pragma once
#include <vector>    // std::vector, for the mesh's corners and triangles
#include <SDL3/SDL.h>

namespace screen::draw
{

// The lamplight, which the real canvas's lightScreen() lays over everything
// drawn before it: black, as see-through as the lamp leaves each point lit.
// The lower the Light, the darker the whole screen, and the further in from
// the edges the dark closes, so at 10 it leaves the screen as it was, and
// at 0 only the middle shows, dimly. No Light leaves any point lighter than
// a higher one does

// The most Light, which leaves the screen as it was, and the least
constexpr int BRIGHTEST = 10;
constexpr int DARKEST = 0;

// How dark the lamplight makes this point of the screen, in game units, at
// this Light: from 0, which leaves it as it was, to 1, which makes it black.
// A Light below DARKEST is taken as DARKEST, and one above BRIGHTEST as
// BRIGHTEST
float darkness(float x, float y, int light);

// The lamplight over the whole screen, as triangles for SDL_RenderGeometry:
// a grid of corners over the screen, each black and as dark as darkness()
// says, two triangles to a square of the grid
struct LampMesh
{
    std::vector<SDL_Vertex> corners;
    std::vector<int> triangles;   // three places among the corners each
};

// The lamplight at this Light, as a mesh
LampMesh lampMesh(int light);

}
