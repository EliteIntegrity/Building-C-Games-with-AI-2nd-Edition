// The card table, from Chapter 17: a fight as the player sees it, drawn in
// the lamplight, and played with a mouse or a finger alike.
#pragma once
#include <cstddef>   // std::size_t, for what the table has seen
#include <cstdint>   // std::uint32_t, for the fight's seed
#include <string>    // std::string, for the note and the differences
#include <vector>    // std::vector, for the differences
#include "Cards.h"
#include "Playback.h"
#include "Shown.h"
#include "TableDraw.h"
#include "Timings.h"
#include "Tips.h"
#include "rules/Catalog.h"
#include "rules/Choice.h"
#include "rules/Event.h"
#include "rules/Fight.h"
#include "screen/Audible.h"
#include "screen/Pressable.h"
#include "screen/draw/Canvas.h"

namespace screen::table
{

// The card table: a fight as the player sees it, drawn through a Canvas in
// the palette's colors, which the lamp lights, and played with a mouse or
// a finger alike, through points rather than SDL's events, at times the
// caller gives, so a test can play it with no window and no clock.
//
// It shows the hand, the enemies with their intentions, each kind with its
// icon and its number's parts, and everything the caver has. Every card
// takes two steps to play: a click picks it up, and a second plays it, on
// an enemy for a card that needs a target, or anywhere above the hand for
// one that doesn't; or it's dragged there. Pointing at an intention, a
// status, a find, a piece of Gear, the lamp, Guard, Stamina or health
// explains it, and so does a long press, since a finger can't point. The
// discard pile and the used-up pile can be looked through, and the draw
// pile shows only what it holds. Undo, beside End Turn, takes the last
// card back, and is greyed out with the rules' reason when it can't.
//
// It sees the fight only through its View, its events and what it allows,
// and never makes a choice itself: it says what a click asks. When the
// fight has events it hasn't shown, it plays them out, one at a time, at
// the times Timings.h gives: cards move, hits land, numbers change, enemies
// arrive and fall, and the lamp flickers to its new Light. From playtest 4,
// the hand answers at once while it plays them out: a press on a card that
// can be played, and that nothing still to come takes from the hand, picks
// it up or drags it, and with a card picked up, a press where it can be
// played plays it, and the playing out runs on. Any other press finishes
// them at once, and does nothing more, unless it's on a button, End Turn,
// Undo or the log's, which it then presses.
//
// From Chapter 21, the fight's cave is painted behind it all, the caver
// stands on its floor at the left, and the enemies at the right, and each
// blow crosses the table from the one who strikes it to what it strikes.
// The lamp lights the cave and the figures, and never the numbers, the
// words or the cards, so they stay clear to read as the Light falls.
//
// From Chapter 20, it plays through the Sound it's handed, as Audible
// says: each event's cue, as eventCue() gives it, as that event's beat
// comes, and its own cues as the player clicks: a card picked up and put
// back, and its buttons and piles. Events it finishes at once, as a press
// does, or whose beats come later than LATE_CUE, play nothing, so it never
// plays a burst of cues at once.
//
// From Chapter 23, it's pointed at as every screen is, as Pointed says: a
// tap is a click, a drag is a drag, a long press of
// Pointed::LONG_PRESS_TIME explains what pointing would, and when the
// pointer leaves, nothing is explained
class CardTable : public Audible, public Pressable
{
public:
    // What a click on the table, or a key, asks of whoever holds the fight
    struct Asked
    {
        // The kinds of thing it can ask
        enum class Kind
        {
            Nothing,
            Choose,     // to make the choice, which the fight allows now
            TakeBack,   // to take the last choice back, which it can now
            OpenLog,    // to open the fight's log
            Leave,      // to leave the fight, which is over
        };

        Kind kind = Kind::Nothing;
        rules::Choice choice;   // for Choose: the choice to make

        bool operator==(const Asked&) const = default;
    };

    // Shows the cards and enemies of this catalog, which must outlive it.
    // Once the fight is over, the button that leaves it says this: New
    // Fight for a fight on its own, or Continue in a run, which goes on
    explicit CardTable(const rules::Catalog& catalog,
                       std::string leave = "New Fight");

    // Starts afresh, as a new fight starts: no card picked up, no press,
    // no pile open, and nothing to play out
    void reset();

    // From Chapter 21: paints the cave with this name behind the fight, as
    // cavePicture() in Pictures.h names it: the upper caves' until it's
    // told another
    void setCave(std::string picture);

    // Forgets the press under way, as another screen shows over the table.
    // A card picked up stays so
    void dropPress();

    // Takes in what the fight has done since the table last looked, and
    // plays it out to this time. A fight it hasn't seen, or one with a
    // choice taken back, it shows as it is now, with nothing to play out
    void update(const rules::Fight& fight, Ms now);

    // Begins a press at this point, at this time
    void press(draw::Point point, const rules::Fight& fight, Ms now);

    // The pointer is at this point now: a mouse that moved, or a finger
    // that moved while it's down, which drags a card it pressed
    void point(draw::Point point, const rules::Fight& fight, Ms now);

    // From Chapter 23: the pointer has left, as Pointed says, so nothing is
    // explained, and no button lit, until something is pointed at, or a
    // long press held, again
    void leave() override;

