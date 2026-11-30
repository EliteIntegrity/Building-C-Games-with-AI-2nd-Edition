// The map, from Chapter 16: a side view of the cave, from level 1 at the
// top down to the boss at the bottom.
#pragma once
#include <string>    // std::string, for a place's label
#include <vector>    // std::vector, for the buttons
#include "ButtonScreen.h"
#include "rules/Catalog.h"
#include "rules/Map.h"

namespace screen::run
{

// From Chapter 16: the map, a side view of the cave, from level 1 at the
// top down to the boss at the bottom. Each place shows its kind where the
// lamplight reaches, and a "?" beyond it, with the passages between them,
// the way the hero came in brass, and the hero's place lit. The places the
// hero can go down to now are its buttons, and a click on one asks to go
// there. Beside the map, the lamplight's reach, and what has happened at
// the hero's place, in the outcomes' colors
class MapScreen : public ButtonScreen
{
public:
    // Shows the cards and finds of this catalog, which must outlive it
    explicit MapScreen(const rules::Catalog& catalog);

    // Draws the map as the run is now
    void draw(draw::Canvas& canvas, const rules::Run& run) const override;

    // Where the place at this level and column is drawn, for the boss's
    // level too
    static draw::Box placeArea(int level, int column);

    // What a place's box says: its kind, or "?" where the lamplight doesn't
    // reach. From Chapter 28, the words part's words::placeLabel(), which
    // the runner's show says too
    static std::string placeLabel(const rules::PlaceView& place);

protected:
    // The places the hero can go down to now, from left to right
    std::vector<Button> buttons(const rules::Run& run) const override;

    // Asks to go down to the place clicked
    Asked click(int place, const rules::Run& run) override;

private:
    // The columns the hero went down through, on each level from the
    // first, as the run's Moved events say
    std::vector<int> trail(const rules::Run& run) const;

    // Draws the passages, and then the places over them
    void drawMap(draw::Canvas& canvas, const rules::Run& run) const;

    // Draws the panel beside the map
    void drawPanel(draw::Canvas& canvas, const rules::Run& run) const;

    const rules::Catalog& catalog_;
};

}
