// How the map lays out and draws its places and passages, and takes
// clicks on the places the hero can go to, as MapScreen.h says.
#include "MapScreen.h"
#include <algorithm>   // std::min, for the deepest level lit
#include <cstddef>     // std::size_t, for places on the trail

namespace screen::run
{

namespace
{

// Where the rows of places start, the step from one level to the next, and
// a place's box's size
constexpr int ROW_TOP = BODY_TOP + 8;
constexpr int ROW_STEP = 46;
constexpr int PLACE_WIDTH = 124;
constexpr int PLACE_HEIGHT = 32;

// The middle of the first column, and the step from one column to the next
constexpr int COLUMN_MIDDLE = 300;
constexpr int COLUMN_STEP = 140;

// Where each level's number goes, between the zones' names and the map
constexpr int NUMBER_LEFT = 208;

// Where the panel beside the map starts, and how wide it is
constexpr int PANEL_LEFT = 960;
constexpr int PANEL_WIDTH = RIGHT - PANEL_LEFT;

// The level a row of the map is at, for the boss's row too
int rowOf(int level)
{
    return level > rules::LEVELS ? rules::LEVELS + 1 : level;
}

// The middle of the top or the bottom of a place's box
draw::Point topOf(int level, int column)
{
    const draw::Box box = MapScreen::placeArea(level, column);
    return draw::Point{box.x + box.width / 2, box.y};
}

draw::Point bottomOf(int level, int column)
{
    const draw::Box box = MapScreen::placeArea(level, column);
    return draw::Point{box.x + box.width / 2, box.y + box.height};
}

}

MapScreen::MapScreen(const rules::Catalog& catalog) : catalog_(catalog)
{
}

draw::Box MapScreen::placeArea(int level, int column)
{
    const int middle = COLUMN_MIDDLE + column * COLUMN_STEP;
    return draw::Box{middle - PLACE_WIDTH / 2,
                     ROW_TOP + (rowOf(level) - 1) * ROW_STEP, PLACE_WIDTH,
                     PLACE_HEIGHT};
}

std::string MapScreen::placeLabel(const rules::PlaceView& place)
{
    if (!place.kind.has_value())
    {
        return "?";
    }
    switch (*place.kind)
    {
    case rules::PlaceKind::Fight:
        return "Fight";
    case rules::PlaceKind::HardFight:
        return "Hard fight";
    case rules::PlaceKind::Discovery:
        return "Discovery";
    case rules::PlaceKind::Trader:
        return "Trader";
    case rules::PlaceKind::Camp:
        return "Camp";
    case rules::PlaceKind::Cache:
        return "Cache";
    case rules::PlaceKind::Boss:
        return "The bottom";
    }
    return "?";
}

std::vector<Button> MapScreen::buttons(const rules::Run& run) const
{
    std::vector<Button> all;
    const rules::RunView view = run.view();
    for (const rules::PlaceView& place : view.map)
    {
        if (place.level == view.level + 1 &&
            run.canApply(rules::Choice::path(place.column)))
        {
            all.push_back(Button{placeArea(place.level, place.column),
                                 placeLabel(place), true,
                                 draw::TextSize::Tiny});
        }
    }
    return all;
}

Asked MapScreen::click(int place, const rules::Run& run)
{
    const rules::RunView view = run.view();
    int found = 0;
    for (const rules::PlaceView& seen : view.map)
    {
        if (seen.level == view.level + 1 &&
            run.canApply(rules::Choice::path(seen.column)) &&
            found++ == place)
        {
            return chose(rules::Choice::path(seen.column));
        }
    }
    return Asked{};
}

std::vector<int> MapScreen::trail(const rules::Run& run) const
{
    std::vector<int> columns;
    for (const rules::Event& event : run.events())
    {
        if (event.kind == rules::EventKind::Moved)
        {
            columns.push_back(event.amount);
        }
    }
    return columns;
}

void MapScreen::draw(draw::Canvas& canvas, const rules::Run& run) const
{
    const rules::RunView view = run.view();
    drawBackdrop(canvas, view.lamp);
    drawBar(canvas, view, catalog_);
    drawMap(canvas, run);
    drawPanel(canvas, run);
}

void MapScreen::drawMap(draw::Canvas& canvas, const rules::Run& run) const
{
    const rules::RunView view = run.view();

    // The zones' names beside their first levels, and each level's number
    for (int level = 1; level <= rules::LEVELS + 1; ++level)
    {
        const draw::Box row = placeArea(level, 0);
        const bool first = level == 1 || level > rules::LEVELS ||
                           rules::zoneOf(level) != rules::zoneOf(level - 1);
        if (first)
        {
            canvas.drawText(zoneName(level),
                            draw::Box{LEFT, row.y, NUMBER_LEFT - LEFT,
                                      PLACE_HEIGHT},
                            draw::TextSize::Tiny, draw::Align::Left, BRASS,
                            draw::Weight::SemiBold);
        }
        if (level <= rules::LEVELS)
        {
            canvas.drawText(std::to_string(level),
                            draw::Box{NUMBER_LEFT, row.y, 24, PLACE_HEIGHT},
                            draw::TextSize::Tiny, draw::Align::Right, DIM,
                            draw::Weight::Light);
        }
    }

    // The passages, the way the hero came in brass
    const std::vector<int> came = trail(run);
    const int start = view.level - static_cast<int>(came.size());
    for (const rules::PlaceView& place : view.map)
    {
        for (const int next : place.next)
        {
            // came holds the column of each level from start + 1 down
            const int at = place.level - start - 1;
            const auto from = static_cast<std::size_t>(at);
            const bool walked = at >= 0 && from + 1 < came.size() &&
                                came[from] == place.column &&
                                came[from + 1] == next;
            canvas.drawLine(bottomOf(place.level, place.column),
                            topOf(place.level + 1, next),
                            walked ? BRASS : BRASS_DULL, walked ? 3 : 2);
        }
    }

    // The places, the hero's lit, and those beyond the lamplight dark
    for (const rules::PlaceView& place : view.map)
    {
        const draw::Box box = placeArea(place.level, place.column);
        const bool here =
            place.level == view.level && place.column == view.column;
        const bool passed = place.level <= view.level && !here;
        const bool reachable =
            place.level == view.level + 1 &&
            run.canApply(rules::Choice::path(place.column));
        canvas.fillBox(box, here ? LEATHER_LIFTED
                            : place.kind.has_value() ? LEATHER
                                                     : PANEL);
        canvas.outlineBox(box, here ? LIGHT : reachable ? BRASS : DIM,
                          here || reachable ? 3 : 1);
        canvas.drawText(placeLabel(place), box, draw::TextSize::Tiny,
                        draw::Align::Center,
                        passed ? DIM : reachable || here ? TEXT : DIM,
                        here || reachable ? draw::Weight::SemiBold
                                          : draw::Weight::Light);
    }
}

void MapScreen::drawPanel(draw::Canvas& canvas, const rules::Run& run) const
{
    const rules::RunView view = run.view();
    const int small = canvas.lineHeight(draw::TextSize::Small);
    int y = BODY_TOP;
    canvas.drawText("The map", draw::Box{PANEL_LEFT, y, PANEL_WIDTH, small},
                    draw::TextSize::Medium, draw::Align::Left, TEXT,
                    draw::Weight::SemiBold);
    y += small + 12;
    const int deepest = std::min(view.level + view.sight, rules::LEVELS);
    const std::string reach =
        view.sight == 0
            ? "Your lamplight shows nothing ahead."
            : "Your lamplight shows the places down to level " +
                  std::to_string(deepest) + ", and the bottom always.";
    y += drawWrapped(canvas, reach, draw::Box{PANEL_LEFT, y, PANEL_WIDTH, 0},
                     draw::TextSize::Tiny, DIM) + 12;
    const std::string next =
        view.level == 0 ? "Choose where to start down."
                        : "Choose a passage down to the next level.";
    y += drawWrapped(canvas, next, draw::Box{PANEL_LEFT, y, PANEL_WIDTH, 0},
                     draw::TextSize::Tiny, TEXT) + 20;

    // What has happened at this place: a cache's find, a camp's rest, a
    // trader's wares bought, a discovery's outcomes or a fight's rewards
    const std::vector<std::vector<draw::Span>> lines =
        outcomeLines(sinceMoved(run.events()), catalog_);
    if (!lines.empty() && view.level > 0)
    {
        canvas.drawText("Here", draw::Box{PANEL_LEFT, y, PANEL_WIDTH, small},
                        draw::TextSize::Small, draw::Align::Left, BRASS,
                        draw::Weight::SemiBold);
        y += small + 4;
        drawSpanLines(canvas, lines, PANEL_LEFT, y, PANEL_WIDTH,
                      draw::TextSize::Tiny);
    }
}

}
