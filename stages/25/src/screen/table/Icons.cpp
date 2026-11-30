// How the card table draws its icons with lines and boxes, as Icons.h
// says.
#include "Icons.h"
#include <string>    // std::string, for a chip's letter and points
#include "screen/Palette.h"
#include "screen/PartText.h"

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

IntentionIcon iconOf(rules::MoveKind kind)
{
    switch (kind)
    {
    case rules::MoveKind::Attack:
        return IntentionIcon::Attack;
    case rules::MoveKind::Guard:
        return IntentionIcon::Guard;
    case rules::MoveKind::Trick:
        return IntentionIcon::Trick;
    }
    return IntentionIcon::Hidden;
}

void drawIntentionIcon(draw::Canvas& canvas, const draw::Box& box,
                       IntentionIcon icon, int strength)
{
    switch (icon)
    {
    case IntentionIcon::Attack:
    {
        // Three claw marks, slanting down to the left
        const draw::Color color = faded(DAMAGE, strength);
        stroke(canvas, box, 450, 100, 150, 900, color);
        stroke(canvas, box, 650, 100, 350, 900, color);
        stroke(canvas, box, 850, 100, 550, 900, color);
        break;
    }
    case IntentionIcon::Guard:
        drawShield(canvas, box, faded(GUARD, strength));
        break;
    case IntentionIcon::Trick:
    {
        // A spark: a cross, with a smaller one turned through it
        const draw::Color color = faded(TRICK, strength);
        stroke(canvas, box, 500, 80, 500, 920, color);
        stroke(canvas, box, 80, 500, 920, 500, color);
        stroke(canvas, box, 260, 260, 740, 740, color);
        stroke(canvas, box, 740, 260, 260, 740, color);
        break;
    }
    case IntentionIcon::Hidden:
        canvas.outlineBox(box, faded(HIDDEN, strength), 2);
        canvas.drawText("?", box, draw::TextSize::Medium,
                        draw::Align::Center, faded(HIDDEN, strength),
                        draw::Weight::SemiBold);
        break;
    case IntentionIcon::WontAct:
        stroke(canvas, box, 200, 500, 800, 500, faded(HIDDEN, strength));
        break;
    }
}

void drawGuardIcon(draw::Canvas& canvas, const draw::Box& box)
{
    drawShield(canvas, box, GUARD);
}

void drawStatusChip(draw::Canvas& canvas, const draw::Box& box,
                    rules::Status status, int points)
{
    const draw::Box square = {box.x, box.y, box.height, box.height};
    const draw::Color color = colorOf(status);
    canvas.fillBox(square, color);
    canvas.drawText(statusWord(status).substr(0, 1), square,
                    draw::TextSize::Tiny, draw::Align::Center, CAVE,
                    draw::Weight::SemiBold);
    const draw::Box number = {box.x + box.height + 4, box.y,
                              box.width - box.height - 4, box.height};
    canvas.drawText(std::to_string(points), number, draw::TextSize::Small,
                    draw::Align::Left, color, draw::Weight::SemiBold);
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

}
