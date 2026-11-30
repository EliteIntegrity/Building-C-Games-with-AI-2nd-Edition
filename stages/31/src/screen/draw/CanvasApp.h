// An app that draws every frame through the real canvas, so the game's
// apps never draw with SDL themselves.
#pragma once
#include <string>    // std::string, for the pictures' folder
#include <SDL3/SDL.h>
#include "Canvas.h"
#include "Fonts.h"
#include "SdlCanvas.h"
#include "platform/App.h"

namespace screen::draw
{

// An app that draws every frame through the real canvas, so that the game's
// apps never draw with SDL themselves: the platform hands it its renderer
// each frame, and it hands the canvas to drawFrame(), which an app defines
// to draw its screens on it
class CanvasApp : public platform::App
{
public:
    // Draws with these fonts, which must be open, and finds its pictures in
    // this folder, as SdlCanvas does
    CanvasApp(Fonts fonts, std::string pictureFolder);

    // Starts a frame on the real canvas, the first time with this renderer,
    // and draws it with drawFrame()
    void draw(SDL_Renderer* renderer) final;

protected:
    // The real canvas, for an app's screens to measure and wrap text with at
    // any time, even before the first frame
    const Canvas& canvas() const;

    // Draws the next frame on the canvas, onto a screen that's been cleared
    virtual void drawFrame(Canvas& canvas) = 0;

private:
    SdlCanvas canvas_;
};

}
