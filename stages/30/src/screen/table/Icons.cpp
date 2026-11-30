// How the card table draws its icons with lines and boxes, as Icons.h
// says.
#include "Icons.h"
#include <algorithm>   // std::max, for a stroke's least thickness
#include <cmath>       // std::atan2, std::hypot and std::lround, to turn a
                       // stroke along its line
#include "TableLayout.h"
#include "screen/Palette.h"

namespace screen::table
{

namespace
{

// How thick an icon's lines are
constexpr int ICON_LINE = 3;

// The point this many thousandths across and down the box
draw::Point at(const draw::Box& box, int across, int down)
{
    return {box.x + box.width * across / 1000,
            box.y + box.height * down / 1000};
}

// Draws a line between two points given in thousandths of the box
void stroke(draw::Canvas& canvas, const draw::Box& box, int x1, int y1,
            int x2, int y2, draw::Color color)
{
    canvas.drawLine(at(box, x1, y1), at(box, x2, y2), color, ICON_LINE);
}

// From the look survey's Job 3: no color, for a rounded box's part that
// isn't drawn, and the dark a Guard move's plus is cut in its shield with,
// as the bubble it sits on is
constexpr draw::Color CLEAR = {0, 0, 0, 0};
constexpr draw::Color CUT = {14, 12, 16, 255};

// From the look survey's Job 3: this many thousandths of a box's side, but
// never less than one unit
int partOf(const draw::Box& box, int thousandths)
{
    return std::max(1, box.width * thousandths / 1000);
}

// From the look survey's Job 3: a stroke between two points given in
// thousandths of the box, this many thousandths of its side thick
void strokeIn(draw::Canvas& canvas, const draw::Box& box, int x1, int y1,
              int x2, int y2, int thick, draw::Color color)
{
    drawStroke(canvas, at(box, x1, y1), at(box, x2, y2),
               std::max(2, box.width * thick / 1000), color);
}

// From the look survey's Job 3: a dot of this many thousandths of the
// box's side across, at a point given in thousandths of it
void dotIn(draw::Canvas& canvas, const draw::Box& box, int x, int y,
           int across, draw::Color color)
{
    const int side = std::max(2, box.width * across / 1000);
    const draw::Point middle = at(box, x, y);
    canvas.drawRoundedBox({middle.x - side / 2, middle.y - side / 2, side,
                           side},
                          side / 2, color, CLEAR, 0);
}

// From the look survey's Job 3: a blade pointing up to the right, with its
// crossguard, grip and pommel, as the first build's attack was
void drawBlade(draw::Canvas& canvas, const draw::Box& box, draw::Color color)
{
    strokeIn(canvas, box, 320, 680, 880, 120, 190, color);
    strokeIn(canvas, box, 140, 500, 500, 860, 160, color);
    strokeIn(canvas, box, 300, 700, 160, 840, 150, color);
    dotIn(canvas, box, 130, 870, 260, color);
}

// From the look survey's Job 3: a filled shield, its top square and its
// foot a point, with a plus cut in it, the Guard a move will give, unlike
// the shield of lines of the Guard someone has now
void drawGuardToCome(draw::Canvas& canvas, const draw::Box& box,
                     draw::Color color)
{
    const int side = box.width;
    canvas.drawRoundedBox({box.x + side * 140 / 1000, box.y + side * 60 / 1000,
                           side * 720 / 1000, side * 500 / 1000},
                          partOf(box, 100), color, CLEAR, 0);
    const draw::Point foot = at(box, 500, 520);
    const int point = side * 500 / 1000;
    canvas.turn(foot, 785);
    canvas.drawRoundedBox({foot.x - point / 2, foot.y - point / 2, point,
                           point},
                          partOf(box, 40), color, CLEAR, 0);
    canvas.unturn();
    draw::Color cut = CUT;
    cut.a = color.a;
    const int arm = partOf(box, 170);
    const int thick = std::max(2, side * 110 / 1000);
    const draw::Point middle = at(box, 500, 420);
    canvas.fillBox({middle.x - arm, middle.y - thick / 2, 2 * arm, thick}, cut);
    canvas.fillBox({middle.x - thick / 2, middle.y - arm, thick, 2 * arm}, cut);
}

// From the look survey's Job 3: a star of eight points, its long ones
// across and down, as the first build's trick was
void drawStar(draw::Canvas& canvas, const draw::Box& box, draw::Color color)
{
    strokeIn(canvas, box, 500, 60, 500, 940, 120, color);
    strokeIn(canvas, box, 60, 500, 940, 500, 120, color);
    strokeIn(canvas, box, 250, 250, 750, 750, 100, color);
    strokeIn(canvas, box, 250, 750, 750, 250, 100, color);
    dotIn(canvas, box, 500, 500, 320, color);
}

// From the look survey's Job 3: a ring with a question mark in it, for
// what the Dark hides, beside "Hidden", never in its place
void drawRing(draw::Canvas& canvas, const draw::Box& box, draw::Color color)
{
    canvas.drawRoundedBox(box, box.width / 2, CLEAR, color,
                          std::max(2, box.width / 11));
    canvas.drawText("?", box,
                    box.width >= 20 ? draw::TextSize::Small
                                    : draw::TextSize::Tiny,
                    draw::Align::Center, color, draw::Weight::SemiBold);
}

// From the look survey's Job 3: two bars, as a pause, for an enemy that
// won't act
void drawPause(draw::Canvas& canvas, const draw::Box& box, draw::Color color)
{
    for (const int left : {260, 580})
    {
        const draw::Point corner = at(box, left, 180);
        canvas.drawRoundedBox({corner.x, corner.y, partOf(box, 160),
                               partOf(box, 640)},
                              partOf(box, 50), color, CLEAR, 0);
    }
}

// Draws the shield's lines in this box, in this color
void drawShield(draw::Canvas& canvas, const draw::Box& box,
                draw::Color color)
{
    stroke(canvas, box, 200, 150, 800, 150, color);
    stroke(canvas, box, 200, 150, 200, 550, color);
    stroke(canvas, box, 800, 150, 800, 550, color);
    stroke(canvas, box, 200, 550, 500, 900, color);
    stroke(canvas, box, 800, 550, 500, 900, color);
}

}

void drawGuardIcon(draw::Canvas& canvas, const draw::Box& box)
{
    drawShield(canvas, box, GUARD);
}

void drawStatusChip(draw::Canvas& canvas, const draw::Box& box,
                    rules::Status status, int points)
{
    const draw::Color color = colorOf(status);
    const int top = box.y + (box.height - CHIP_SWATCH) / 2;
    canvas.fillBox({box.x, top, CHIP_SWATCH, CHIP_SWATCH}, color);
    canvas.drawText(chipWords(status, points),
                    {box.x + CHIP_SWATCH + 6, box.y,
                     box.width - CHIP_SWATCH - 6, box.height},
                    draw::TextSize::Tiny, draw::Align::Left, color,
                    draw::Weight::SemiBold);
}

void drawPips(draw::Canvas& canvas, const draw::Box& box, int count,
              int lit, draw::Color color)
{
    if (count <= 0)
    {
        return;
    }
    const int step = box.width / count;
    for (int pip = 0; pip < count; ++pip)
    {
        const draw::Box one = {box.x + pip * step + 1, box.y, step - 3,
                               box.height};
        canvas.fillBox(one, pip < lit ? color : HEALTH_LOST);
    }
}

MoveIcon moveIcon(rules::MoveKind kind)
{
    switch (kind)
    {
    case rules::MoveKind::Attack:
        return MoveIcon::Attack;
    case rules::MoveKind::Guard:
        return MoveIcon::Guard;
    case rules::MoveKind::Trick:
        return MoveIcon::Trick;
    }
    return MoveIcon::Hidden;
}

void drawMoveIcon(draw::Canvas& canvas, MoveIcon icon, const draw::Box& box,
                  draw::Color color)
{
    switch (icon)
    {
    case MoveIcon::Attack:
        drawBlade(canvas, box, color);
        break;
    case MoveIcon::Guard:
        drawGuardToCome(canvas, box, color);
        break;
    case MoveIcon::Trick:
        drawStar(canvas, box, color);
        break;
    case MoveIcon::Hidden:
        drawRing(canvas, box, color);
        break;
    case MoveIcon::WontAct:
        drawPause(canvas, box, color);
        break;
    }
}

void drawStroke(draw::Canvas& canvas, draw::Point from, draw::Point to,
                int thickness, draw::Color color)
{
    // Lying across, its middle at the line's, turned by the line's angle,
    // clockwise on the screen, in thousandths of a radian
    const int dx = to.x - from.x;
    const int dy = to.y - from.y;
    const int length = static_cast<int>(
        std::lround(std::hypot(static_cast<double>(dx), dy)));
    const draw::Point middle = {from.x + dx / 2, from.y + dy / 2};
    const int turn = static_cast<int>(
        std::lround(std::atan2(static_cast<double>(dy), dx) * 1000.0));
    canvas.turn(middle, turn);
    canvas.drawRoundedBox({middle.x - (length + thickness) / 2,
                           middle.y - thickness / 2, length + thickness,
                           thickness},
                          thickness / 2, color, CLEAR, 0);
    canvas.unturn();
}

}
