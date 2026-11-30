// How the debug screens draw their boxes, buttons and lines of text, as
// DebugDraw.h says.
#include "DebugDraw.h"
#include <algorithm>   // std::max, for how many characters fit
#include <cmath>       // std::floor, for the unit a point falls in
#include "screen/Buttons.h"

namespace screen::debug
{

draw::Point pointAt(float x, float y)
{
    return {static_cast<int>(std::floor(x)), static_cast<int>(std::floor(y))};
}

std::size_t charactersIn(const draw::Canvas& canvas, int width,
                         draw::TextSize size)
{
    const int character = canvas.lineWidth("x", size, draw::Weight::Light);
    if (character <= 0)
    {
        return 0;
    }
    return static_cast<std::size_t>(std::max(width, 0) / character);
}

void drawBox(draw::Canvas& canvas, const draw::Box& box, draw::Color face,
             draw::Color edge, int thickness)
{
    canvas.fillBox(box, face);
    canvas.outlineBox(box, edge, thickness);
}

void drawTextAt(draw::Canvas& canvas, const std::string& text, int x, int y,
                draw::TextSize size, draw::Color color, draw::Weight weight)
{
    const draw::Box box = {x, y, canvas.lineWidth(text, size, weight),
                           canvas.lineHeight(size)};
    canvas.drawText(text, box, size, draw::Align::Left, color, weight);
}

void drawTitle(draw::Canvas& canvas, const std::string& title,
               draw::Color color)
{
    drawTextAt(canvas, title, LEFT, TITLE_TOP, draw::TextSize::Huge, color,
               draw::Weight::SemiBold);
}

void drawLine(draw::Canvas& canvas, int y, const std::string& text, bool dim)
{
    canvas.drawText(text, {LEFT, y, PAGE_WIDTH, LINE_HEIGHT},
                    draw::TextSize::Small, draw::Align::Left,
                    dim ? DIM : TEXT, draw::Weight::Light);
}

void drawButton(draw::Canvas& canvas, const draw::Box& area,
                const std::string& label, bool allowed, bool pressed,
                draw::TextSize size)
{
    // From playtest 4, as every button is drawn, in Buttons.h
    screen::drawButton(canvas, area, label, size,
                       buttonState(allowed, pressed, false));
}

void drawOption(draw::Canvas& canvas, const draw::Box& area,
                const std::string& label, bool chosen, bool pressed,
                draw::TextSize size)
{
    drawBox(canvas, area, chosen || pressed ? LEATHER_LIFTED : LEATHER,
            chosen ? BRASS : DIM, chosen ? 3 : 1);
    canvas.drawText(label, area, size, draw::Align::Center,
                    TEXT,
                    chosen ? draw::Weight::SemiBold : draw::Weight::Light);
}

}
