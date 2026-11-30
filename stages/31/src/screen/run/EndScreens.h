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
// be carried on; from Chapter 22's review, what went wrong with the last
// save, if it did; from Chapter 23, the device the game runs on, which the
// game sets once, as it starts, Windows' until it does; and from Part 4's
// review, what went wrong with keeping the volumes, from Chapter 30 the
// settings, if it did, until a keeping works, and whether the title's
// music is still on its way, as in a browser, where it comes after the
// title shows; and from Chapter 30, what the game says of a crash the last
// time it ran, as docs/SHIP.md says, if it left a log. From Chapter 20 to
// 29 it held the volumes too, which the settings screen took
struct TitleInfo
{
    bool canCarryOn = false;
    std::string saved;   // such as "Level 4, the upper caves: 38 health"
    std::string note;
    std::string problem;   // such as "Couldn't save the run: ..."
    Device device;
    std::string volumesProblem;   // such as "Couldn't keep the volumes and
                                  // the Field Journal: ...", from Chapter
                                  // 28, which are kept together
    bool musicComing = false;
    std::string crash;   // from Chapter 30, where the last start's crash
                         // log is, as docs/SHIP.md says, said once
};

// From Chapter 30: the title's buttons that open the expedition log and the
// settings screen, by their labels
constexpr const char* EXPEDITION_LOG = "Expedition Log";
constexpr const char* SETTINGS = "Settings";

// From Part 4's review: what the title says, once it's lit, while its
// music is still on its way, as TitleInfo's musicComing says
constexpr const char* MUSIC_COMING =
    "The music is on its way, and comes in once it's here";

// From Chapter 22's review: the line the title shows of a saved run, where
// the hero is, the health, of the most, and the silver, as in "Level 4,
// the upper caves: 38 of 50 health, 20 silver". In a fight, the health is
// the fight's View's, since the run's View has it only once the fight ends
std::string savedLine(const rules::Run& run);

// The title: the game's name, a New Expedition button, Carry On, which can
// be clicked when there's a saved run to carry on, and Practice Fights,
// which opens the fights on their own, away from any run. From Chapter 20
// to 29, beside them, the two volumes, each with a button that turned it
// down a step and one that turned it up, which from Chapter 30 the
// settings screen has; and every click on a button plays UiClick.
//
// From Chapter 23, it shows what its info's device allows, and learns
// nothing else of it, as docs/PLATFORM.md says. On a device whose sound
// waits for the first click or key, it opens in the Dark, with only its
// name and LIGHT_THE_LAMP, and that click or key asks LightLamp and does
// nothing more; after it, and from the start on a device whose sound needn't
// wait, it's lit, as it has always been. Escape asks Quit on a device that
// can quit, and nothing on one that can't. On a device with no key for full
// screen, it has a FULL_SCREEN button. It's pointed at as every screen is,
// as Pointed says. From Chapter 28, on every device, it has the Field
// Journal's button, words::FIELD_JOURNAL, beside Practice Fights, which
// asks Journal, as docs/JOURNAL.md says. From Chapter 30, as docs/SHIP.md
// says, it has EXPEDITION_LOG, which asks Expeditions, and SETTINGS, which
// asks OpenSettings, its buttons in a frame, as the card table frames a
// fight's end, and it draws "Version " and game::VERSION in small dim
// words in its bottom right corner, where it covers no button
class TitleScreen : public Audible, public Pressable
{
public:
    // Handles a press or a release of the mouse's left button, and from
    // Chapter 23, the pointer's moves and the keys, as point(), escape()
    // and key() say. Returns what it asks: NewRun, CarryOn, Practice, from
    // Chapter 23 Quit, FullScreen or LightLamp, from Chapter 28 Journal,
    // from Chapter 30 Expeditions or OpenSettings, or Nothing
    Asked handle(const SDL_Event& event, const TitleInfo& info);

    // Begins a press at this point, in game units
    void press(draw::Point point, const TitleInfo& info);

    // From Chapter 23: the pointer is at this point now, in game units, as
    // a mouse moves, or a finger that's down, so the button it's on is lit
    void point(draw::Point point);

    // Ends a press at this point, and returns what its click asks. From
    // Chapter 23, while the title waits for the first click or key, the
    // release of a press, wherever each is, asks LightLamp, and nothing
    // more, and plays nothing, since the sound starts with it
    Asked release(draw::Point point, const TitleInfo& info);

    // From Chapter 23: the pointer has left, as Pointed says, so no button
    // is lit until it's pointed at again
    void leave() override;

    // From Part 4's review: calls off the press under way, as Pressable
    // says: one on a button clicks nothing, and one begun in the Dark
    // lights no lamp
    void cancelPress() override;

    // From Chapter 23: what Escape asks: Quit, on a device that can quit,
    // and Nothing on one that can't. From Chapter 25, it lights nothing,
    // even while the title waits for the first click or key, since a
    // browser doesn't count Escape as a person's input, so the title stays
    // in the Dark, as docs/SAME.md says
    Asked escape(const TitleInfo& info);

    // From Chapter 23: what a key other than Escape asks: LightLamp, while
    // the title waits for the first click or key, and otherwise Nothing
    Asked key(const TitleInfo& info);

    // Draws the title. From Chapter 23, while it waits for the first click
    // or key, that's its painting in the Dark, lit at 0, its name and
    // LIGHT_THE_LAMP, with no button; and otherwise the title, lit, with
    // every button in buttons(). From Part 4's review, lit, it says under
    // them what went wrong with the last save and with keeping the volumes,
    // in DAMAGE's red, and MUSIC_COMING while its music is on its way, and
    // from Chapter 30, its version, and first the last crash's line
    void draw(draw::Canvas& canvas, const TitleInfo& info) const;

    // New Expedition, Carry On, and then Practice Fights; from Chapter 28,
    // words::FIELD_JOURNAL, which asks Journal; from Chapter 30,
    // EXPEDITION_LOG and SETTINGS, the volumes having gone to the settings
    // screen; and from Chapter 23, on a device with no key for full screen,
    // FULL_SCREEN, which asks FullScreen. These are the buttons once the
    // title is lit
    static std::vector<Button> buttons(const TitleInfo& info);

    // From Chapter 23: whether it waits for the first click or key now, in
    // the Dark, as it does on a device whose sound waits, until it's lit.
    // From Part 4's review, the game asks too, for the page in a browser,
    // which starts its audio only at a click or key while it does
    bool waiting(const TitleInfo& info) const;

private:
    // From Chapter 23: lights the lamp, for good, with no press under way,
    // and returns LightLamp, which is all the first click or key asks
    Asked lightLamp();

    Presser presser_;
    bool lit_ = false;             // from Chapter 23: whether it's been lit,
                                   // after waiting for a click or a key
    bool pressedInDark_ = false;   // whether a press began in the Dark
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
