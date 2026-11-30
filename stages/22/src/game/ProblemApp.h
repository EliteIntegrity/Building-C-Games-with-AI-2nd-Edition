// The game when it can't start, as when the data files have problems: it
// shows them all.
#pragma once
#include <string>    // std::string, for the heading, the note and problems
#include <vector>    // std::vector, for the problems
#include <SDL3/SDL.h>
#include "screen/debug/ProblemList.h"
#include "screen/draw/CanvasApp.h"
#include "screen/draw/Fonts.h"

namespace game
{

// The game when it can't start a fight, as when the data files have
// problems: it shows them all, in the ProblemList screen, until Escape
// closes it
class ProblemApp : public screen::draw::CanvasApp
{
public:
    // Shows these problems, a line of text each, under the heading and the
    // note, drawing with these fonts
    ProblemApp(screen::draw::Fonts fonts, const std::string& heading,
               const std::string& note,
               const std::vector<std::string>& problems);

    // The window's title, "Wickdown"
    const char* title() const override;

    // Scrolls the list, and returns false, which closes the game, when
    // Escape is pressed
    bool handle(const SDL_Event& event) override;

protected:
    // Draws the list as it's scrolled now
    void drawFrame(screen::draw::Canvas& canvas) override;

private:
    screen::debug::ProblemList list_;
};

}
