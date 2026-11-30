#include "DebugDraw.h"
#include <algorithm>   // std::max, for how many characters fit
#include <cmath>       // std::floor, for the unit a point falls in

namespace screen::debug
{

namespace
{

// Where the enemies go, and the height of an enemy's box, which has room
// for its statuses under an attack that hits more than once, with two tiny
// lines of the parts of its number between. Its usual width is in
// DebugDraw.h
constexpr int ENEMY_TOP = 88;
constexpr int ENEMY_HEIGHT = 216;

// Where the hand goes, the size of a card when there's room to spare, the
// space between cards when there isn't, and how far a card rises when it's
// picked up
constexpr int HAND_TOP = 520;
constexpr int HAND_WIDTH = RIGHT - LEFT;
constexpr int CARD_WIDTH = 200;
constexpr int CARD_HEIGHT = 168;
constexpr int NARROW_GAP = 8;
constexpr int LIFT = 16;
constexpr std::size_t ROOMY_HAND = 5;

// What ends a line of text that's been cut short
const std::string CUT = "...";

// Whether a byte carries on a UTF-8 character, rather than starting one
bool carriesOn(char byte)
{
    const auto value = static_cast<unsigned char>(byte);
    return value >= 0x80 && value <= 0xBF;
}

// The text without its last character, a whole UTF-8 one
std::string withoutLast(std::string text)
{
    while (!text.empty() && carriesOn(text.back()))
    {
        text.pop_back();
    }
    if (!text.empty())
    {
        text.pop_back();
    }
    return text;
}

}

std::string capitalized(std::string text)
{
    if (!text.empty() && text[0] >= 'a' && text[0] <= 'z')
    {
        text[0] = static_cast<char>(text[0] - 'a' + 'A');
    }
    return text;
}

draw::Box enemyArea(std::size_t place, std::size_t count)
{
    // A longer row starts where ROOMY_ENEMIES boxes of the usual width
    // would, and its boxes share that room
    int width = ENEMY_WIDTH;
    if (count > ROOMY_ENEMIES)
    {
        const int room =
            static_cast<int>(ROOMY_ENEMIES) * (ENEMY_WIDTH + GAP) - GAP;
        const int boxes = static_cast<int>(count);
        width = (room - (boxes - 1) * GAP) / boxes;
    }
    const int step = width + GAP;
    const int left = RIGHT + GAP - static_cast<int>(count) * step;
    return {left + static_cast<int>(place) * step, ENEMY_TOP, width,
            ENEMY_HEIGHT};
}

draw::Box cardArea(std::size_t place, std::size_t count, bool pickedUp)
{
    // Up to five cards keep their full width. More share the hand's width,
    // with less space between them
    int width = CARD_WIDTH;
    int gap = GAP;
    if (count > ROOMY_HAND)
    {
        gap = NARROW_GAP;
        const int cards = static_cast<int>(count);
        width = (HAND_WIDTH - (cards - 1) * gap) / cards;
    }
    return {LEFT + static_cast<int>(place) * (width + gap),
            HAND_TOP - (pickedUp ? LIFT : 0), width, CARD_HEIGHT};
}

draw::Point pointAt(float x, float y)
{
    return {static_cast<int>(std::floor(x)), static_cast<int>(std::floor(y))};
}

std::vector<std::string> packItems(const draw::Canvas& canvas,
                                   const std::vector<std::string>& items,
                                   int width, draw::TextSize size)
{
    std::vector<std::string> lines;
    std::string line;
    for (std::size_t place = 0; place < items.size(); ++place)
    {
        // Each item but the last has its comma after it, on its own line
        const std::string item =
            items[place] + (place + 1 < items.size() ? "," : "");
        const std::string longer = line.empty() ? item : line + " " + item;
        if (!line.empty() &&
            canvas.lineWidth(longer, size, draw::Weight::Light) > width)
        {
            lines.push_back(line);
            line = item;
        }
        else
        {
            line = longer;
        }
    }
    if (!line.empty())
    {
        lines.push_back(line);
    }
    return lines;
}

draw::TextSize fitSize(const draw::Canvas& canvas, std::string& text,
                       int width)
{
    using draw::TextSize;
    using draw::Weight;
    if (canvas.lineWidth(text, TextSize::Small, Weight::Light) <= width)
    {
        return TextSize::Small;
    }

    // Too wide even when tiny, it keeps as much of itself as fits with the
    // cut's mark, unless not even the mark fits
    if (canvas.lineWidth(text, TextSize::Tiny, Weight::Light) > width &&
        canvas.lineWidth(CUT, TextSize::Tiny, Weight::Light) <= width)
    {
        std::string kept = withoutLast(text);
        while (!kept.empty() &&
               canvas.lineWidth(kept + CUT, TextSize::Tiny, Weight::Light) >
                   width)
        {
            kept = withoutLast(kept);
        }
        text = kept + CUT;
    }
    return TextSize::Tiny;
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
    drawBox(canvas, area, allowed && pressed ? FACE_LIFTED : FACE,
            allowed ? EDGE : DIM, 1);
    canvas.drawText(label, area, size, draw::Align::Center,
                    allowed ? TEXT : DIM, draw::Weight::SemiBold);
}

void drawOption(draw::Canvas& canvas, const draw::Box& area,
                const std::string& label, bool chosen, bool pressed)
{
    drawBox(canvas, area, chosen || pressed ? FACE_LIFTED : FACE,
            chosen ? EDGE : DIM, chosen ? 3 : 1);
    canvas.drawText(label, area, draw::TextSize::Medium, draw::Align::Center,
                    TEXT,
                    chosen ? draw::Weight::SemiBold : draw::Weight::Light);
}

}
