// A fight on the card table, which this is the door to, so the game and
// the run's screens show a fight through it.
#pragma once
#include <string>    // std::string, for the note and the leaving label
#include "rules/Catalog.h"
#include "rules/Choice.h"
#include "rules/Fight.h"
#include "screen/Pace.h"
#include "screen/Pressable.h"
#include "screen/draw/Canvas.h"
#include "screen/table/CardTable.h"
#include "sound/Sound.h"
#include "words/Journal.h"

// SDL's event, which only FightScreen.cpp needs to see whole
union SDL_Event;

namespace screen::debug
{

// A fight on the card table, screen::table::CardTable, which this is the
// door to, so the game and the run's screens show a fight through this,
// as they did when it was the debug screen. It shows the hand, the enemies
// and their intentions, and everything the caver has, over the cave, which
// the lamp lights by the fight's Light, and plays out each choice's events
// as it's drawn, one at a time, at the times in table/Timings.h. It sees
// the fight only through its View, its events and what it allows, and it
// never makes a choice itself: it turns clicks, drags, the pointer and
// Ctrl+Z into what they ask of the game. Every card takes two steps to
// play: a click picks it up, and a second plays it, on an enemy, or above
// the hand for a card that needs no target, or it's dragged there. A
// mouse and a finger work the same, and a long press explains what
// pointing at it would. One button asks to end the turn, or once the fight
// is over, to leave it, Undo beside it and Ctrl+Z to take the last card
// back, and another to open the fight's log. Undo asks only when the fight
// itself allows it, so in a run, whose fights take nothing back, it's
// greyed out with the rules' reason, and Ctrl+Z asks nothing. From Chapter
// 23, it's pointed at as every screen is, as Pointed says
class FightScreen : public Pressable
{
public:
    // What a click on the fight asks of the game
    struct Asked
    {
        // The kinds of thing a click can ask
        enum class Kind
        {
            Nothing,
            Choose,    // to make the choice, which the fight allows now
            TakeBack,  // to take the last choice back, which it can now
            OpenLog,   // to open the fight's log
            Leave,     // to leave the fight, which is over
        };

        Kind kind = Kind::Nothing;
        rules::Choice choice;   // for Choose: the choice to make

        bool operator==(const Asked&) const = default;
    };

    // Shows the cards and enemies of this catalog, which must outlive it.
    // Once the fight is over, the button that leaves it says this: New
    // Fight for a practice fight, or Continue in a run, which goes on
    explicit FightScreen(const rules::Catalog& catalog,
                         std::string leave = "New Fight");

    // Starts afresh, with no card picked up and no press under way, as a new
    // fight starts
    void reset();

    // From Chapter 21: paints the cave with this name behind the fight, as
    // the card table does: the upper caves' until it's told another
    void setCave(std::string picture);

    // From Chapter 30: plays each choice's events out at this pace, as the
    // card table's setPace() says, as the settings keep it
    void setPace(Pace pace);

    // Forgets the press under way, as another screen shows over the fight,
    // since a press begun on one screen is no click on another. A card
    // picked up stays so, for when the fight shows again
    void dropPress();

    // Closes the pile being looked through, if one is, as Escape does, and
    // returns whether one was, so that Escape closes nothing else
    bool closePile();

    // Handles a press or a release of the mouse's left button, or of a
    // touch, on this fight, and Ctrl+Z. Returns what a click or the key
    // asks
    Asked handle(const SDL_Event& event, const rules::Fight& fight);

    // Begins a press at this point of the screen, in game units
    void press(draw::Point point, const rules::Fight& fight);

    // Ends a press at this point, in game units, which clicks what it began
    // on, if it ends there too. Returns what the click asks
    Asked release(draw::Point point, const rules::Fight& fight);

    // From Chapter 23: the pointer has left, as Pointed says, and the card
    // table's leave() says
    void leave() override;

    // From Part 4's review: calls off the press under way, as Pressable
    // and the card table's cancelPress() say
    void cancelPress() override;

    // Draws the fight as it is now, with this note under the events, such
    // as where the fight was saved
    void draw(draw::Canvas& canvas, const rules::Fight& fight,
              const std::string& note) const;

    // From Chapter 28: the Field Journal whose seen moves the table's tips
    // say the words of, which must outlive it, as docs/JOURNAL.md says,
    // handed on to the card table. Until it's given one, its tips say what
    // an empty journal's would. The game hands it its own, once
    void keepJournal(const words::Journal& journal);

    // From Chapter 20: plays the table's sounds through this sound, which
    // must outlive it, as the card table says
    void playThrough(sound::Sound& sound);

    // From Chapter 20: the Light the table shows, as it plays out the
    // fight's events, which the mood follows in a fight
    int shownLight() const;

    // From Part 4's review: plays the fight's events out to now, with
    // their cues, as drawing it does, so they play on while it isn't drawn,
    // as while the note to turn a phone shows in its place
    void playOn(const rules::Fight& fight);

private:
    // The card table the fight is shown on. It plays out the fight's
    // events as it's drawn, so drawing changes it, though drawing doesn't
    // change the screen as the game sees it
    mutable table::CardTable table_;
};

}
