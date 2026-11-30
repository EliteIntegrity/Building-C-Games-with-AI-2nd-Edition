#pragma once
#include <string>    // std::string, for labels and text
#include <vector>    // std::vector, for buttons, spans and lines
#include "rules/Catalog.h"
#include "rules/Event.h"
#include "rules/Run.h"
#include "screen/draw/Canvas.h"

namespace screen::run
{

// From Chapter 16, the drawing the run's screens share, through a Canvas:
// the run's palette, the bar along the top, buttons, cards, and the lines
// that say what an outcome did, each in its own color. The run's screens
// are drawn only with these and the canvas, so they keep one look

// The palette: lamplit brass and leather on the cave's dark, and a color for
// each kind of outcome, so a glance says what changed. The text, and what
// can't be used now; a card's or a button's face, lighter while pressed;
// the panels behind the bar and the scenes; the brass edge of whatever can
// be clicked; and the cave itself
constexpr draw::Color TEXT = {230, 220, 200};
constexpr draw::Color DIM = {140, 134, 124};
constexpr draw::Color FACE = {72, 60, 44};
constexpr draw::Color FACE_LIFTED = {112, 94, 66};
constexpr draw::Color PANEL = {36, 34, 40};
constexpr draw::Color BRASS = {200, 168, 104};
constexpr draw::Color CAVE = {30, 26, 22};

// The outcomes' colors: health gained, and lost; silver; the lamp; a card
// gained, mended or left; and a find
constexpr draw::Color HEALTH_UP = {140, 200, 120};
constexpr draw::Color HEALTH_DOWN = {226, 104, 88};
constexpr draw::Color SILVER = {196, 204, 216};
constexpr draw::Color LAMP = {246, 196, 92};
constexpr draw::Color CARD = {214, 176, 120};
constexpr draw::Color FIND = {132, 182, 230};

// The left edge of a screen's text, its right edge, the space between
// things, and the top of what's under the bar
constexpr int LEFT = 48;
constexpr int RIGHT = 1232;
constexpr int GAP = 16;
constexpr int BAR_HEIGHT = 56;
constexpr int BODY_TOP = BAR_HEIGHT + 24;

// A button: where it is, what it says, and whether it can be clicked now.
// One that can't is drawn dim, and a click on it asks nothing
struct Button
{
    draw::Box area;
    std::string label;
    bool allowed = true;
    draw::TextSize size = draw::TextSize::Medium;
};

// The place among the buttons of the one at this point that can be
// clicked, or -1 for none
int buttonAt(const std::vector<Button>& buttons, draw::Point point);

// Keeps the press under way on a screen's buttons, so a click is a press
// and a release on the same button
class Presser
{
public:
    // Begins a press at this point, on whichever button is there
    void press(const std::vector<Button>& buttons, draw::Point point);

    // Ends the press at this point, and returns the place of the button it
    // clicked, if it began and ended on the same one, or -1
    int release(const std::vector<Button>& buttons, draw::Point point);

    // The place of the button being pressed, or -1
    int pressed() const;

    // Forgets the press under way
    void drop();

private:
    int pressed_ = -1;
};

// Draws the buttons, the pressed one with a lighter face
void drawButtons(draw::Canvas& canvas, const std::vector<Button>& buttons,
                 int pressed);

// Draws the screen's backdrop: the cave, lit by the lamp's level, so the
// run's screens dim as the lamp does, and brighten as it's trimmed
void drawBackdrop(draw::Canvas& canvas, int lamp);

// Draws the bar along the top: the hero's health, silver, the lamp's level,
// the deck's size, where the hero is, and the finds, with a broken one dim
void drawBar(draw::Canvas& canvas, const rules::RunView& view,
             const rules::Catalog& catalog);

// Draws a title, in Huge text, at this height, across the screen
void drawHeading(draw::Canvas& canvas, const std::string& title, int y,
                 draw::Color color = TEXT);

// Draws text wrapped to this box's width, from its top, at this size, in
// this color, and returns the height it took
int drawWrapped(draw::Canvas& canvas, const std::string& text,
                const draw::Box& box, draw::TextSize size, draw::Color color);

// Draws a card from the catalog in this box: its name, kind and cost, its
// text, and its rarity. A chosen one has a thick brass edge, and one that
// can't be clicked now is dim
void drawCard(draw::Canvas& canvas, const rules::Catalog& catalog,
              const std::string& id, const draw::Box& box, bool allowed,
              bool lifted);

// Draws a card from the catalog small, in this box, as the deck shows it:
// its name, as many lines of its text as fit, and a caption under them, if
// it has one, such as what it becomes when it's mended
void drawSmallCard(draw::Canvas& canvas, const rules::Catalog& catalog,
                   const std::string& id, const draw::Box& box,
                   bool allowed, bool lifted, const std::string& caption);

// A card's name from the catalog, or its id if it has none
std::string cardName(const rules::Catalog& catalog, const std::string& id);

// A find's name from the catalog, or its id if it has none
std::string findName(const rules::Catalog& catalog, const std::string& id);

// The name of the zone a level is in, as in "the upper caves", or "the
// bottom of the cave" for the boss's
std::string zoneName(int level);

// What one of the run's own events did, as a line of spans in the
// outcome's color, such as "You heal 15 health" in green, or no spans for
// an event that says nothing to the player, such as Moved
std::vector<draw::Span> outcomeSpans(const rules::Event& event,
                                     const rules::Catalog& catalog);

// The lines of spans for each of these events that says something, in
// order, as outcomeSpans() writes them
std::vector<std::vector<draw::Span>> outcomeLines(
    const std::vector<rules::Event>& events, const rules::Catalog& catalog);

// Draws lines of spans from this point down, each wrapped to this width,
// at this size, with a line of no spans as a gap, and returns the height
// they took
int drawSpanLines(draw::Canvas& canvas,
                  const std::vector<std::vector<draw::Span>>& lines, int x,
                  int y, int width, draw::TextSize size);

}
