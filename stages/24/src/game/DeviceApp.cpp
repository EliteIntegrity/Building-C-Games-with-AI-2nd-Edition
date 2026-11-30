// How the game's apps do what the device needs, for every screen alike, as
// DeviceApp.h says.
#include "DeviceApp.h"
#include <utility>   // std::move, for the fonts and the folder
#include "platform/Browser.h"
#include "platform/Pointer.h"
#include "platform/Window.h"

namespace game
{

DeviceApp::DeviceApp(screen::draw::Fonts fonts, std::string pictureFolder)
    : CanvasApp(std::move(fonts), std::move(pictureFolder)),
      browser_(platform::inBrowser()),
      device_(browser_ ? screen::BROWSER_DEVICE : screen::WINDOWS_DEVICE)
{
}

bool DeviceApp::handle(const SDL_Event& event)
{
    if (device_.fullScreenKey && event.type == SDL_EVENT_KEY_DOWN &&
        event.key.key == SDLK_F11)
    {
        if (!event.key.repeat)
        {
            platform::switchFullScreen(event);
        }
        return true;
    }
    if (upright_)
    {
        return true;
    }

    // The pointer leaves the screen it was on, after a finger's release,
    // and the one that shows after it, if that's another
    const bool leaves = platform::pointerLeaves(event);
    screen::Pointed* was = leaves ? shown() : nullptr;
    const bool goesOn = handleShown(event);
    if (leaves)
    {
        screen::Pointed* now = shown();
        for (screen::Pointed* screen : {was, now})
        {
            if (screen != nullptr)
            {
                screen->leave();
            }
        }
    }
    return goesOn;
}

void DeviceApp::resize(int width, int height)
{
    const bool upright = screen::showsUprightNote(device_, width, height);
    screen::Pointed* screen = shown();
    if (upright && !upright_ && screen != nullptr)
    {
        screen->leave();
    }
    upright_ = upright;
}

const screen::Device& DeviceApp::device() const
{
    return device_;
}

bool DeviceApp::inBrowser() const
{
    return browser_;
}

void DeviceApp::carryOn()
{
}

void DeviceApp::drawFrame(screen::draw::Canvas& canvas)
{
    if (upright_)
    {
        screen::drawUprightNote(canvas);
    }
    else
    {
        drawShown(canvas);
    }
    carryOn();
}

}
