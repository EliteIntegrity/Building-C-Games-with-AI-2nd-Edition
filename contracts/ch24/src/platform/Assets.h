// The game's assets: its pictures, its sounds and its music, by their paths
// in the assets folder. On Windows they're files beside the program, there
// from the start. In a browser they arrive as the page fetches them, as
// docs/WEB.md says, so a part that reads one asks whether it's ready, does
// without it until it is, and looks again
#pragma once
#include <string>    // std::string, for an asset's path or a picture's name
#include <SDL3/SDL.h>

namespace platform
{

// Whether the asset with this path in the assets folder, as
// "music/upper/base.ogg", can be read now. On Windows, whether its file is
// there; in a browser, whether it has arrived
bool assetReady(const std::string& path);

// Asks for the asset with this path in the assets folder to be made ready
// soon, as for the music of a place the caver is nearing. On Windows every
// asset is ready already, so it does nothing
void wantAsset(const std::string& path);

// The picture with this name in the assets folder, without its extension,
// as "art/caver", decoded, or nullptr if it isn't ready or can't be read.
// The caller frees it with SDL_DestroySurface. On Windows it's read from
// its PNG file. In a browser it comes from the smaller copy the browser
// decoded, so the game needs no decoder of its own there
SDL_Surface* loadPicture(const std::string& name);

}
