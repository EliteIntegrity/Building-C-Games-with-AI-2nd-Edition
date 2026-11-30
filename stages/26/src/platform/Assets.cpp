// The assets on Windows, as Assets.h says: every one is ready, asking for
// one does nothing, and a picture is read from its PNG.
#include "Assets.h"
#include <SDL3/SDL.h>

// From Chapter 24: Windows' side of the assets. Every file the game opens is
// on the computer already, so each is ready, even one that isn't there,
// which opening it finds missing, as it always has. The browser's side is
// the web's, as docs/WEB.md says, in its build, in place of these

namespace platform
{

// On Windows, every asset is ready
bool assetReady(const std::string&)
{
    return true;
}

// On Windows there's nothing to ask for, since every asset is ready
void wantAsset(const std::string&)
{
}

// On Windows, the picture is read from its PNG, at the PNG's size, or none
// for a file that isn't there, or isn't a PNG
SDL_Surface* loadPicture(const std::string& name)
{
    const std::string path = name + ".png";
    return SDL_LoadPNG(path.c_str());
}

}
