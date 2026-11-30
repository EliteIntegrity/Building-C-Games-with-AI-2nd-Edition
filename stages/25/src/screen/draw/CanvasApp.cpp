// How a CanvasApp hands the real canvas each frame's renderer, as
// CanvasApp.h says.
#include "CanvasApp.h"
#include <utility>   // std::move, for the fonts and the folder

namespace screen::draw
{

CanvasApp::CanvasApp(Fonts fonts, std::string pictureFolder)
    : canvas_(std::move(fonts), std::move(pictureFolder))
{
}

void CanvasApp::draw(SDL_Renderer* renderer)
{
    // The platform hands over the same renderer every frame, and the canvas
    // keeps what it made with it until it's given another
    canvas_.attach(renderer);
    canvas_.startFrame();
    drawFrame(canvas_);
}

const Canvas& CanvasApp::canvas() const
{
    return canvas_;
}

}
