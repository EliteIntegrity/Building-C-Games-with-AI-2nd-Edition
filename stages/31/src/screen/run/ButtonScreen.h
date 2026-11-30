// What the run's screens share, from Chapter 16: a screen made of buttons,
// what a click on one asks of the game, and the deck picker.
#pragma once
#include <string>    // std::string, for the deck picker's heading
#include <vector>    // std::vector, for the buttons
#include "RunDraw.h"
#include "Settings.h"
#include "Volumes.h"
#include "rules/Choice.h"
#include "rules/Run.h"
#include "screen/Audible.h"
#include "screen/Pressable.h"
#include "screen/draw/Canvas.h"

// SDL's event, which only ButtonScreen.cpp needs to see whole
union SDL_Event;

namespace screen::run
{

// From Chapter 16: what a click on one of the run's screens asks of the
// game, which makes the choice, or goes where it's asked to
struct Asked
{
    // The kinds of thing a click can ask
    enum class Kind
    {
        Nothing,
        Choose,     // to make the choice, which the run allows now
        NewRun,     // to start a new run, from the title
        CarryOn,    // to carry on the saved run, from the title
        Practice,   // to open the practice fights, from the title
        Continue,   // to go on from a screen that only shows what happened
        Title,      // to go back to the title
        Quit,       // from Chapter 23, to close the game, by Escape on the
                    // title, on a device that can quit
        FullScreen, // from Chapter 23, to switch full screen on or off,
                    // from the title's button, on a device with no key for
                    // it, and from Chapter 30 the settings screen's, which
                    // the game does as it handles the click
        LightLamp,  // from Chapter 23, to light the lamp: the first click
                    // or key on a title that waited for one, which lets
                    // the sound start, and the opening with it
        Journal,    // from Chapter 28, to open the Field Journal, from the
                    // title's words::FIELD_JOURNAL button
        Expeditions,   // from Chapter 30, to open the expedition log, from
                       // the title's EXPEDITION_LOG button
        OpenSettings,  // from Chapter 30, to open the settings screen, from
                       // the title's SETTINGS button
        Settings,      // from Chapter 30, to set the settings, from the
                       // settings screen, the volumes among them, which
                       // the title set until then
    };

    Kind kind = Kind::Nothing;
    rules::Choice choice;   // for Choose: the choice to make
    run::Settings settings;   // from Chapter 30, for Settings: the settings
                              // to set

    bool operator==(const Asked&) const = default;
};

// The point a press or a release of the mouse's left button is at, in game
// units, and whether it's a press: true for a press, false for a release.
// Returns false for any other event
bool pointOf(const SDL_Event& event, draw::Point& point, bool& down);

// From Chapter 23: the point a move of the pointer is at, in game units, a
// mouse's or a finger's that's down, for a screen's point(). Returns false
// for any other event. That the pointer has left, the game says, with a
// screen's leave(), as Pointed says
bool moveOf(const SDL_Event& event, draw::Point& point);

// A run's screen made of buttons, which sees the run only through its View,
// its events and whether it allows a choice, and never makes one: it turns
// clicks into what they ask. Each screen says where its buttons are, and
// what a click on each asks, and a click is a press and a release on the
// same one. From Chapter 20, a click on a button plays UiClick, through the
// Sound the screen is handed, as Audible says. From Chapter 23, it's
// pointed at as every screen is, as Pointed says: a tap is a click, and
// the button the pointer is on is lit until the pointer leaves
class ButtonScreen : public Audible, public Pressable
{
public:
    // Lets the game keep its screens as ButtonScreens
    virtual ~ButtonScreen() = default;

    // Handles a press or a release of the mouse's left button on the run.
    // Returns what a click asks
    Asked handle(const SDL_Event& event, const rules::Run& run);

    // Begins a press at this point of the screen, in game units
    void press(draw::Point point, const rules::Run& run);

    // From Chapter 23: the pointer is at this point now, in game units, as
    // a mouse moves, or a finger that's down, so the button it's on is lit
    void point(draw::Point point);

    // Ends a press at this point, which clicks what it began on, if it ends
    // there too. Returns what the click asks
    Asked release(draw::Point point, const rules::Run& run);

    // From Chapter 23: the pointer has left, as Pointed says, so no button
    // is lit until it's pointed at again
    void leave() override;

    // From Part 4's review: calls off the press under way, as Pressable
    // says, so its release, if it ever came, would click nothing
    void cancelPress() override;

    // Starts afresh, with no press under way, as the screen shows again
    virtual void reset();

    // Draws the screen as the run is now
    virtual void draw(draw::Canvas& canvas, const rules::Run& run) const = 0;

protected:
    // The screen's buttons as the run is now, in the order click() counts
    // them
    virtual std::vector<Button> buttons(const rules::Run& run) const = 0;

