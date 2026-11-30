// The assets, from Chapter 24: the one way the rest of the game reaches its
// pictures, sounds and music, whether they've arrived, and asking for them.
// A shared header, as docs/WEB.md says.
#pragma once
#include <string>   // std::string, for an asset's path and a picture's name

// SDL's surface, which a picture is decoded into. Only its name is needed
// here, so the header holds nothing from SDL, and the tests may include it
struct SDL_Surface;

namespace platform
{

// From Chapter 24: the game's assets are the files of its pictures, sounds
// and music, in the assets folder, and this is the only way the drawing
// layer and the sound reach them, as docs/WEB.md says. An asset's path is
// its file's path as the game opens it: the folder it was given, such as
// the assets folder or the pictures' folder in it, a slash, and the file's
// path inside that, such as <assets>/music/title/base.ogg. A picture's
// asset is its PNG's path, <pictures>/cards/brace.png, wherever its copy
// for the browser is, and in whatever form. On Windows every asset is
// ready, and a picture is read from its PNG. In a browser, an asset is
// ready once it has arrived, and a picture comes from the smaller copy of
// it that the browser decoded itself, so the game needs no decoder of its
// own. All three are asked on the main thread, and answer at once

// Whether the asset at this path is ready to open: always on Windows, and
// in a browser, once it has arrived. A file that's ready may still be
// missing, or not what it should be, which opening it finds out
bool assetReady(const std::string& path);

// Asks for the asset at this path, so that it comes as soon as it can, and
// is ready when it's needed. On Windows, where every asset is ready, it
// does nothing; in a browser, it starts the asset's download, if it isn't
// there or on its way. Asking again, or for one that's ready, changes
// nothing
void wantAsset(const std::string& path);

// The picture with this name decoded: its name the path of its file
// without ".png", as the canvas makes it from its pictures' folder and a
// picture's name, such as <pictures>/enemies/pale_crawler. On Windows,
// read from its PNG, at the PNG's size; in a browser, from its copy, which
// the browser decoded, at the copy's size, and the same shape. Its pixels
// may be in any of SDL's formats, which the caller converts as it needs,
// and the caller frees it, with SDL_DestroySurface(). Gives nullptr if the
// picture isn't ready, having asked for it, as wantAsset() does, or if it
// can't be read, as when it isn't there, or isn't a picture
SDL_Surface* loadPicture(const std::string& name);

}
