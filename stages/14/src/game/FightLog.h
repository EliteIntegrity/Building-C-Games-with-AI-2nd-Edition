#pragma once
#include <string>    // std::string, for the title
#include <vector>    // std::vector, for the log's entries
#include <SDL3/SDL.h>
#include "LogText.h"
#include "ScrollList.h"

namespace game
{

// The fight's log, in SDL's debug text, which the player can open at any
// time, during a fight and once it's over: everything that's happened, as
// logEntries() gives it, with every hit's and Guard's number explained
// from its parts, a page at a time. It opens at its end, so the latest show
// at the bottom. The mouse wheel, the arrow keys, Page Up and Page Down,
// and its Earlier and Later buttons scroll it, and Home and End go to its
// start and its end. Its Back button closes it, and so do L and Escape,
// which DebugFight handles
class FightLog
{
public:
    // Opens the log on these entries, under this title, at their end
    void open(const std::string& title, const std::vector<LogEntry>& entries);

    // Handles a press or a release of the mouse, or of a touch, the wheel
    // or a key. Returns false once the Back button closes the log
    bool handle(const SDL_Event& event);

    // Draws the log as it's scrolled now
    void draw(SDL_Renderer* renderer) const;

private:
    // What a press or a click on the log lands on
    enum class Spot
    {
        Nothing,
        Earlier,   // the button that scrolls back a page
        Later,     // the button that scrolls on a page
        Back,      // the button that closes the log
    };

    // What's at this point, in game units
    static Spot spotAt(float x, float y);

    std::string title_;
    ScrollList lines_;               // the entries, wrapped to the page
    Spot pressed_ = Spot::Nothing;   // what the press under way began on
};

}
