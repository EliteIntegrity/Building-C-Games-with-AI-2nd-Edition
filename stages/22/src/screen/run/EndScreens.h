// The screens around the places, from Chapter 16: the title, a cache,
// what a fight's end did, and the run's end, with its expedition log.
#pragma once
#include <string>    // std::string, for the log's lines and the notes
#include <vector>    // std::vector, for the buttons and lines
#include "ButtonScreen.h"
#include "rules/Catalog.h"

// SDL's event, which only EndScreens.cpp needs to see whole
union SDL_Event;

namespace screen::run
{

// From Chapter 16: the screens around the places: the title, a cache, what
// a fight's end did, and the run's end, with its expedition log

// What the title shows of the saved run: whether there's one to carry on,
// a line saying where it is, and a note, such as that an older save can't
// be carried on; from Chapter 20, the volumes, which it changes; and from
// Chapter 22's review, what went wrong with the last save, if it did
struct TitleInfo
{
    bool canCarryOn = false;
    std::string saved;   // such as "Level 4, the upper caves: 38 health"
    std::string note;
    Volumes volumes;
    std::string problem;   // such as "Couldn't save the run: ..."
};

// From Chapter 22's review: the line the title shows of a saved run, where
// the hero is, the health, of the most, and the silver, as in "Level 4,
// the upper caves: 38 of 50 health, 20 silver". In a fight, the health is
// the fight's View's, since the run's View has it only once the fight ends
std::string savedLine(const rules::Run& run);

// The title: the game's name, a New Expedition button, Carry On, which can
// be clicked when there's a saved run to carry on, and Practice Fights,
// which opens the fights on their own, away from any run. From Chapter 20,
// beside them, the two volumes, the effects' and the music's, each with a
// button that turns it down a step and one that turns it up, until Chapter
// 29's settings screen; and every click on a button plays UiClick
class TitleScreen : public Audible
{
public:
    // Handles a press or a release of the mouse's left button. Returns what
    // a click asks: NewRun, CarryOn, Practice, Volumes, with the volumes a
    // step down or up, or Nothing
    Asked handle(const SDL_Event& event, const TitleInfo& info);

    // Begins a press at this point, in game units
    void press(draw::Point point, const TitleInfo& info);

    // Ends a press at this point, and returns what its click asks
    Asked release(draw::Point point, const TitleInfo& info);

    // Draws the title
    void draw(draw::Canvas& canvas, const TitleInfo& info) const;

    // New Expedition, Carry On, and then Practice Fights; and from Chapter
    // 20, the effects' volume down and up, and the music's down and up,
    // each of which can be clicked while it can go that way
    static std::vector<Button> buttons(const TitleInfo& info);

private:
    Presser presser_;
};

// A cache, the first expedition's supplies: the find the hero gains there,
// in the find's color, or that it held nothing the hero hasn't got, and
// the silver it gives instead, with Continue, which goes back to the map
class CacheScreen : public ButtonScreen
{
public:
    // Shows the finds of this catalog, which must outlive it
    explicit CacheScreen(const rules::Catalog& catalog);

    // Draws what the cache held
    void draw(draw::Canvas& canvas, const rules::Run& run) const override;

protected:
    // Continue
    std::vector<Button> buttons(const rules::Run& run) const override;

    // Asks to continue
    Asked click(int place, const rules::Run& run) override;

private:
    const rules::Catalog& catalog_;
};

// What a fight's end did: won or lost, what the hero's finds did as it
// ended, such as a Water Flask's healing, the health left, and the rewards,
// each in its outcome's color, with Continue, which goes on to the cards
// offered or the map, or to the run's end
class FightEndScreen : public ButtonScreen
{
public:
    // Shows the cards, enemies and finds of this catalog, which must
    // outlive it
    explicit FightEndScreen(const rules::Catalog& catalog);

    // Draws what the run's last fight's end did
    void draw(draw::Canvas& canvas, const rules::Run& run) const override;

    // The lines saying what the fight's end did, as its events say it: each
    // event after the last enemy's death that's a find waking or the hero
    // healing, such as "Your Water Flask wakes" and "You heal 4"
    std::vector<std::string> endLines(const rules::Fight& fight) const;

protected:
    // Continue
    std::vector<Button> buttons(const rules::Run& run) const override;

    // Asks to continue
    Asked click(int place, const rules::Run& run) override;

private:
    const rules::Catalog& catalog_;
};

// The run's end: whether it was won or lost, and its expedition log, with a
// button back to the title
class RunEndScreen : public ButtonScreen
{
public:
    // Shows the cards and finds of this catalog, which must outlive it
    explicit RunEndScreen(const rules::Catalog& catalog);

    // Draws the expedition log
    void draw(draw::Canvas& canvas, const rules::Run& run) const override;

    // The expedition log as lines of text, as the game saves it: how the
    // run ended and how far it got, its seed, the fights won, the deck,
    // card by card with how many of each, and the finds
    static std::vector<std::string> logLines(const rules::Run& run,
                                             const rules::Catalog& catalog);

protected:
    // Back to the Title
    std::vector<Button> buttons(const rules::Run& run) const override;

    // Asks to go back to the title
    Asked click(int place, const rules::Run& run) override;

private:
    const rules::Catalog& catalog_;
};

}
