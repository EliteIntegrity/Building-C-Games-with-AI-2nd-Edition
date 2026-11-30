#pragma once
#include <optional>  // std::optional, for a fight that isn't chosen yet
#include <string>    // std::string, for labels and ids
#include <vector>    // std::vector, for the starting deck and the finds
#include <SDL3/SDL.h>
#include "rules/Catalog.h"
#include "rules/StarterFight.h"

namespace game
{

// The choice before each fight, in SDL's debug text: whom it's against, one
// of the foes in rules::FOES, two to a line, the deck you bring, the
// starting deck or one of every card, and a find, or none, with what the
// deck holds and what the find does. Clicking an option chooses it, and the
// Start button starts the fight. Each choice stays as it was left, so the
// next fight starts the same way unless it's changed
class FightChoice
{
public:
    // Offers every foe, both decks and every find in the catalog, which must
    // outlive it, with the tuning's starting deck
    FightChoice(const rules::Catalog& catalog,
                std::vector<std::string> startingDeck);

    // Handles a press or a release of the mouse, or of a touch. Returns how
    // the chosen fight begins when the Start button is clicked
    std::optional<rules::FightStart> handle(const SDL_Event& event);

    // Draws the choice as it is now
    void draw(SDL_Renderer* renderer) const;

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
    Spot spotAt(float x, float y) const;

    // How the fight begins, as it's chosen now
    rules::FightStart start() const;

    // The label of the option that chooses this foe: its enemies' names
    // from the catalog, as in "2 Drip Bats"
    std::string foeLabel(rules::Foe foe) const;

    // What the chosen deck holds, as in "10 cards: 4 Pick Swing, 4 Brace, 2
    // Trim the Wick"
    std::string deckText() const;

    // What the chosen find does, as printed on it
    std::string findText() const;

    // The options' labels, a row at a time
    std::vector<std::string> optionLabels(Spot::Kind row) const;

    const rules::Catalog& catalog_;
    std::vector<std::string> startingDeck_;
    std::vector<std::string> finds_;   // every find's id, as the catalog
                                       // keeps them, by id
    int foe_ = 0;    // the chosen foe's place in rules::FOES
    int deck_ = 0;   // the chosen deck's place in rules::DECKS
    int find_ = 0;   // the chosen find's place in the Find row: 0 for none,
                     // and then each of finds_
    Spot pressed_;   // what the press under way began on
};

}
