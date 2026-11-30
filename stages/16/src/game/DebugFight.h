#pragma once
#include <cstdint>   // std::uint32_t, for the last fight's seed
#include <optional>  // std::optional, for a fight that's still to be chosen
#include <string>    // std::string, for the notes
#include <SDL3/SDL.h>
#include "content/Load.h"
#include "rules/Catalog.h"
#include "rules/Choice.h"
#include "rules/Fight.h"
#include "rules/StarterFight.h"
#include "screen/debug/DevScreen.h"
#include "screen/debug/FightChoice.h"
#include "screen/debug/FightLog.h"
#include "screen/debug/FightScreen.h"
#include "screen/draw/CanvasApp.h"
#include "screen/draw/Fonts.h"

namespace game
{

// The game's fights, on the debug screens, until runs arrive. It wires the
// parts together: the rules' fight, the screens that show it and turn
// clicks into what they ask, and the saves. It starts with the choice of
// fight, FightChoice, offering the foes in rules::FOES, the starting deck
// or one of every card, and a find or none, as fightOffer() makes them.
// Then it shows the fight, FightScreen, and makes the choices it asks for.
// The fight's log, FightLog, opens from its button, or with L, at any time,
// and F1 opens the dev screen, DevScreen, which also shows the seed, and
// whose commands it makes as choices too. Escape goes back to the fight from
// either of those, and closes the game from the fight or the choice. When
// the fight ends, it's saved in the saves folder, in a file named after its
// foe and its seed, saying how it began, and the fight's button goes back
// to the choice, where each fight gets a new seed. The seed would give away
// the draw pile's order, so while a fight is on, only the dev screen shows
// it, and the line saying where the fight was saved is the first thing to
// show it to the player. Every screen draws on the real canvas, as
// CanvasApp hands it over
class DebugFight : public screen::draw::CanvasApp
{
public:
    // Starts at the choice of fight, with the catalog and the tuning from
    // the data files, drawing with these fonts. Every foe's fight, as
    // rules::starterFight() makes it from the tuning, must be one that
    // checkSetup() passes
    DebugFight(rules::Catalog catalog, content::Tuning tuning,
               screen::draw::Fonts fonts);

    // The fight points to the catalog kept here, and so do the screens, so a
    // copy's would point to the wrong one. There are no copies
    DebugFight(const DebugFight&) = delete;
    DebugFight& operator=(const DebugFight&) = delete;

    // The window's title, "Wickdown"
    const char* title() const override;

    // Hands each event to the screen that shows now, and does what it asks:
    // starting fights, making choices, opening and closing the log and the
    // dev screen, saving, and going back to the choice. Returns false, which
    // closes the game, when Escape is pressed on the fight or the choice
    bool handle(const SDL_Event& event) override;

protected:
    // Draws the choice of fight, or the fight as it is now, or its log or
    // the dev screen, when one of them is open
    void drawFrame(screen::draw::Canvas& canvas) override;

private:
    // What a fight shows: the fight itself, or its log or the dev screen
    // over it
    enum class Mode
    {
        Fight,
        Log,
        Dev,
    };

    // Opens or closes the log or the dev screen for a key pressed during a
    // fight: L the log, F1 the dev screen, and Escape whichever is open.
    // Returns false when the key is Escape and neither is open, which
    // closes the game
    bool pressKey(SDL_Keycode key);

    // Shows this, the fight, the log or the dev screen, opening the log or
    // the dev screen on the fight as it is now
    void show(Mode mode);

    // Does what a click on the fight asks
    void act(const screen::debug::FightScreen::Asked& asked);

    // Does what a click on the dev screen asks
    void act(const screen::debug::DevScreen::Asked& asked);

    // Makes a choice in the fight, if it's allowed, and saves the fight if
    // that ended it. Returns whether it was allowed
    bool choose(const rules::Choice& choice);

    // Saves the fight, saying how it began, in the saves folder, in a file
    // with this name, and returns "" if that worked, or why it couldn't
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

    rules::Catalog catalog_;              // before fight_ and the screens,
                                          // which point to it
    content::Tuning tuning_;              // each fight's deck and health
    screen::debug::FightChoice choice_;   // the choice before each fight
    std::optional<rules::Fight> fight_;   // none while it's being chosen
    rules::FightStart start_;             // how the fight began
    std::optional<std::uint32_t> lastSeed_;   // the last fight's seed
    Mode mode_ = Mode::Fight;                 // what the fight shows
    screen::debug::FightScreen screen_;       // the fight itself
    screen::debug::FightLog log_;             // its log, when it's open
    screen::debug::DevScreen dev_;            // the dev screen, when open
    std::string note_;      // where the fight was saved, once it is
    std::string devNote_;   // where the dev screen last saved the record so
                            // far, in this fight
};

}
