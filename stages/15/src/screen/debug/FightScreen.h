#pragma once
#include <string>    // std::string, for the note
#include "rules/Catalog.h"
#include "rules/Choice.h"
#include "rules/Fight.h"
#include "screen/draw/Canvas.h"

// SDL's event, which only FightScreen.cpp needs to see whole
union SDL_Event;

namespace screen::debug
{

// A fight on the game's debug screen, until the card table arrives: the
// turn, your health, Guard, Stamina, Light and statuses, your finds, the
// Gear in play and the cards used up, each enemy with its statuses and what
// the lamp lets you see of what it will do, with the parts of its number,
// or that it won't act, with a tab on any that has just arrived, your hand,
// the last few events, a note, and two buttons. Behind them is the cave,
// which the lamp lights by the fight's Light, so it dims and closes in as
// the Light falls. It sees the fight only through its View, its events and
// whether it allows a choice, and it never makes a choice itself: it turns
// clicks into what they ask of the game. Clicking a card that needs a
// target picks it up, and clicking an enemy then asks to play it there;
// clicking a card that needs none asks to play it at once. One button asks
// to end the turn, or once the fight is over, to leave it, and the other
// asks to open the fight's log
class FightScreen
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
            OpenLog,   // to open the fight's log
            Leave,     // to leave the fight, which is over
        };

        Kind kind = Kind::Nothing;
        rules::Choice choice;   // for Choose: the choice to make

        bool operator==(const Asked&) const = default;
    };

    // Shows the cards and enemies of this catalog, which must outlive it
    explicit FightScreen(const rules::Catalog& catalog);

    // Starts afresh, with no card picked up and no press under way, as a new
    // fight starts
    void reset();

    // Forgets the press under way, as another screen shows over the fight,
    // since a press begun on one screen is no click on another. A card
    // picked up stays so, for when the fight shows again
    void dropPress();

    // Handles a press or a release of the mouse's left button, or of a
    // touch, on this fight. Returns what a click asks
    Asked handle(const SDL_Event& event, const rules::Fight& fight);

    // Begins a press at this point of the screen, in game units
    void press(draw::Point point, const rules::Fight& fight);

    // Ends a press at this point, in game units, which clicks what it began
    // on, if it ends there too. Returns what the click asks
    Asked release(draw::Point point, const rules::Fight& fight);

    // Draws the fight as it is now, with this note under the events, such
    // as where the fight was saved
    void draw(draw::Canvas& canvas, const rules::Fight& fight,
              const std::string& note) const;

private:
    // What a press or a click on the fight lands on
    struct Spot
    {
        // The kinds of thing it can land on
        enum class Kind
        {
            Nothing,
            Card,     // a card in the hand
            Enemy,
            Button,   // End Turn, or New Fight
            Log,      // the button that opens the fight's log
        };

        Kind kind = Kind::Nothing;
        int place = 0;   // for a card or an enemy, its place, from 0

        bool operator==(const Spot&) const = default;
    };

    // The place of the picked-up card when none is picked up
    static constexpr int NO_CARD = -1;

    // What's at this point of the fight, in game units
    Spot spotAt(draw::Point point, const rules::Fight& fight) const;

    // What a click on this spot of the fight asks
    Asked click(const Spot& spot, const rules::Fight& fight);

    // What a click on the card at this place in the hand asks: to play it at
    // once if it needs no target, or nothing, picking it up to be played at
    // an enemy
    Asked clickCard(int place, const rules::Fight& fight);

    // Whether the card at this place in the hand can be played now
    bool playable(int place, const rules::Fight& fight) const;

    const rules::Catalog& catalog_;
    int picked_ = NO_CARD;   // the card waiting for a target, if any
    Spot pressed_;           // what the press under way began on
};

}
