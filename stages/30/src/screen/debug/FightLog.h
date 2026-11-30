// The fight's log, which the player can open at any time: everything
// that's happened, a page at a time.
#pragma once
#include <string>    // std::string, for the title
#include <vector>    // std::vector, for the log's entries
#include "ScrollList.h"
#include "screen/Audible.h"
#include "screen/Pressable.h"
#include "screen/LogText.h"
#include "screen/draw/Canvas.h"

// SDL's event, which only FightLog.cpp needs to see whole
union SDL_Event;

namespace screen::debug
{

// The fight's log, which the player can open at any time, during a fight
// and once it's over: everything that's happened, as logEntries() gives
// it, with every hit's and Guard's number explained from its parts, a page
// at a time. It opens at its end, so the latest show at the bottom. The
// mouse wheel, the arrow keys, Page Up and Page Down, and its Earlier and
// Later buttons scroll it, and Home and End go to its start and its end.
// Its Back button closes it, and so do L and Escape, which the game handles.
// From Chapter 20, it plays UiPage as it opens, and as it turns to another
// page, with Earlier, Later, Page Up or Page Down, and UiClick for Back
class FightLog : public Audible, public Pressable
{
public:
    // Opens the log on these entries, under this title, at their end, with
    // the entries wrapped to the page as this canvas wraps them
    void open(const draw::Canvas& canvas, const std::string& title,
              const std::vector<LogEntry>& entries);

    // Handles a press or a release of the mouse, or of a touch, the wheel
    // or a key. Returns false once the Back button closes the log
    bool handle(const SDL_Event& event);

    // From Chapter 23: the pointer has left, as Pointed says. Nothing here
    // is lit or explained by pointing, so it changes nothing
    void leave() override;

    // From Part 4's review: calls off the press under way, as Pressable
    // says, so no page turns and the log stays open
    void cancelPress() override;

    // Draws the log as it's scrolled now
    void draw(draw::Canvas& canvas) const;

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
    static Spot spotAt(draw::Point point);

    std::string title_;
    ScrollList lines_;               // the entries, wrapped to the page
    Spot pressed_ = Spot::Nothing;   // what the press under way began on
};

}
