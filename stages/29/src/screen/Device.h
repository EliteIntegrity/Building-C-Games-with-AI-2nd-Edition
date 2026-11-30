// What the screens learn of the device the game runs on, from Chapter 23,
// with the pointer, which every screen shares, and the note to turn a phone
// sideways, or widen the window. A shared header, as docs/PLATFORM.md says.
#pragma once
#include "screen/draw/Canvas.h"

namespace screen
{

// From Chapter 23: what the device the game runs on allows, which is all a
// screen learns of it, so no screen asks which computer it's on, and a test
// can hand a screen any device. Each field is as it is on Windows unless
// the browser changes it, so a Device made with none set is Windows', and
// each field changes only what its own words say
struct Device
{
    // Whether the game can quit, so Escape on the title closes it, as a
    // program on Windows can. A page in a browser can't, so there Escape on
    // the title asks nothing
    bool canQuit = true;

    // Whether a key switches full screen, F11, at any time, as a program on
    // Windows may, so the title has no button for it. A page in a browser
    // may go full screen only at a click, so there the title has a
    // FULL_SCREEN button
    bool fullScreenKey = true;

    // Whether the sound must wait for the first click or key, as a
    // browser's does, so the title opens in the Dark, with LIGHT_THE_LAMP,
    // and the first click or key lights it, starting the opening, and does
    // nothing more. On Windows the sound starts at once, and the title opens
    // lit, with its music
    bool soundWaitsForClick = false;

    // Whether a window taller than it's wide shows only the note to turn
    // the phone sideways, as showsUprightNote() says, with the screens
    // getting nothing until it's wide again, as in a browser, where a phone
    // may be held upright. On Windows a window of any shape shows the game
    bool uprightNote = false;

    bool operator==(const Device&) const = default;
};

// From Chapter 23: Windows, where the game is a program in a window, with
// every field as a Device starts
constexpr Device WINDOWS_DEVICE = {};

// From Chapter 23: a browser, on a computer or a phone, which changes all
// four: its page can't quit, goes full screen only at a click, plays no
// sound before the first click or key, and on a phone held upright shows
// only the note to turn it
constexpr Device BROWSER_DEVICE = {.canQuit = false,
                                   .fullScreenKey = false,
                                   .soundWaitsForClick = true,
                                   .uprightNote = true};

// From Chapter 23: the words of what a device changes, which the screens
// draw just so: the title's while it waits for the first click or key, the
// title's button that switches full screen, and the note to turn a phone,
// which says to widen the window too, since a browser can't tell a phone
// from a narrow window
constexpr const char* LIGHT_THE_LAMP = "Click to light the lamp";
constexpr const char* FULL_SCREEN = "Full Screen";
constexpr const char* TURN_THE_PHONE =
    "Turn your phone sideways, or make the window wider";

// From Chapter 23: a screen that's pointed at, with a mouse or a finger,
// which are one pointer, in game units. A tap is a click, a press and its
// release on the same thing, and a drag is a drag, whichever makes them.
// Whatever pointing at something explains, a long press on it explains
// too, held for LONG_PRESS_TIME without dragging, since a finger can't
// point without pressing, and a long press on something explained isn't a
// click. Every screen is a Pointed, so the game can tell whichever shows
// that the pointer has left it
class Pointed
{
public:
    // How long a press is held, in milliseconds, before it explains what
    // pointing at it would, on every screen
    static constexpr int LONG_PRESS_TIME = 450;

    // Lets the game keep its screens as Pointeds
    virtual ~Pointed() = default;

    // The pointer has left the screen: a finger lifted, after its release,
    // or the mouse left the window or the page. The screen puts away
    // whatever pointing explained, and lights no button, as though nothing
    // had been pointed at, until the pointer moves or presses again. It ends
    // no press under way, which only its release ends
    virtual void leave() = 0;
};

// From Chapter 23: whether the game shows only the note to turn the phone
// sideways, in place of every screen, on this device, in a window or a
// page this many pixels wide and high: on a device with uprightNote, while
// it's taller than it's wide, and never on one without it
bool showsUprightNote(const Device& device, int width, int height);

// From Chapter 23: draws the note to turn the phone sideways, which the
// game draws in place of every screen while showsUprightNote() says so:
// the whole screen filled, and TURN_THE_PHONE across its middle in Huge
// text, wrapped as the canvas wraps it into lines that fit across the
// screen, with no other words and no picture, so nothing on it can be
// clicked
void drawUprightNote(draw::Canvas& canvas);

}
