// The expedition log's screen, from Chapter 30: every finished expedition,
// newest first, and each one's deck and finds, as docs/DESIGN.md says.
#pragma once
#include <string>    // std::string, for an expedition's line
#include <vector>    // std::vector, for the log and the buttons
#include "ButtonScreen.h"
#include "Expeditions.h"
#include "rules/Catalog.h"
#include "screen/Audible.h"
#include "screen/Pressable.h"
#include "screen/draw/Canvas.h"

namespace screen::run
{

// What the expedition log says while it holds none
constexpr const char* NO_EXPEDITIONS =
    "No expedition has ended yet. Each one is written here as it ends: its "
    "seed, how far the caver got, the deck and the finds.";

// The expedition log's buttons, by their labels: Back, and the pages
// before and after this one, which can be clicked while there's one
constexpr const char* EXPEDITIONS_BACK = "Back";
constexpr const char* EXPEDITIONS_PREVIOUS = "Previous";
constexpr const char* EXPEDITIONS_NEXT = "Next";

// How many expeditions a page of the list shows
constexpr int EXPEDITIONS_A_PAGE = 10;

// From Chapter 30: an expedition's line in the list: its seed, how it
// ended and how far the caver got, as in "Seed 7: lost on level 5, the
// flooded middle", with words::zoneName() for the zone, or "Seed 7: won at
// the bottom of the cave" and "Seed 7: lost at the bottom of the cave" for
// one that ended past the last level, at the boss
std::string expeditionLine(const Expedition& expedition);

// From Chapter 30: the expedition log, which the title's EXPEDITION_LOG
// button opens, as docs/DESIGN.md says. It shows the log it's handed, in
// its order, newest first, a page of EXPEDITIONS_A_PAGE at a time, from the
// first, each a button with its expeditionLine(); with none, it shows
// NO_EXPEDITIONS, wrapped. A click on an expedition opens it: its line, and
// its deck, each card's name, as the catalog has it, once with how many of
// it the deck holds, as in "Pick Swing x4", in the order the deck first
// has each, and each of its finds' names, as the catalog has them, with
// "(broken)" after a broken one, and the game's version it was played
// with. Under it all are EXPEDITIONS_PREVIOUS and EXPEDITIONS_NEXT, which
// turn the list's page while there's one that way, and are greyed out
// where there isn't, and EXPEDITIONS_BACK, which goes back to the list from
// an expedition opened, and asks Title from the list, as Escape does. It
// plays UiClick at each click on a button, and it's pointed at as every
// screen is, as Pointed says. Its public parts are what Chapter 30's tests
// hold it to
class ExpeditionsScreen : public Audible, public Pressable
{
public:
    // Shows the cards and finds of this catalog, which must outlive it
    explicit ExpeditionsScreen(const rules::Catalog& catalog);

    // Opens at the list's first page, with none opened, and no press under
    // way, as the title opens the log
    void reset();

    // Begins a press at this point, in game units
    void press(draw::Point point, const std::vector<Expedition>& log);

    // The pointer is at this point now, in game units, so the button it's
    // on is lit
    void point(draw::Point point);

    // Ends a press at this point, and returns what its click asks: Title,
    // for EXPEDITIONS_BACK on the list, or Nothing, having opened an
    // expedition, gone back to the list, or turned its page
    Asked release(draw::Point point, const std::vector<Expedition>& log);

    // The pointer has left, as Pointed says
    void leave() override;

    // Calls off the press under way, as Pressable says
    void cancelPress() override;

    // What Escape asks: Nothing, having gone back to the list from an
    // expedition opened, and Title from the list
    Asked escape();

    // Draws the list's page, or the expedition opened, with its buttons
    void draw(draw::Canvas& canvas, const std::vector<Expedition>& log) const;

private:
    // Its buttons as the log is now, in the order release() counts them:
    // EXPEDITIONS_BACK, and on the list, EXPEDITIONS_PREVIOUS,
    // EXPEDITIONS_NEXT and each expedition on the page shown
    std::vector<Button> buttons(const std::vector<Expedition>& log) const;

    // The page of the list shown, from 0, which is never past its last
    int shownPage(const std::vector<Expedition>& log) const;

    // The place in the log of the expedition opened, or -1 for the list
    int shownOpened(const std::vector<Expedition>& log) const;

    // Draws the list's page shown, or what it says with none
    void drawList(draw::Canvas& canvas,
                  const std::vector<Expedition>& log) const;

    // Draws the expedition opened: its line, its version, its deck and its
    // finds
    void drawOpened(draw::Canvas& canvas, const Expedition& expedition) const;

    const rules::Catalog& catalog_;
    Presser presser_;   // the press under way, and where the pointer is
    int page_ = 0;      // the list's page, from 0
    int opened_ = -1;   // the place in the log of the one opened, or -1
};

}
