#include "FightLog.h"
#include <cstddef>   // std::size_t, for how many lines show
#include "DebugDraw.h"

namespace game
{

namespace
{

// Where the note under the title goes, where the lines start and end, and
// how many show at once
constexpr float NOTE_TOP = 84.0f;
constexpr float LINES_TOP = 120.0f;
constexpr float LINES_BOTTOM = 600.0f;
constexpr auto LINES_SHOWN =
    static_cast<std::size_t>((LINES_BOTTOM - LINES_TOP) / LINE_HEIGHT);

// The buttons, along the bottom, and where the line saying which lines show
// goes, between them
constexpr SDL_FRect EARLIER_AREA = {64.0f, 616.0f, 224.0f, 64.0f};
constexpr SDL_FRect LATER_AREA = {304.0f, 616.0f, 224.0f, 64.0f};
constexpr SDL_FRect BACK_AREA = {992.0f, 616.0f, 224.0f, 64.0f};
constexpr float WHERE_LEFT = 544.0f;
constexpr float WHERE_TOP = 640.0f;

}

void FightLog::open(const std::string& title,
                    const std::vector<LogEntry>& entries)
{
    title_ = title;
    std::vector<ScrollList::Line> lines;
    for (const LogEntry& entry : entries)
    {
        for (const ScrollList::Line& line :
             ScrollList::wrapped(entry.text, entry.heading, PAGE_CHARACTERS))
        {
            lines.push_back(line);
        }
    }
    lines_.reset(lines, LINES_SHOWN);
    pressed_ = Spot::Nothing;
}

bool FightLog::handle(const SDL_Event& event)
{
    if (lines_.handle(event))
    {
        return true;
    }
    const bool left = (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN ||
                       event.type == SDL_EVENT_MOUSE_BUTTON_UP) &&
                      event.button.button == SDL_BUTTON_LEFT;
    if (!left)
    {
        return true;
    }
    if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN)
    {
        pressed_ = spotAt(event.button.x, event.button.y);
        return true;
    }

    // A click counts if it begins and ends on the same button
    const Spot pressed = pressed_;
    pressed_ = Spot::Nothing;
    if (spotAt(event.button.x, event.button.y) != pressed)
    {
        return true;
    }
    switch (pressed)
    {
    case Spot::Earlier:
        lines_.pageBack();
        break;
    case Spot::Later:
        lines_.pageOn();
        break;
    case Spot::Back:
        return false;
    case Spot::Nothing:
        break;
    }
    return true;
}

void FightLog::draw(SDL_Renderer* renderer) const
{
    drawTitle(renderer, title_);
    drawLine(renderer, NOTE_TOP,
             "Every number, with what it's made of. L or Back returns.",
             true);
    lines_.draw(renderer, LEFT, LINES_TOP, LINE_HEIGHT, SMALL);

    drawButton(renderer, EARLIER_AREA, "Earlier", lines_.canGoBack(),
               pressed_ == Spot::Earlier);
    drawButton(renderer, LATER_AREA, "Later", lines_.canGoOn(),
               pressed_ == Spot::Later);
    drawButton(renderer, BACK_AREA, "Back", true, pressed_ == Spot::Back);
    setColor(renderer, DIM);
    drawText(renderer, WHERE_LEFT, WHERE_TOP, SMALL, lines_.where());
}

FightLog::Spot FightLog::spotAt(float x, float y)
{
    if (isIn(x, y, EARLIER_AREA))
    {
        return Spot::Earlier;
    }
    if (isIn(x, y, LATER_AREA))
    {
        return Spot::Later;
    }
    if (isIn(x, y, BACK_AREA))
    {
        return Spot::Back;
    }
    return Spot::Nothing;
}

}
