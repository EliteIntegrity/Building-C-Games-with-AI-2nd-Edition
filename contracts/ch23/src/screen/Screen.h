// What every screen is: a Screen, which draws itself on a Canvas and is told
// of the pointer, the keys and the time in its own terms, not the platform's,
// with the points and keys it's told of
#pragma once
#include "screen/draw/Canvas.h"

namespace screen
{

// A point on the screen, in game units
struct Point
{
    float x = 0.0f;
    float y = 0.0f;
};

// The keys the screens know by name. Any other key is Other
enum class Key
{
    Other,
    Character,   // a letter or a digit, which KeyPress::character says
    Escape,
    Enter,
    Space,
    Backspace,
    Tab,
    Up,
    Down,
    Left,
    Right,
    PageUp,
    PageDown,
    Home,
    End,
    F1,
    F2,
    F3,
    F4,
    F5,
    F6,
    F7,
    F8,
    F9,
    F10,
    F11,
    F12,
};

// A key pressed, as the screens see it, whatever the platform calls it
struct KeyPress
{
    Key key = Key::Other;
    char character = 0;   // for Key::Character: from 'a' to 'z', whether
                          // Shift or Caps Lock is on, or from '0' to '9'
    bool ctrl = false;    // whether Ctrl was held
    bool shift = false;   // whether Shift was held
    bool alt = false;     // whether Alt, or the system's own key, was held
    bool repeat = false;  // whether it's the key held down, repeating
};

// Whether a point is inside a box. A box holds its top and left edges, and
// stops short of its bottom and right ones, so two boxes side by side
// never share a point
inline bool inside(Point point, const draw::Box& box)
{
    return point.x >= box.x && point.x < box.x + box.w &&
           point.y >= box.y && point.y < box.y + box.h;
}

// One of the game's screens: the title, the map, the card table and the
// rest. It's drawn on a Canvas, so it never needs a window, and it's told
// of the pointer, the keys and the time in its own terms, not the
// platform's, so a test can draw a screen, click it and press its keys.
// Whatever shows a screen tells it of each one as it happens, and draws it
// once each frame. The pointer is the mouse or a finger, as one, and no
// screen depends on hovering, since a finger can't hover
class Screen
{
public:
    // Lets whatever shows a screen destroy any kind of screen
    virtual ~Screen() = default;

    // Draws the screen as it is now, through the canvas only
    virtual void draw(draw::Canvas& canvas) const = 0;

    // The pointer went down at a point: the mouse's left button was
    // pressed, or a finger touched the screen
    virtual void press(Point point);

    // The pointer came up at a point. A screen clicks what's there if the
    // pointer went down on the same thing
    virtual void release(Point point);

    // The pointer moved to a point, whether it's down or not
    virtual void move(Point point);

    // The mouse wheel turned this many notches, away from the player if
    // it's above 0, and towards them if it's below
    virtual void wheel(int notches);

    // A key was pressed. Returns whether the screen used it, so whatever
    // shows the screen can use the keys it leaves, as Escape to close it
    virtual bool key(const KeyPress& press);

    // This many milliseconds passed since the last frame, for what moves
    // on its own, and to tell a long press from a tap
    virtual void update(int milliseconds);

    // Forgets a press that's begun, so the release that ends it clicks
    // nothing, as when another screen opens over this one
    virtual void cancel();

    // The pointer left the screen: a finger lifted, or the mouse left the
    // window, as docs/PLATFORM.md says. Nothing is pointed at until it
    // moves or goes down again, so whatever pointing explained is put away
    virtual void leave();

    // Whether the screen is done with, for whatever shows it to move on:
    // to close it, to show the next one, or to close the game
    virtual bool finished() const;
};

inline void Screen::press(Point)
{
}

inline void Screen::release(Point)
{
}

inline void Screen::move(Point)
{
}

inline void Screen::wheel(int)
{
}

inline bool Screen::key(const KeyPress&)
{
    return false;
}

inline void Screen::update(int)
{
}

inline void Screen::cancel()
{
}

inline void Screen::leave()
{
}

inline bool Screen::finished() const
{
    return false;
}

}
