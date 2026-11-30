// The drawing the run's screens share, from Chapter 16, through a Canvas:
// the bar along the top, buttons, cards and an outcome's lines.
#pragma once
#include <optional>  // std::optional, for where the pointer is, if it is
#include <string>    // std::string, for labels and text
#include <vector>    // std::vector, for buttons, spans and lines
#include "rules/Catalog.h"
#include "rules/Event.h"
#include "rules/Run.h"
#include "screen/Palette.h"
#include "screen/draw/Canvas.h"

namespace screen::run
{

// From Chapter 16, the drawing the run's screens share, through a Canvas:
// the bar along the top, buttons, cards, and the lines that say what an
// outcome did, each in its own color. The run's screens are drawn only with
// these and the canvas, in the colors of screen/Palette.h, which every
// screen shares, so they keep one look with the card table. Each kind of
// outcome has its color, so a glance says what changed: health gained in
// HEALING's green and lost in DAMAGE's red, SILVER, the lamp in LIGHT, a
// card gained, mended or left behind in BRASS, and a find in FIND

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

    // From playtest 4: the pointer is at this point now, as a mouse moves
    void point(draw::Point point);

    // From playtest 4: nothing is pointed at now, as when the mouse leaves
    // the window, or a finger lifts
    void pointerGone();

    // From playtest 4: where the pointer is, if it's on the screen
    std::optional<draw::Point> pointer() const;

private:
    int pressed_ = -1;
    std::optional<draw::Point> pointer_;
};

// Draws the buttons, each as Buttons.h draws a button: the pressed one
// pushed in, and from playtest 4, the one the pointer is on, when no other
// is pressed, lit
void drawButtons(draw::Canvas& canvas, const std::vector<Button>& buttons,
                 int pressed,
                 std::optional<draw::Point> pointer = std::nullopt);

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

// Draws a card from the catalog in this box: from Chapter 21, its picture
// on top, at its own shape, as cardPicture() names it, with its name on a
// banner across its foot; and its kind and cost, its text, and its rarity.
// From playtest 12, its picture leaves room under it for this many lines
// of text, the most a card's words take at this size, as PlaceScreens.h
// gives them, so every card's picture there is one size, and its name in
// one place, whatever its words; a card whose words take more has a
// smaller picture. A chosen one has a thick brass edge, and one that can't
// be clicked now is dim, its picture veiled
void drawCard(draw::Canvas& canvas, const rules::Catalog& catalog,
              const std::string& id, const draw::Box& box, bool allowed,
              bool lifted, int wordLines);

// Draws a card from the catalog small, in this box, as the deck shows it:
// its name, as many lines of its text as fit, and a caption under them, if
// it has one, such as what it becomes when it's mended
void drawSmallCard(draw::Canvas& canvas, const rules::Catalog& catalog,
                   const std::string& id, const draw::Box& box,
                   bool allowed, bool lifted, const std::string& caption);

// A card's name from the catalog, or its id if it has none. From Chapter
// 28 it, findName() and zoneName() are the words part's, as Words.h gives
// them, which the runner's show says too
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
