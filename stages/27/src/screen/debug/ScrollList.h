// A list of lines of text that shows a page of them at a time, for the
// fight's log and the dev screen.
#pragma once
#include <cstddef>   // std::size_t, for places in the list
#include <string>    // std::string, for the lines
#include <vector>    // std::vector, for the lines
#include "screen/draw/Canvas.h"

// SDL's event, which only ScrollList.cpp needs to see whole
union SDL_Event;

namespace screen::debug
{

// A list of lines of text that shows a page of them at a time, as the
// fight's log and the dev screen's list of events do. It keeps which line is
// the first shown, and scrolls by lines, by pages, or to either end, but
// never past them
class ScrollList
{
public:
    // One line of the list, and whether it's drawn brighter, as a heading
    // is
    struct Line
    {
        std::string text;
        bool bright = false;
    };

    // Lines that say this text, wrapped to this width at this size, as the
    // canvas wraps it, those after the first set in a little, so the start
    // of each text stands out. All of them bright, or none
    static std::vector<Line> wrapped(const draw::Canvas& canvas,
                                     const std::string& text, bool bright,
                                     int width, draw::TextSize size);

    // Holds these lines, with a page of this many showing, scrolled to the
    // end, so the latest show
    void reset(std::vector<Line> lines, std::size_t page);

    // Holds these lines in place of those it had, scrolled to the end if it
    // was there, and otherwise where it was
    void update(std::vector<Line> lines);

    // Scrolls on by this many lines, or back for a number below 0
    void scroll(int lines);

    // Scrolls back a page, or on a page
    void pageBack();
    void pageOn();

    // Scrolls as the event says, if it's the mouse wheel, an arrow key, Page
    // Up, Page Down, Home or End. Returns whether it was one of those
    bool handle(const SDL_Event& event);

    // From Chapter 20: whether the event is Page Up or Page Down, which
    // turns to another page, as the page's cue says
    static bool turnsPage(const SDL_Event& event);

    // Whether it can scroll back, or on
    bool canGoBack() const;
    bool canGoOn() const;

    // Draws the lines that show, the first one's top-left corner here, each
    // the next this far below, in a box this wide, at this size: in the
    // text's color, or a bright line in brass, and SemiBold
    void draw(draw::Canvas& canvas, int x, int y, int width, int step,
              draw::TextSize size) const;

    // Which lines show, as in "Lines 21 to 40 of 87", or "" when they all
    // do
    std::string where() const;

private:
    // The first line shown when it's scrolled to the end
    std::size_t lastFirst() const;

    std::vector<Line> lines_;
    std::size_t page_ = 1;    // how many lines show at once
    std::size_t first_ = 0;   // the first of the lines shown
};

}
