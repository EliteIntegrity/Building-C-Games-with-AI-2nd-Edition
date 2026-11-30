// The book's fronts of its title, its card table and its dev screen that
// its Chapter 23, 24 and 25 tests ask, made from ours, which take the same
// things in other words.
#pragma once
#include <functional>   // std::function, for the dev screen's text
#include <string>       // std::string, for the saved line and the texts
#include <vector>       // std::vector, for the Lights told
#include "../contracts/RecordingCanvas.h"
#include "../contracts/RecordingSound.h"
#include "rules/Catalog.h"
#include "rules/Fight.h"
#include "screen/Device.h"
#include "screen/debug/DevScreen.h"
#include "screen/draw/Canvas.h"
#include "screen/run/EndScreens.h"
#include "screen/table/CardTable.h"
#include "screen/table/Timings.h"
#include "sound/Sound.h"

// From Chapter 23, the book's screens' fronts that its tests ask, each
// made from ours. The book's screens are each a Screen, told of the
// pointer, the keys and the time, and each holds what it shows: its title
// the settings and the device, and its card table the fight in play. Ours
// are told what they show in each call: the title its TitleInfo, which
// carries the device, and the card table the fight and the time. Our title
// asks the game for what its clicks and keys mean, where the book's does
// them itself, so TitleFront does for ours what the game does that the
// book's tests can see. The book draws its pictures through its Art, and
// ours draws them by name, through the canvas, so neither front takes one.
// Our game units are whole numbers, where the book's are floats

// The book's timings of the card table that its tests wait for, as its
// screen::table::timing names them
namespace timing
{

// How long the pointer rests on something before the table explains it.
// Ours explains what's pointed at at once, so it's 0
constexpr int POINTING = 0;

// How long a press is held before it explains, as pointing does: ours is
// the contract's, the one every screen shares
constexpr int LONG_PRESS = screen::Pointed::LONG_PRESS_TIME;

}

// The keys the book's tests press, as its screen::Key names them. Our
// title is told of Escape with escape(), and of any other key with key(),
// so these are all the copies need
enum class Key
{
    Other,
    Character,   // a letter or a digit, which KeyPress::character says
    Escape,
};

// A key pressed, as the book's screen::KeyPress has it: only its key and
// its character, which is all the copies set
struct KeyPress
{
    Key key = Key::Other;
    char character = 0;
};

// A press of this key, as the book's keyPress() makes one
KeyPress keyPress(Key key);

// What the book's title switches full screen through, its settings, kept
// in memory as its MemorySettings keeps them: only filling, whether the
// game fills the screen. Our title asks FullScreen, and the game switches
// its window between full screen and a window, as RunGame does with
// platform::switchFullScreen(), so TitleFront switches this at each
// FullScreen the title asks. It starts as our game does, in its window,
// and as a page in a browser does, which may go full screen only at a click
struct MemorySettings
{
    bool filling = false;
};

// The book's title, made from ours: our TitleScreen, with the TitleInfo
// the game hands it, the settings the book's title switches full screen
// through, and whether it has asked for anything that leaves it
class TitleFront
{
public:
    // The title on this device, with a run to carry on or none, and the
    // line saying where it is, playing through this sound, as the book's
    // title is made, but with no Art. The settings and the sound must
    // outlive it
    TitleFront(bool canCarryOn, const std::string& saved,
               MemorySettings& settings, sound::Sound& sound,
               const screen::Device& device);

    // Draws the title as it is now
    void draw(screen::draw::Canvas& canvas) const;

    // The pointer went down at this point
    void press(screen::draw::Point point);

    // The pointer came up at this point, which does what its click asks
    void release(screen::draw::Point point);

    // The pointer moved to this point
    void move(screen::draw::Point point);

    // The pointer left the screen
    void leave();

    // A key was pressed: Escape is our escape(), and any other our key()
    void key(const KeyPress& press);

    // Lets this much time pass. Our title has no time of its own: it's
    // drawn lit as soon as it's lit, and its music comes in in the sound,
    // so nothing on it changes
    void update(int milliseconds);

    // The Light the title is lit at now, as it draws itself: 0 in the Dark
    int light() const;

    // Whether it's done with, as the book's finished() says: once it has
    // asked for anything that leaves it, a new run, carrying on, the
    // practice fights, or to quit
    bool finished() const;

private:
    // Does what the game does with what the title asks, that the book's
    // tests can see: switches full screen, or leaves the title
    void act(const screen::run::Asked& asked);