    // From Part 4's review: calls off the press under way, as Pressable
    // says: nothing it began on is clicked, and a card being dragged goes
    // back to the hand, playing UiPutBack, as one let go where it can't be
    // played does. A card picked up by a click stays so
    void cancelPress() override;

    // Ends a press at this point, at this time, and returns what it asks: a
    // click, if it began and ended on the same thing, or a dragged card let
    // go there. A long press on something explained isn't a click
    Asked release(draw::Point point, const rules::Fight& fight, Ms now);

    // What Ctrl+Z asks, as Undo does: to take the last choice back, if it
    // can be
    Asked takeBack(const rules::Fight& fight, Ms now);

    // Takes in the fight as update() does, and draws it at this time, with
    // this note in the bar along the top, such as where it was saved
    void draw(draw::Canvas& canvas, const rules::Fight& fight,
              const std::string& note, Ms now);

    // Whether it's playing out a choice's events
    bool playing() const;

    // From Chapter 20: the Light it shows now, which falls as it plays out
    // each LightChanged, for the mood to follow
    int shownLight() const;

    // Where the numbers it showed at the end of the last playing out
    // differed from the View, as differences() in Shown.h says: none,
    // unless an event isn't played out as it should be
    const std::vector<std::string>& differences() const;

    // The pile being looked through, or None
    PileKind pileShown() const;

    // Closes the pile being looked through, as Escape does, and returns
    // whether one was open
    bool closePile();

    // What's explained at this time, if anything: what the pointer is on,
    // or what a long press is held on
    Tip tipShown(const rules::Fight& fight, Ms now);

private:
    // What a press or a click lands on
    struct Spot
    {
        // The kinds of thing it can land on
        enum class Kind
        {
            Nothing,
            Card,      // a card in the hand, at its place in the View's,
                       // or -1 for one that's left it while it plays out
            Enemy,     // an enemy on the table
            Above,     // anywhere else above the hand, but the caver's
            EndTurn,   // End Turn, or once the fight is over, leave
            Undo,
            Log,
            DrawPile,
            DiscardPile,
            UsedUp,
            Pile,      // a pile being looked through
        };

        Kind kind = Kind::Nothing;
        int place = 0;   // for a card or an enemy, its place, from 0

        bool operator==(const Spot&) const = default;
    };

    // Forgets what it has seen of the fight, and shows it as it is now
    void settle(const rules::Fight& fight);

    // Finishes the playing out at once, checking its numbers
    void finish(const rules::Fight& fight, Ms now);

    // Plays the cue of each beat that has come since it last played one,
    // unless the beat came too late, at this time
    void playCues(Ms now);

    // What's at this point of the table, as it shows now
    Spot spotAt(draw::Point point) const;

    // What a click on this spot asks
    Asked click(const Spot& spot, const rules::Fight& fight);

    // What letting a dragged card go at this point asks
    Asked drop(draw::Point point, const rules::Fight& fight);

    // What playing the card picked up at the enemy at this place, or with
    // NO_TARGET above the hand, asks: the choice, if the fight allows it
    Asked playPicked(int target, const rules::Fight& fight);

    // Whether the card at this place in the hand can be played now
    bool playable(int place, const rules::Fight& fight) const;

    // From playtest 4: whether a press on this spot answers at once while a
    // choice plays out, leaving it to run on: a card that can be played,
    // and that nothing still to come takes from the hand, or with a card
    // picked up, where it can be played
    bool answersAtOnce(const Spot& spot, const rules::Fight& fight) const;

    // From playtest 4: the place in the hand as it's shown of the card at
    // this place in the View's, which differ while a choice plays out, or
    // -1 if it isn't shown there
    int shownPlace(int place) const;

    // From playtest 4: the place in the View's hand of the card at this
    // place in the hand as it's shown, or -1 if it's no longer in it
    int viewPlace(int place) const;

    // The fight as it's shown now
    const Shown& shown() const;

    // Everything a frame is drawn from, at this time
    Scene sceneOf(const rules::Fight& fight, const std::string& note,
                  Ms now) const;

    // What's explained at this point of this scene, if anything
    Tip tipAt(draw::Point point, const Scene& scene) const;

    const rules::Catalog& catalog_;
    std::string leave_;   // the label of the button that leaves the fight
    std::string cave_ = "caves/upper";   // the cave's picture behind it
    Playback playback_;
    std::size_t heard_ = 0;   // how many of its beats have played their cues
    Shown settled_;      // the fight as shown when nothing's played out
    rules::FightView end_;   // the fight's View, as last seen
    std::vector<std::string> differences_;

    // What it has seen of the fight, to tell what's new
    const rules::Fight* fight_ = nullptr;
    std::uint32_t seed_ = 0;
    std::size_t events_ = 0;
    std::size_t choices_ = 0;
    rules::Event last_;

    int picked_ = -1;          // the place of the card picked up, in the
                               // View's hand, or -1
    bool pressing_ = false;    // whether a press is under way
    Spot pressed_;             // what it began on
    draw::Point pressAt_;
    Ms pressTime_ = 0;
    bool dragging_ = false;    // whether it's dragging the card picked up
    bool skipping_ = false;    // whether it finished a playing out
    draw::Point pointer_;
    bool pointing_ = false;    // whether anything is pointed at
    bool left_ = false;        // from Chapter 23: whether the pointer has
                               // left since it last moved or pressed, so a
                               // long press held explains nothing
    PileKind pile_ = PileKind::None;
};

}
