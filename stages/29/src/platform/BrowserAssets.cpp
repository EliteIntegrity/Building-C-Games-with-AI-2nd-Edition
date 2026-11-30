// The assets in the browser's build, from Chapter 24, as Assets.h says: an
// asset is ready once the page has fetched it, and a picture comes from its
// copy, which the browser decoded.
#include "Assets.h"
#include <SDL3/SDL.h>
#include <emscripten.h>

// The page's own script, Module.wickdown, made from Page.html, keeps the
// assets: it knows each one's file in the page's folder, which
// docs/WEB.md says, by the path the game opens it at; fetches it when it's
// asked for, from the title's first frame on; writes a sound's or the
// music's file where the game opens it, in the page's own files; and keeps
// a picture's copy as it came, having the browser decode it when the
// canvas asks for it, and keeping the decoded pixels only until the canvas
// takes them, since the canvas keeps what it draws. A path the page has no
// file for is ready at once, as on Windows, and opening it finds it missing.
// From Chapter 25, only the page is given this side: the programs of the
// browser's build that run in Node, which has no page, and reach the
// assets, the tests, are given Windows' side, Assets.cpp, as "The Pictures
// in Node" in docs/SAME.md says, and the runner reaches none

// The helper these functions use from Emscripten's JavaScript
EM_JS_DEPS(wickdownAssets, "$UTF8ToString");

// Whether the asset at this path is ready to open
EM_JS(int, readyInPage, (const char* path), {
    return !Module.wickdown || Module.wickdown.ready(UTF8ToString(path)) ? 1
                                                                         : 0;
});

// Asks the page for the asset at this path
EM_JS(void, wantedFromPage, (const char* path), {
    if (Module.wickdown)
    {
        Module.wickdown.want(UTF8ToString(path));
    }
});

// Whether the picture with this name is decoded and waiting, giving its
// width and height if it is, and asking for it if it isn't
EM_JS(int, decodedInPage, (const char* name, int* width, int* height), {
    var size = Module.wickdown ? Module.wickdown.decoded(UTF8ToString(name))
                               : null;
    if (!size)
    {
        return 0;
    }
    HEAP32[width >> 2] = size[0];
    HEAP32[height >> 2] = size[1];
    return 1;
});

// Copies the decoded picture with this name into these pixels, a row of
// this many bytes at a time, as four bytes for each, red, green, blue and
// alpha, and the page lets go of its own
EM_JS(void, takenFromPage, (const char* name, unsigned char* pixels,
                            int pitch), {
    var picture = Module.wickdown.take(UTF8ToString(name));
    var row = picture.width * 4;
    for (var y = 0; y < picture.height; ++y)
    {
        HEAPU8.set(picture.rgba.subarray(y * row, (y + 1) * row),
                   pixels + y * pitch);
    }
});

namespace platform
{

bool assetReady(const std::string& path)
{
    return readyInPage(path.c_str()) != 0;
}

void wantAsset(const std::string& path)
{
    wantedFromPage(path.c_str());
}

SDL_Surface* loadPicture(const std::string& name)
{
    int width = 0;
    int height = 0;
    if (!decodedInPage(name.c_str(), &width, &height))
    {
        return nullptr;
    }
    SDL_Surface* picture =
        SDL_CreateSurface(width, height, SDL_PIXELFORMAT_RGBA32);
    if (picture == nullptr)
    {
        SDL_Log("Couldn't make a picture for %s: %s", name.c_str(),
                SDL_GetError());
        return nullptr;
    }
    takenFromPage(name.c_str(), static_cast<unsigned char*>(picture->pixels),
                  picture->pitch);
    return picture;
}

}
