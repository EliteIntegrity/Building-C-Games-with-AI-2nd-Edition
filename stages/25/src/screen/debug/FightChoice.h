// The choice of a practice fight: the foe, the deck and the find to start
// it with, and Start.
#pragma once
#include <cstddef>   // std::size_t, for places in the rows
#include <optional>  // std::optional, for a fight that isn't chosen yet
#include <string>    // std::string, for labels and texts
#include <vector>    // std::vector, for each row's options
#include "screen/Audible.h"
#include "screen/Pressable.h"
#include "screen/draw/Canvas.h"

// SDL's event, which only FightChoice.cpp needs to see whole
union SDL_Event;

namespace screen::debug
{

// One option the choice of fight offers: its label, and what's shown under
// its row while it's chosen, such as what a deck holds, which may be ""
struct Option
{
    std::string label;
    std::string text;
};

// What the choice of fight offers, a row of options for each part of how a
// fight begins: whom it's against, the deck the hero brings, and the find
struct Offer
{
    std::vector<Option> foes;
    std::vector<Option> decks;
    std::vector<Option> finds;
};

// The options chosen, by their places in their rows, from 0
struct Chosen
{
    int foe = 0;
    int deck = 0;
    int find = 0;

    bool operator==(const Chosen&) const = default;
};

// The choice before each fight, of what the game offers: whom it's against,
// two to a line, the deck, with what the chosen one holds under the decks,
// and the find, in one column on the right or two, when there are many,
// with what the chosen one does under what the deck holds. Clicking an
// option chooses it, and the Start button asks for the fight. Each choice
// stays as it was left, so the next fight starts the same way unless it's
// changed. The game makes the offer, and starts the fight that's chosen,
// since how a fight begins, until runs arrive, is in a header of the rules'
// own that the screens may not include. From Chapter 20, each click on an
// option or on Start plays UiClick
class FightChoice : public Audible, public Pressable
{
public:
    // Offers these options, with the first of each row chosen. Each row
    // must have at least one
    explicit FightChoice(Offer offer);

    // Handles a press or a release of the mouse, or of a touch. Returns
    // the options chosen when the Start button is clicked
    std::optional<Chosen> handle(const SDL_Event& event);

    // Begins a press at this point, in game units
    void press(draw::Point point);

    // Ends a press at this point, in game units, which clicks what it began
    // on if it ends there too. Returns the options chosen when that's the
    // Start button
    std::optional<Chosen> release(draw::Point point);

    // From Chapter 23: the pointer has left, as Pointed says. Nothing here
    // is lit or explained by pointing, so it changes nothing
    void leave() override;

    // From Part 4's review: calls off the press under way, as Pressable
    // says, so nothing is chosen
    void cancelPress() override;

    // Draws the choice as it is now
    void draw(draw::Canvas& canvas) const;

private:
    // What a press or a click lands on
    struct Spot
    {
        // The kinds of thing it can land on: an option in one of the three
        // rows, or the Start button
        enum class Kind
        {
            Nothing,
            Foe,
            Deck,
            Find,
            Start,
        };

        Kind kind = Kind::Nothing;
        int place = 0;   // the option's place in its row, from 0

        bool operator==(const Spot&) const = default;
    };

    // What's at this point, in game units
    Spot spotAt(draw::Point point) const;

    // The options of this row, which is a Foe, a Deck or a Find
    const std::vector<Option>& row(Spot::Kind kind) const;

    // Where the option at this place in this row goes: the foes' and the
    // decks' two to a line on the left, the decks under the foes, and the
    // finds in a column on the right, or two when one won't fit
    draw::Box optionArea(Spot::Kind kind, std::size_t place) const;

    // Where the decks' row starts, under the foes, however many lines they
    // take
    int decksTop() const;

    Offer offer_;
    Chosen chosen_;
    Spot pressed_;   // what the press under way began on
};

}