    screen::run::TitleScreen title_;
    screen::run::TitleInfo info_;
    MemorySettings& settings_;
    bool finished_ = false;
};

// The book's card table, made from ours: our CardTable, with the fight it
// shows, which the book's holds through its FightInPlay, and the time,
// which the book's is told of with update(), and ours in each call
class TableFront
{
public:
    // The table of this fight, with the cards and enemies of this catalog,
    // playing through this sound. The three must outlive it
    TableFront(const rules::Catalog& catalog, rules::Fight& fight,
               sound::Sound& sound);

    // Starts afresh and takes the fight in, as our table shows a fight it
    // hasn't seen: as it is now, with nothing to play out
    void settle();

    // Draws the table as it is now, with no note
    void draw(screen::draw::Canvas& canvas);

    // The pointer went down at this point
    void press(screen::draw::Point point);

    // The pointer came up at this point, and the fight makes any choice
    // it asks, as the book's FightInPlay makes it
    void release(screen::draw::Point point);

    // The pointer moved to this point
    void move(screen::draw::Point point);

    // The pointer left the screen
    void leave();

    // Lets this much time pass
    void update(int milliseconds);

private:
    screen::table::CardTable table_;
    rules::Fight& fight_;
    screen::table::Ms now_ = 1000;
};

// From Chapter 25, the book's dev screen, made from ours: our DevScreen,
// writing each event as the rules do, with rules::eventLine(), and the
// fight it shows, which the book's holds through its FightInPlay, and ours
// is handed in each call. The book's is handed a function that gives it a
// line of text, and ours is handed, in each draw, the line saying how the
// fight began, and a note under its Save, so the front hands ours that
// function's text as the first, and no note
class DevFront
{
public:
    // The dev screen of this fight, offering the cards of this catalog,
    // playing through this sound, with this function's text, as the book's
    // is made. The catalog, the fight and the sound must outlive it
    DevFront(const rules::Catalog& catalog, const rules::Fight& fight,
             sound::Sound& sound, std::function<std::string()> text);

    // Draws the dev screen for the fight as it is now, as the game draws
    // ours: opened on the fight the first time, and after that, with the
    // fight's events taken in again, as after a dev command. It keeps a
    // recording of what it drew, for click()
    void draw(screen::draw::Canvas& canvas);

    // A click at this point. Ours is told of a click only as SDL's events,
    // which no test may make, as the include check says, so the front can't
    // pass one on. Every button of ours has its label drawn across it, so
    // a click on any text ours drew fails the test, saying so, and a click
    // anywhere else does nothing, as it does in ours, which has no button
    // there
    void click(screen::draw::Point point);

private:
    screen::debug::DevScreen dev_;
    const rules::Fight& fight_;
    std::function<std::string()> text_;
    screen::draw::RecordingCanvas drawn_;   // what was drawn last
    bool opened_ = false;
};

// A click on the dev screen at this point, as the book's click() makes one
void click(DevFront& dev, screen::draw::Point point);

// Lets the table settle, as the book's settle() does, until nothing plays
void settle(TableFront& table);

// Draws the table again, on the canvas cleared first, as the book's
// redraw() does
void redraw(TableFront& table, screen::draw::RecordingCanvas& canvas);

// A click at this point, a press and its release there at once, as the
// book's click() makes one
void click(TableFront& table, screen::draw::Point point);

// A click on the title at this point, as the book's click() makes one
void click(TitleFront& title, screen::draw::Point point);

// Whether this canvas drew exactly this text, as the book's
// RecordingCanvas::shows() says
bool shows(const screen::draw::RecordingCanvas& canvas,
           const std::string& text);

// The middle of the box of the first text this canvas drew exactly so, as
// the book's RecordingCanvas::middleOf() gives it, which fails the test if
// it drew none
screen::draw::Point middleOf(const screen::draw::RecordingCanvas& canvas,
                             const std::string& text);

// Whether this canvas says these words, as the book's says() does: in its
// texts, one after another, as a tip's wrapped lines are, with a space
// between each
bool says(const screen::draw::RecordingCanvas& canvas,
          const std::string& words);

// The catalog the book's tests of the card table play with, as its
// tableCatalog() gives it: the real data's
rules::Catalog tableCatalog();

// The Lights this sound was told, in order, as the book's
// RecordingSound::lights keeps them. Ours is told moods, not Lights, so
// it's the Light each mood it was asked to set is made at: the least that
// moodAt() makes it at, at the mood's place, or -1 if none does
std::vector<int> lightsTold(const sound::RecordingSound& sound);
