// The game when it can't start, as when the data files have problems: it
// shows them all.
#pragma once
#include <string>    // std::string, for the heading, the note and problems
#include <vector>    // std::vector, for the problems
#include <SDL3/SDL.h>
#include "DeviceApp.h"
#include "screen/debug/ProblemList.h"
#include "screen/draw/Fonts.h"

namespace game
{

// The game when it can't start a fight, as when the data files have
// problems: it shows them all, in the ProblemList screen, until Escape
// closes it, where the game can quit. From Chapter 23, it's on its device
// as every app of the game's is, as DeviceApp says
class ProblemApp : public DeviceApp
{
public:
    // Shows these problems, a line of text each, under the heading and,
    // from Chapter 25, the note for data files in this folder on the device
    // the game runs on, as screen::debug::problemNote() says it, drawing
    // with these fonts
    ProblemApp(screen::draw::Fonts fonts, const std::string& heading,
               const std::string& dataFolder,
               const std::vector<std::string>& problems);

    // The window's title, "Wickdown"
    const char* title() const override;

protected:
    // Scrolls the list, and returns false, which closes the game, when
    // Escape is pressed
    bool handleShown(const SDL_Event& event) override;

    // From Chapter 23: the list, the only screen it shows
    screen::Pressable* shown() override;

    // Draws the list as it's scrolled now
    void drawShown(screen::draw::Canvas& canvas) override;

private:
    screen::debug::ProblemList list_;
};

}
