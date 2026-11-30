// How the fight's log draws a page of its entries and turns its pages, as
// FightLog.h says.
#include "FightLog.h"
#include <cstddef>   // std::size_t, for how many lines show
#include <SDL3/SDL.h>
#include "DebugDraw.h"

namespace screen::debug
{

namespace
{

// Where the note under the title goes, where the lines start and end, and
// how many show at once
constexpr int NOTE_TOP = 88;
constexpr int LINES_TOP = 120;
constexpr int LINES_BOTTOM = 600;
constexpr auto LINES_SHOWN =
    static_cast<std::size_t>((LINES_BOTTOM - LINES_TOP) / LINE_HEIGHT);

// The buttons, along the bottom, and where the line saying which lines show
// goes, between them
constexpr draw::Box EARLIER_AREA = {64, 616, 224, 64};
constexpr draw::Box LATER_AREA = {304, 616, 224, 64};
constexpr draw::Box BACK_AREA = {992, 616, 224, 64};
constexpr draw::Box WHERE_AREA = {544, 616, 432, 64};

}

void FightLog::open(const draw::Canvas& canvas, const std::string& title,
                    const std::vector<LogEntry>& entries)
{
    title_ = title;
    std::vector<ScrollList::Line> lines;
    for (const LogEntry& entry : entries)
    {
        for (const ScrollList::Line& line :
             ScrollList::wrapped(canvas, entry.text, entry.heading,
                                 PAGE_WIDTH, draw::TextSize::Small))
        {
            lines.push_back(line);
        }
    }
    lines_.reset(lines, LINES_SHOWN);
    pressed_ = Spot::Nothing;
    sound().play(sound::Cue::UiPage);
}

bool FightLog::handle(const SDL_Event& event)
{
    const std::string before = lines_.where();
    if (lines_.handle(event))
    {
        if (ScrollList::turnsPage(event) && lines_.where() != before)
        {
            sound().play(sound::Cue::UiPage);
        }
        return true;
    }
    const bool left = (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN ||
                       event.type == SDL_EVENT_MOUSE_BUTTON_UP) &&
                      event.button.button == SDL_BUTTON_LEFT;
    if (!left)
    {
        return true;
    }
    const Spot at = spotAt(pointAt(event.button.x, event.button.y));
    if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN)
    {
        pressed_ = at;
        return true;
    }

    // A click counts if it begins and ends on the same button
    const Spot pressed = pressed_;
    pressed_ = Spot::Nothing;
    if (at != pressed)
    {
        return true;
    }
    switch (pressed)
    {
    case Spot::Earlier:
    case Spot::Later:
        if (pressed == Spot::Earlier)
        {
            lines_.pageBack();
        }
        else
        {
            lines_.pageOn();
        }
        if (lines_.where() != before)
        {
            sound().play(sound::Cue::UiPage);
        }
        break;
    case Spot::Back:
        sound().play(sound::Cue::UiClick);
        return false;
    case Spot::Nothing:
        break;
    }
    return true;
}

void FightLog::leave()
{
}

void FightLog::cancelPress()
{
    pressed_ = Spot::Nothing;
}

void FightLog::draw(draw::Canvas& canvas) const
{
    canvas.fillBox(draw::SCREEN, CAVE);
    drawTitle(canvas, title_);
    drawLine(canvas, NOTE_TOP,
             "Every number, with what it's made of. L or Back returns.",
             true);
    lines_.draw(canvas, LEFT, LINES_TOP, PAGE_WIDTH, LINE_HEIGHT,
                draw::TextSize::Small);

    drawButton(canvas, EARLIER_AREA, "Earlier", lines_.canGoBack(),
               pressed_ == Spot::Earlier);
    drawButton(canvas, LATER_AREA, "Later", lines_.canGoOn(),
               pressed_ == Spot::Later);
    drawButton(canvas, BACK_AREA, "Back", true, pressed_ == Spot::Back);
    canvas.drawText(lines_.where(), WHERE_AREA, draw::TextSize::Small,
                    draw::Align::Center, DIM, draw::Weight::Light);
}

FightLog::Spot FightLog::spotAt(draw::Point point)
{
    if (EARLIER_AREA.contains(point))
    {
        return Spot::Earlier;
    }
    if (LATER_AREA.contains(point))
    {
        return Spot::Later;
    }
    if (BACK_AREA.contains(point))
    {
        return Spot::Back;
    }
    return Spot::Nothing;
}

}
