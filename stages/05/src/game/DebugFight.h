#pragma once
#include <SDL3/SDL.h>
#include "platform/App.h"
#include "rules/Catalog.h"
#include "rules/Fight.h"

namespace game
{

// One fight in SDL's debug text, until the screen part arrives: the turn,
// everyone's health, the last few events and an End Turn button
class DebugFight : public platform::App
{
public:
    // Starts the fight, with a setup that checkSetup() has passed
    DebugFight(rules::Catalog catalog, const rules::FightSetup& setup);

    // The fight points to the catalog kept here, so a copy's fight would
    // point to the wrong one. There are no copies
    DebugFight(const DebugFight&) = delete;
    DebugFight& operator=(const DebugFight&) = delete;

    // The window's title, "Wickdown"
    const char* title() const override;

    // Ends the turn when End Turn is clicked or tapped, and closes the game
    // when Escape is pressed
    bool handle(const SDL_Event& event) override;

    // Draws the fight as it is now
    void draw(SDL_Renderer* renderer) override;

private:
    rules::Catalog catalog_;   // before fight_, which points to it
    rules::Fight fight_;
    bool pressing_ = false;    // whether a press began on End Turn
};

}
