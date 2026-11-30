// The dev screen, which F1 opens over a fight, for us rather than the
// player: the seed, every event, and commands that are choices.
#pragma once
#include <string>    // std::string, for labels, ids, lines and the note
#include <vector>    // std::vector, for the cards and the buttons
#include "ScrollList.h"
#include "rules/Catalog.h"
#include "rules/Choice.h"
#include "rules/Event.h"
#include "rules/Fight.h"
#include "screen/Audible.h"
#include "screen/Pressable.h"
#include "screen/draw/Canvas.h"

// SDL's event, which only DevScreen.cpp needs to see whole
union SDL_Event;

namespace screen::debug
{

// How the rules write an event as a line, as the runner prints it, which
// the game hands the dev screen as rules::eventLine(), from a header of the
// rules' own that the screens may not include
using EventLine = std::string (*)(const rules::Event& event);

// The dev screen, on F1, for us rather than the player. It shows the
// fight's seed, which no other screen shows, since it would give away the
// draw pile's order; how the fight began, as its save says it, which the
// game says; and every event, as the rules write it, with where each hit
// and Guard came from and its parts, just as the runner prints them, a page
// at a time. Its commands are choices, so the fight's record keeps them, and
// a replay makes them again: a button for each card in the catalog asks to
// give the hero a new copy of it, and buttons ask to set your health, or a
// living enemy's. Its Save button asks for the record so far to be saved,
// so a bug found here can be replayed in the runner. The mouse wheel and the
// keys scroll the events, as they scroll the fight's log. Its Back button
// asks to go back to the fight, and so do F1 and Escape, which the game
// handles. From Chapter 20, it plays UiPage as it opens, and as it turns to
// another page of events or cards, and UiClick for its other buttons
class DevScreen : public Audible, public Pressable
{
public:
    // What a click on the dev screen asks of the fight
    struct Asked
    {
        // The kinds of thing a click can ask
        enum class Kind
        {
            Nothing,
            Choose,   // to make a dev command, the choice
            Save,     // to save the record so far
            Close,    // to go back to the fight
        };

        Kind kind = Kind::Nothing;
        rules::Choice choice;   // for Choose: the dev command
    };

    // Offers every card in the catalog, which must outlive it, and writes
    // each event as this says
    DevScreen(const rules::Catalog& catalog, EventLine eventLine);

    // Opens on the fight as it is now, at the end of its events, wrapped as
    // this canvas wraps them, with your health as the one to set, to what
    // it is now
    void open(const draw::Canvas& canvas, const rules::Fight& fight);

    // Takes in the fight's events as they are now, after a dev command,
    // staying at their end if it was there
    void refresh(const draw::Canvas& canvas, const rules::Fight& fight);

    // Handles a press or a release of the mouse, or of a touch, the wheel
    // or a key, for this fight. Returns what a click asks of it
    Asked handle(const SDL_Event& event, const rules::Fight& fight);

    // From Chapter 23: the pointer has left, as Pointed says. Nothing here
    // is lit or explained by pointing, so it changes nothing
    void leave() override;

    // From Part 4's review: calls off the press under way, as Pressable
    // says, so no command is made
    void cancelPress() override;

    // Draws the dev screen for the fight as it is now, with this line
    // saying how it began, as in "foe bats, deck starting, finds none", and
    // this note under the Save button, such as where the record was saved
    void draw(draw::Canvas& canvas, const rules::Fight& fight,
              const std::string& start, const std::string& note) const;

private:
    // What a button does
    enum class Does
    {
        Earlier,     // scrolls the events back a page
        Later,       // scrolls them on a page
        Back,        // goes back to the fight
        Give,        // gives the hero a new copy of a card
        CardsBack,   // shows the page of cards before
        CardsOn,     // shows the page of cards after
        Whose,       // picks the next one whose health is to be set
        Change,      // changes the health to be set
        SetHealth,   // sets it
        Save,        // saves the record so far
    };

    // One of the dev screen's buttons, as the fight is now
    struct Button
    {
        draw::Box area;
        std::string label;
        Does does = Does::Back;
        int value = 0;          // for Give, the card's place in cards_, and
                                // for Change, how much it changes by
        bool allowed = true;    // whether it can be clicked now
        draw::TextSize size = draw::TextSize::Small;   // its label's
    };

    // Every button, where it is and what it says as the fight is now
    std::vector<Button> buttons(const rules::Fight& fight) const;

    // The place among these buttons of the one at this point, or -1
    static int buttonAt(const std::vector<Button>& buttons,
                        draw::Point point);

    // Does what a click on this button does, and returns what it asks of
    // the fight
    Asked click(const Button& button, const rules::Fight& fight);

    // Whose health the buttons set: NO_TARGET for the hero's, or a living
    // enemy's place. An enemy that has died since it was picked gives way
    // to the hero
    int whose(const rules::Fight& fight) const;

    // The health the hero has now, with NO_TARGET, or the enemy at this
    // place
    static int healthOf(const rules::Fight& fight, int who);

    // The most health the hero has, with NO_TARGET, or the enemy at this
    // place, which is the most a dev command can set theirs to
    static int mostOf(const rules::Fight& fight, int who);

    // What the buttons call whose health they set: "you", or the enemy's
    // name, as in "left Drip Bat"
    std::string nameOf(const rules::Fight& fight, int who) const;

    // The event list's lines: every event, numbered from 1, as eventLine_
    // writes it, broken to the list's width as this canvas measures it
    std::vector<ScrollList::Line> eventLines(const draw::Canvas& canvas,
                                             const rules::Fight& fight) const;

    const rules::Catalog& catalog_;
    EventLine eventLine_ = nullptr;
    std::vector<std::string> cards_;   // every card's id, as the catalog
                                       // keeps them, by id
    ScrollList events_;
    int cardPage_ = 0;                 // the page of cards shown, from 0
    int whose_ = rules::NO_TARGET;     // whose health is to be set
    int health_ = 1;                   // the health it's to be set to
    int pressed_ = -1;                 // the place among buttons() of the
                                       // one the press under way began on
};

}
