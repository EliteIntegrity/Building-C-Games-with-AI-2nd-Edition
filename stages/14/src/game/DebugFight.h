#pragma once
#include <cstdint>   // std::uint32_t, for the last fight's seed
#include <optional>  // std::optional, for a fight that's still to be chosen
#include <string>    // std::string, for the notes
#include <SDL3/SDL.h>
#include "DevScreen.h"
#include "FightChoice.h"
#include "FightLog.h"
#include "content/Load.h"
#include "platform/App.h"
#include "rules/Catalog.h"
#include "rules/Choice.h"
#include "rules/Fight.h"
#include "rules/StarterFight.h"

namespace game
{

// The fights in SDL's debug text, until the screen part arrives. It starts
// with the choice of fight, as FightChoice shows it: against one of the
// foes in rules::FOES, with the starting deck or one of every card, and a
// find or none. Then it shows the fight: the turn, your health, Guard,
// Stamina, Light and statuses, your finds, the Gear in play and the cards
// used up, each enemy with its statuses and what the lamp lets you see of
// what it will do, with the parts of its number, or that it won't act,
// with a tab on any that has just arrived, your hand, the last few events
// and two buttons. It sees the fight only through its View and its events.
// Clicking a card that needs a target picks it up, and clicking an enemy
// then plays it there; clicking a card that needs none plays it at once.
// One button ends the turn, and the other, or L, opens the fight's log,
// FightLog, at any time. F1 opens the dev screen, DevScreen, which also
// shows the seed. Escape goes back to the fight from either of those, and
// closes the game from the fight or the choice. When the fight ends, it's
// saved in the saves folder, in a file named after its foe and its seed,
// saying how it began, and the end turn button goes back to the choice,
// where each fight gets a new seed. The seed would give away the draw
// pile's order, so while a fight is on, only the dev screen shows it, and
// the end screen's line saying where the fight was saved is the first
// thing to show it to the player
class DebugFight : public platform::App
{
public:
    // Starts at the choice of fight, with the catalog and the tuning from
    // the data files. Every foe's fight, as rules::starterFight() makes it
    // from the tuning, must be one that checkSetup() passes
    DebugFight(rules::Catalog catalog, content::Tuning tuning);

    // The fight points to the catalog kept here, and so do the choice and
    // the dev screen, so a copy's would point to the wrong one. There are
    // no copies
    DebugFight(const DebugFight&) = delete;
    DebugFight& operator=(const DebugFight&) = delete;

    // The window's title, "Wickdown"
    const char* title() const override;

    // Chooses and starts fights, plays cards, ends the turn, opens and
    // closes the log and the dev screen, and goes back to the choice when
    // they're clicked, tapped or pressed, and closes the game when Escape
    // is pressed on the fight or the choice
    bool handle(const SDL_Event& event) override;

    // Draws the choice of fight, or the fight as it is now, or its log or
    // the dev screen, when one of them is open
    void draw(SDL_Renderer* renderer) override;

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

    // What a fight shows: the fight itself, or its log or the dev screen
    // over it
    enum class Mode
    {
        Fight,
        Log,
        Dev,
    };

    // The place of the picked-up card when none is picked up
    static constexpr int NO_CARD = -1;

    // Opens or closes the log or the dev screen for a key pressed during a
    // fight: L the log, F1 the dev screen, and Escape whichever is open.
    // Returns false when the key is Escape and neither is open, which
    // closes the game
    bool pressKey(SDL_Keycode key);

    // Shows this, the fight, the log or the dev screen, opening the log or
    // the dev screen on the fight as it is now
    void show(Mode mode);

    // Handles a press or a click on the fight itself
    void handleFight(const SDL_Event& event);

    // What's at this point of the fight, in game units
    Spot spotAt(float x, float y) const;

    // Does what a click on this spot of the fight does
    void click(const Spot& spot);

    // Plays the card at this place in the hand at once if it needs no
    // target, or picks it up to be played at an enemy
    void clickCard(int place);

    // Whether the card at this place in the hand can be played now
    bool playable(int place) const;

    // Makes a choice in the fight, if it's allowed, and saves the fight if
    // that ended it. Returns whether it was allowed
    bool choose(const rules::Choice& choice);

    // Saves the fight, saying how it began, in the saves folder, in a file
    // with this name, and returns a note of where, or of why it couldn't
    std::string save(const std::string& name) const;

    // Saves the fight once it's over, in a file named after its foe and its
    // seed, and notes where, or why it couldn't
    void saveFight();

    // Saves the record so far, from the dev screen, in a file named after
    // its foe, its seed and how many choices it has, as in
    // crawler-7-dev-12.txt, and notes where on the dev screen, or why it
    // couldn't. The runner's events command replays it
    void saveSoFar();

    // Starts a fight as the choice says it begins, with a seed the last one
    // didn't have
    void startFight(const rules::FightStart& start);

    // Draws the fight as it is now
    void drawFight(SDL_Renderer* renderer);

    rules::Catalog catalog_;              // before fight_, choice_ and dev_,
                                          // which point to it
    content::Tuning tuning_;              // each fight's deck and health
    FightChoice choice_;                  // the choice before each fight
    std::optional<rules::Fight> fight_;   // none while it's being chosen
    rules::FightStart start_;             // how the fight began
    std::optional<std::uint32_t> lastSeed_;      // the last fight's seed
    Mode mode_ = Mode::Fight;    // what the fight shows
    FightLog log_;               // the fight's log, when it's open
    DevScreen dev_;              // the dev screen, when it's open
    int picked_ = NO_CARD;       // the card waiting for a target, if any
    Spot pressed_;               // what the press under way began on
    std::string note_;           // where the fight was saved, once it is
    std::string devNote_;        // where the dev screen last saved the
                                 // record so far, in this fight
};

}
