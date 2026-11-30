#pragma once
#include <cstdint>   // std::uint32_t, for the last fight's seed
#include <optional>  // std::optional, for a fight that's still to be chosen
#include <string>    // std::string, for the note under the events
#include <SDL3/SDL.h>
#include "content/Load.h"
#include "platform/App.h"
#include "rules/Catalog.h"
#include "rules/Choice.h"
#include "rules/Fight.h"
#include "rules/StarterFight.h"

namespace game
{

// The fights in SDL's debug text, until the screen part arrives. It starts
// with a choice of fight, against the Pale Crawler or two Drip Bats, and
// then shows the fight: the turn, your health, Guard, Stamina and Light,
// each enemy and what the lamp lets you see of its next move, your hand,
// the last few events and a button. It sees the fight only through its
// View. Clicking a card that needs a target picks it up, and clicking an
// enemy then plays it there; clicking a card that needs none plays it at
// once. The button ends the turn. When the fight ends, its record is saved
// in the saves folder, in a file named after its foe and its seed, and the
// button goes back to the choice, where each fight gets a new seed. The
// seed would give away the draw pile's order, so the end screen's line
// saying where the record went is the first thing to show it
class DebugFight : public platform::App
{
public:
    // Starts at the choice of fight, with the catalog and the tuning from
    // the data files. Every foe's fight, as rules::starterFight() makes it
    // from the tuning, must be one that checkSetup() passes
    DebugFight(rules::Catalog catalog, content::Tuning tuning);

    // The fight points to the catalog kept here, so a copy's fight would
    // point to the wrong one. There are no copies
    DebugFight(const DebugFight&) = delete;
    DebugFight& operator=(const DebugFight&) = delete;

    // The window's title, "Wickdown"
    const char* title() const override;

    // Chooses fights, plays cards, ends the turn and goes back to the
    // choice when they're clicked or tapped, and closes the game when
    // Escape is pressed
    bool handle(const SDL_Event& event) override;

    // Draws the choice of fight, or the fight as it is now
    void draw(SDL_Renderer* renderer) override;

private:
    // What a press or a click lands on
    struct Spot
    {
        // The kinds of thing it can land on
        enum class Kind
        {
            Nothing,
            Foe,      // a fight to choose
            Card,     // a card in the hand
            Enemy,
            Button,   // End Turn, or New Fight
        };

        Kind kind = Kind::Nothing;
        int place = 0;   // for a foe, its place in rules::FOES, and for a
                         // card or an enemy, its place, from 0

        bool operator==(const Spot&) const = default;
    };

    // The place of the picked-up card when none is picked up
    static constexpr int NO_CARD = -1;

    // What's at this point, in game units
    Spot spotAt(float x, float y) const;

    // Does what a click on this spot does
    void click(const Spot& spot);

    // Plays the card at this place in the hand at once if it needs no
    // target, or picks it up to be played at an enemy
    void clickCard(int place);

    // Whether the card at this place in the hand can be played now
    bool playable(int place) const;

    // Makes a choice in the fight, if it's allowed, and saves the fight's
    // record if that ended it. Returns whether it was allowed
    bool choose(const rules::Choice& choice);

    // Saves the fight's record in the saves folder, in a file named after
    // its foe and its seed, and notes where, or why it couldn't
    void saveRecord();

    // Starts a fight against this foe, with a seed the last one didn't have
    void startFight(rules::Foe foe);

    // The label of the button that chooses a fight against this foe: its
    // enemies' names from the catalog, as in "2 Drip Bats"
    std::string foeLabel(rules::Foe foe) const;

    // Draws the choice of fight
    void drawChoice(SDL_Renderer* renderer);

    // Draws the fight as it is now
    void drawFight(SDL_Renderer* renderer);

    rules::Catalog catalog_;              // before fight_, which points to it
    content::Tuning tuning_;              // each fight's deck and health
    std::optional<rules::Fight> fight_;   // none while it's being chosen
    rules::Foe foe_ = rules::Foe::PaleCrawler;   // whom it's against
    std::optional<std::uint32_t> lastSeed_;      // the last fight's seed
    int picked_ = NO_CARD;       // the card waiting for a target, if any
    Spot pressed_;               // what the press under way began on
    std::string note_;           // where the record was saved, once it is
};

}
