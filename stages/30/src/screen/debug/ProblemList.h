// The list of problems, shown in place of a fight when the game can't
// start one, as when the data files have problems.
#pragma once
#include <cstddef>   // std::size_t, for places in the list
#include <string>    // std::string, for the heading, the note and the lines
#include <vector>    // std::vector, for the lines
#include "screen/Pressable.h"
#include "screen/draw/Canvas.h"

// SDL's event, which only ProblemList.cpp needs to see whole
union SDL_Event;

namespace screen::debug
{

// A list of problems, shown in place of a fight when the game can't start
// one, as when the data files have problems: a heading, a note saying
// where they are and what to do, as problemNote() says it, and every
// problem, wrapped to fit. When the list is too long for the screen, the
// mouse wheel and the arrow keys scroll it. Escape asks to close the game
class ProblemList : public Pressable
{
public:
    // Shows these problems, a line of text each, under the heading and the
    // note, each wrapped to the page as this canvas wraps it
    ProblemList(const draw::Canvas& canvas, std::string heading,
                const std::string& note,
                const std::vector<std::string>& problems);

    // Scrolls the list with the mouse wheel and the arrow keys. Returns
    // false when Escape is pressed, which closes the game
    bool handle(const SDL_Event& event);

    // From Chapter 23: the pointer has left, as Pointed says. Nothing here
    // is lit or explained by pointing, so it changes nothing
    void leave() override;

    // From Part 4's review: calls off the press under way, as Pressable
    // says. Nothing here is pressed, so it changes nothing
    void cancelPress() override;

    // Draws the heading, the note and as much of the list as fits
    void draw(draw::Canvas& canvas) const;

private:
    // Where the list starts, under the note
    int listTop() const;

    // How many of the list's lines fit on the screen at once
    std::size_t linesShown() const;

    // Moves the list by this many lines, back for a number below 0, but
    // never past either end
    void scroll(int lines);

    std::string heading_;
    std::vector<std::string> note_;    // the note, wrapped
    std::vector<std::string> lines_;   // every problem, wrapped
    std::size_t first_ = 0;            // the first of the lines shown
};

// From Chapter 25: the note under the list's heading, for data files in
// this folder, on this device: where they are, and what to do. On a device
// that can quit, that's to fix them and start the game again, which Escape
// closes; on one that can't, as in a browser, whose Escape closes nothing,
// to fix them in the page's data folder and reload the page
std::string problemNote(const std::string& folder, const Device& device);

}
