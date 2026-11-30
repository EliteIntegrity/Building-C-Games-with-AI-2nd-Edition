// How the card table draws its icons with lines and boxes, as Icons.h
// says.
#include "Icons.h"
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

}
