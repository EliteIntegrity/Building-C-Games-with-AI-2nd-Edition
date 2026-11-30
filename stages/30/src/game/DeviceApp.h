// The game's apps on the device they run on, from Chapter 23: what
// docs/PLATFORM.md says the device changes, done once for every screen.
#pragma once
#include <string>    // std::string, for the pictures' folder
#include <SDL3/SDL.h>
#include "platform/App.h"
#include "screen/Device.h"
#include "screen/Pressable.h"
#include "screen/draw/Canvas.h"
#include "screen/draw/CanvasApp.h"
#include "screen/draw/Fonts.h"

namespace game
{

// From Chapter 23: an app of the game's, on the device it runs on. As it
// starts, it asks platform::inBrowser(), once, which device that is, for
// the Device it hands the screens, screen::BROWSER_DEVICE or
// screen::WINDOWS_DEVICE, and for the saves it makes. Then it does what
// the device needs for every screen alike: F11 switches full screen, on a
// device with a key for it; the screen that shows is told when the pointer
// leaves, as the mouse leaves the window, or a finger lifts, after its
// release, and from Part 4's review, when a finger's touch is called off,
// that its press is; and on a device with the upright note, while the
// window is taller than it's wide, it draws only the note, in place of
// every screen, and the screens get no event and no frame until it's wide
// again, the one that showed being told that the pointer has left as the
// note appears. From Chapter 30, it says when the window goes full screen,
// or leaves it, with switchedFullScreen()
class DeviceApp : public screen::draw::CanvasApp
{
public:
    // Draws with these fonts, which must be open, and finds its pictures in
    // this folder, as CanvasApp does, on the device inBrowser() says
    DeviceApp(screen::draw::Fonts fonts, std::string pictureFolder);

    // Switches full screen at F11 where the device has a key for it, and
    // otherwise, unless the note shows, hands the event to the screen that
    // shows, with handleShown(), telling it when the pointer has left.
    // Returns false to close the game, as handleShown() does
    bool handle(const SDL_Event& event) final;

    // Shows only the note while the window is this shape, as
    // showsUprightNote() says, and the screen that showed is told that the
    // pointer has left as it appears
    void resize(int width, int height) final;

    // From Part 4's review: calls off the press under way on the screen
    // that shows, as Pressable says, and tells it that the pointer has
    // left, as when a finger lifts. While the note shows, the screens get
    // nothing, as docs/PLATFORM.md says, and a press left under way there
    // is ended by the next, which starts afresh
    void cancelPress() final;

    // From Part 4's review: what the last frame showed: nothing the page
    // waits for while the note shows, and otherwise what shownShows() says
    platform::Shows shows() const final;

protected:
    // The device the game runs on, which the screens are handed
    const screen::Device& device() const;

    // Whether the game runs in a browser, as inBrowser() said as it
    // started, so it makes only the saves a browser keeps
    bool inBrowser() const;

    // Handles an event on the screen that shows now. Returns false to
    // close the game
    virtual bool handleShown(const SDL_Event& event) = 0;

    // The screen that shows now, to tell it the pointer has left, or from
    // Part 4's review that its press was called off, or nullptr if there's
    // none
    virtual screen::Pressable* shown() = 0;

    // Draws the screen that shows now
    virtual void drawShown(screen::draw::Canvas& canvas) = 0;

    // Whatever goes on every frame, with the note or a screen showing, such
    // as the music: by default, nothing
    virtual void carryOn();

    // From Part 4's review: what the screen that shows now shows, as
    // platform::Shows names it: by default, something other than the title
    virtual platform::Shows shownShows() const;

    // From Chapter 30: the window has gone full screen, or left it, by F11,
    // a button or the browser's own keys, whether the note shows or not:
    // by default, nothing
    virtual void switchedFullScreen(bool full);

private:
    // Draws the note, while the window is upright, or the screen that shows
    void drawFrame(screen::draw::Canvas& canvas) final;

    bool browser_ = false;
    screen::Device device_;
    bool upright_ = false;   // whether only the note shows now
};

}
