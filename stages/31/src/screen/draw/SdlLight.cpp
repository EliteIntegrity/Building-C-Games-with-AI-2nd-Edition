// How the real canvas lights the screen by the lamp's Light, laying the
// lamplight that Lamplight.h works out over everything drawn before it
#include <SDL3/SDL.h>
#include "Lamplight.h"
#include "SdlCanvas.h"

namespace screen::draw
{

void SdlCanvas::lightScreen(int light)
{
    if (renderer_ == nullptr)
    {
        return;
    }

    // The mesh's corners are black, each as see-through as its point is
    // left lit, so drawing them blended darkens what's under them
    const LampMesh mesh = lampMesh(light);
    SDL_SetRenderDrawBlendMode(renderer_, SDL_BLENDMODE_BLEND);
    SDL_RenderGeometry(renderer_, nullptr, mesh.corners.data(),
                       static_cast<int>(mesh.corners.size()),
                       mesh.triangles.data(),
                       static_cast<int>(mesh.triangles.size()));
}

}
