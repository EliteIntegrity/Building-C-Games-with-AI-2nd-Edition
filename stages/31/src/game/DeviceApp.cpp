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
    // From Chapter 30, however the window was switched
    if (event.type == SDL_EVENT_WINDOW_ENTER_FULLSCREEN ||
        event.type == SDL_EVENT_WINDOW_LEAVE_FULLSCREEN)
    {
        switchedFullScreen(event.type == SDL_EVENT_WINDOW_ENTER_FULLSCREEN);
        return true;
    }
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
    screen::Pressable* was = leaves ? shown() : nullptr;
    const bool goesOn = handleShown(event);
    if (leaves)
    {
        screen::Pressable* now = shown();
        for (screen::Pressable* screen : {was, now})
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
    screen::Pressable* screen = shown();
    if (upright && !upright_ && screen != nullptr)
    {
        screen->leave();
    }
    upright_ = upright;
}

void DeviceApp::cancelPress()
{
    screen::Pressable* screen = upright_ ? nullptr : shown();
    if (screen != nullptr)
    {
        screen->cancelPress();
        screen->leave();
    }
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

platform::Shows DeviceApp::shows() const
{
    return upright_ ? platform::Shows::Other : shownShows();
}

platform::Shows DeviceApp::shownShows() const
{
    return platform::Shows::Other;
}

void DeviceApp::switchedFullScreen(bool)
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
