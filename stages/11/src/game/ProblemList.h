#pragma once
#include <cstddef>   // std::size_t, for places in the list
#include <string>    // std::string, for the heading, the note and the lines
#include <vector>    // std::vector, for the lines
#include <SDL3/SDL.h>
#include "platform/App.h"

namespace game
{

// A list of problems in SDL's debug text, shown in place of a fight when the
// game can't start one, as when the data files have problems: a heading, a
// note saying where they are and what to do, and every problem, wrapped to
// fit. When the list is too long for the screen, the mouse wheel and the
// arrow keys scroll it. Escape closes the game
class ProblemList : public platform::App
{
public:
    // Shows these problems, a line of text each, under the heading and the
    // note
    ProblemList(std::string heading, const std::string& note,
                const std::vector<std::string>& problems);

    // The window's title, "Wickdown"
    const char* title() const override;

    // Scrolls the list with the mouse wheel and the arrow keys, and closes
    // the game when Escape is pressed
    bool handle(const SDL_Event& event) override;

    // Draws the heading, the note and as much of the list as fits
    void draw(SDL_Renderer* renderer) override;

private:
    // Where the list starts, under the note
    float listTop() const;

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

}