    // What a click on the button at this place among buttons() asks
    virtual Asked click(int place, const rules::Run& run) = 0;

    // The place among buttons() of the one being pressed, or -1
    int pressed() const;

    // From playtest 4: where the pointer is, if it's on the screen, so the
    // button it's on is lit
    std::optional<draw::Point> pointer() const;

private:
    Presser presser_;
};

// What a choice asks: to make it
Asked chose(const rules::Choice& choice);

// From Chapter 30: where a page opened from the title is framed, the
// settings' and the expedition log's, and the top of its heading
constexpr draw::Box PAGE_FRAME = {96, 24, 1088, 672};
constexpr int PAGE_HEADING_TOP = 40;

// From Chapter 30: draws a page opened from the title: the title's
// painting, lit as the title is, under a veil, and over it PAGE_FRAME,
// framed as the card table frames a fight's end, with this heading at its
// top, in Huge text, in the lamp's color, as the Field Journal's is
void drawFramedPage(draw::Canvas& canvas, const std::string& heading);

// From Chapter 22's review: draws what went wrong with the last save, if
// anything did, along the foot of the screen in DAMAGE's red, so the game
// can say so on every run screen until a save works again. Draws nothing
// for ""
void drawProblem(draw::Canvas& canvas, const std::string& problem);

// The run's own events since the hero last went down a level, which say
// what has happened at the place the hero is at
std::vector<rules::Event> sinceMoved(const std::vector<rules::Event>& events);

// The choice a card picked from the deck makes, for the card at this place
using DeckChoice = rules::Choice (*)(int card, int option);

// From Chapter 28: draws the deck's card with this id as a deck picker's
// card, in its box, as one that can be clicked or not, and pressed or not,
// for a screen that shows its cards its own way, as the camp's mending
// shows what each becomes
using CardFace = void (*)(draw::Canvas& canvas,
                          const rules::Catalog& catalog,
                          const std::string& id, const draw::Box& box,
                          bool allowed, bool pressed);

// From playtest 8: how a deck picker's page lays out the deck: Cards, small
// cards, CARDS_A_PAGE of them, or Pairs, PAIRS_A_PAGE, each card's place
// wide enough for two of the hand's cards side by side, as a mend's face
// draws a card and what it becomes
enum class PickerPage
{
    Cards,
    Pairs,
};

// A choice of a card from the deck, for a camp's mending, a trader's
// leaving a card behind, or a discovery's option that's taken with a card:
// the deck's cards, each clickable when the run allows its choice, and a
// button that goes back. From Chapter 22's review, a deck too big for one
// page shows a page at a time, from the first, with Earlier Cards and More
// Cards to turn them, so every card in it can be picked. The screen that
// shows it hands on its buttons and clicks
class DeckPicker
{
public:
    // How many of the deck's cards one page shows: small cards, and from
    // playtest 8, pairs
    static constexpr int CARDS_A_PAGE = 28;
    static constexpr int PAIRS_A_PAGE = 12;

    // Opens it at its first page, with this heading, making this choice,
    // for this option of a discovery, or 0, and from Chapter 28, drawing
    // each card with this face, or as a small card where it's handed none,
    // and from playtest 8, laying the page out as this says
    void open(const std::string& heading, DeckChoice choice, int option = 0,
              CardFace face = nullptr, PickerPage page = PickerPage::Cards);

    // Closes it
    void close();

    // Whether it's open
    bool isOpen() const;

    // Its buttons: each card on the page, from its first, then Back, and
    // for a deck of more than one page, Earlier Cards and More Cards, each
    // of which can be clicked while there's a page that way
    std::vector<Button> buttons(const rules::Run& run) const;

    // What a click on the button at this place among buttons() asks: the
    // choice with that card's place in the whole deck. It closes the picker
    // if that's Back, and turns the page for Earlier Cards and More Cards
    Asked click(int place, const rules::Run& run);

    // Draws it, with the button being pressed lighter, and from playtest 4,
    // the button the pointer is on lit
    void draw(draw::Canvas& canvas, const rules::Run& run,
              const rules::Catalog& catalog, int pressed,
              std::optional<draw::Point> pointer = std::nullopt) const;

private:
    // The page that shows, from 0, which is never past the deck's last
    int pageOf(const rules::Run& run) const;

    bool open_ = false;
    std::string heading_;
    DeckChoice choice_ = nullptr;
    int option_ = 0;
    CardFace face_ = nullptr;   // from Chapter 28: how its cards are drawn
    PickerPage layout_ = PickerPage::Cards;   // from playtest 8: its page
    int page_ = 0;
};

}
