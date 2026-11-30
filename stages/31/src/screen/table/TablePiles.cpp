// How the card table draws its piles, as stacks of card backs, and its
// buttons, End Turn, Undo and the log's, as TableDraw.h says.
#include <algorithm>   // std::min and std::max, for a pile's backs
#include <string>      // std::string, for a pile's count
#include "screen/Buttons.h"
#include "screen/Palette.h"
#include "TableDraw.h"

namespace screen::table
{

namespace
{

// From the look survey's Job 6, as the first build's were: how many backs
// a pile shows at most, stacked, how far each is set from the one over it,
// up and to the right, and how round their corners are
constexpr int BACKS = 3;
constexpr int STACKED = 3;
constexpr int BACK_ROUND = 6;

// A card back's look: how far in from its edge the brass line inside it
// is, and its diamond's points from that line
constexpr int BACK_INSET = 6;
constexpr int DIAMOND_INSET = 8;

// The plate a pile's count stands on, over its top back's diamond, so no
// line of the back runs under its digits, and how far it reaches past them
constexpr draw::Color PLATE = {30, 22, 17, 240};
constexpr int PLATE_SIDE = 8;
constexpr int PLATE_ROUND = 5;

// How far down its top back a pile's name's row is, and how tall
constexpr int NAME_TOP = 3;
constexpr int NAME_ROW = 22;

// How far the plate behind Undo's reason reaches past its words, and how
// round its corners are
constexpr int REASON_SIDE = 10;
constexpr int REASON_ROUND = 6;

// The color of nothing, for a rounded box's fill or edge left out
constexpr draw::Color NONE = {0, 0, 0, 0};

// Draws a card's back in this box: leather, edged in dull brass, with a
// line inside its edge and a diamond in its middle, from the look survey's
// seams in the middle of what's under the row its pile's name is written
// in, so the name never crosses it
void drawBack(draw::Canvas& canvas, const draw::Box& box)
{
    canvas.drawRoundedBox(box, BACK_ROUND, LEATHER, BRASS_DULL, 2);
    const draw::Box inside = {box.x + BACK_INSET, box.y + BACK_INSET,
                              box.width - 2 * BACK_INSET,
                              box.height - 2 * BACK_INSET};
    canvas.drawRoundedBox(inside, BACK_ROUND - 2, NONE, BRASS_DULL, 1);
    const int nameFoot = box.y + NAME_TOP + NAME_ROW;
    const draw::Box under = {inside.x, nameFoot, inside.width,
                             inside.y + inside.height - nameFoot};
    const draw::Point middle = middleOf(under);
    const int across = under.width / 2 - DIAMOND_INSET;
    const int down = under.height / 2 - DIAMOND_INSET;
    const draw::Point points[] = {{middle.x, middle.y - down},
                                  {middle.x + across, middle.y},
                                  {middle.x, middle.y + down},
                                  {middle.x - across, middle.y}};
    for (int side = 0; side < 4; ++side)
    {
        canvas.drawLine(points[side], points[(side + 1) % 4], BRASS_DULL, 2);
    }
}

// Draws a pile in its box: from the look survey's Job 6, a stack of card
// backs, one for each card up to BACKS, all inside its box, or an empty
// slot when it holds none, with its name at the top of the top one and how
// many it holds in Huge text, on a plate over its diamond, as large as the
// book's
void drawPile(draw::Canvas& canvas, const draw::Box& box,
              const std::string& name, std::size_t count)
{
    const int shift = (BACKS - 1) * STACKED;
    const draw::Box top = {box.x, box.y + shift, box.width - shift,
                           box.height - shift};
    const int backs = static_cast<int>(
        std::min(count, static_cast<std::size_t>(BACKS)));
    if (backs == 0)
    {
        canvas.drawRoundedBox(top, BACK_ROUND, NONE, BRASS_DULL, 1);
    }
    for (int back = backs - 1; back >= 0; --back)
    {
        drawBack(canvas, moved(top, back * STACKED, -back * STACKED));
    }
    const draw::Box nameRow = {top.x, top.y + NAME_TOP, top.width, NAME_ROW};
    canvas.drawText(name, nameRow, draw::TextSize::Small,
                    draw::Align::Center, backs > 0 ? TEXT : DIM,
                    draw::Weight::SemiBold);

    // The count, in the middle of the room under the name, on its plate
    const std::string number = std::to_string(count);
    const draw::TextSize huge = draw::TextSize::Huge;
    const int tall = canvas.lineHeight(huge);
    const int wide = std::min(
        canvas.lineWidth(number, huge, draw::Weight::SemiBold) +
            2 * PLATE_SIDE,
        top.width - 4);
    const int below = nameRow.y + nameRow.height + 2;
    const int y = std::max(below, below + (top.y + top.height - 1 - below -
                                           tall) / 2);
    const draw::Box plate = {top.x + (top.width - wide) / 2, y, wide, tall};
    canvas.drawRoundedBox(plate, PLATE_ROUND, PLATE, NONE, 0);
    canvas.drawText(number, plate, huge, draw::Align::Center,
                    backs > 0 ? TEXT : DIM, draw::Weight::SemiBold);
}

}

void drawTableButton(draw::Canvas& canvas, const Scene& scene,
                     const draw::Box& box, const std::string& label,
                     bool allowed)
{
    const bool pointed = scene.pointing && !scene.onCard &&
                         scene.pressed.empty() && !scene.dragging &&
                         box.contains(scene.pointer);
    screen::drawButton(canvas, box, label, draw::TextSize::Medium,
                       buttonState(allowed, scene.pressed == label,
                                   pointed));
}

void drawPiles(draw::Canvas& canvas, const Scene& scene)
{
    drawPile(canvas, DRAW_PILE, "Draw", scene.shown.drawPile.size());
    drawPile(canvas, DISCARD_PILE, "Discard",
             scene.shown.discardPile.size());
    canvas.fillBox(USED_UP_PILE, PANEL);
    canvas.outlineBox(USED_UP_PILE, BRASS_DULL, 1);
    canvas.drawText("Used up " +
                        std::to_string(scene.shown.usedUpPile.size()),
                    USED_UP_PILE, draw::TextSize::Tiny, draw::Align::Center,
                    TEXT, draw::Weight::SemiBold);
}

bool reasonShown(const Scene& scene)
{
    return scene.hasUndo && !scene.canUndo && !scene.undoReason.empty();
}

bool endShown(const Scene& scene)
{
    return scene.shown.over;
}

void drawButtons(draw::Canvas& canvas, const Scene& scene)
{
    // From the look survey's Job 6, a lost fight's button is in its box,
    // and from playtest 11, a won fight's too
    if (!endShown(scene))
    {
        drawTableButton(canvas, scene, END_TURN_BUTTON, "End Turn",
                        scene.canEndTurn);
    }

    // From the look survey's Job 6, a run, where every play stands, has no
    // Undo, as the owner decided; elsewhere, its reason, while it can't be
    // used, is in the middle of its place under the bar, on a plate
    if (!scene.hasUndo)
    {
        return;
    }
    drawTableButton(canvas, scene, UNDO_BUTTON, "Undo", scene.canUndo);
    if (reasonShown(scene))
    {
        const draw::TextSize size = draw::TextSize::Small;
        const int wide = std::min(
            canvas.lineWidth(scene.undoReason, size, draw::Weight::Light) +
                2 * REASON_SIDE,
            UNDO_REASON.width);
        canvas.drawRoundedBox(
            {UNDO_REASON.x + (UNDO_REASON.width - wide) / 2, UNDO_REASON.y,
             wide, UNDO_REASON.height},
            REASON_ROUND, PANEL, NONE, 0);
        canvas.drawText(scene.undoReason, UNDO_REASON, size,
                        draw::Align::Center, DIM, draw::Weight::Light);
    }
}

}
