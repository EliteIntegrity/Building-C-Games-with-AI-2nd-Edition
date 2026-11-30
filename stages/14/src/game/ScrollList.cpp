#include "ScrollList.h"
#include <algorithm>   // std::clamp and std::min, to keep the list in range
#include <cstddef>     // std::ptrdiff_t, for moving back up the list
#include <utility>     // std::move, to keep the lines
#include "DebugDraw.h"

namespace game
{

namespace
{

// How far a text's lines after its first are set in
const std::string INDENT = "    ";

// How many lines the list moves for each step the mouse wheel turns
constexpr int WHEEL_LINES = 3;

}

std::vector<ScrollList::Line> ScrollList::wrapped(const std::string& text,
                                                  bool bright,
                                                  std::size_t characters)
{
    const std::size_t width =
        characters > INDENT.size() + 1 ? characters - INDENT.size() : 1;
    std::vector<Line> lines;
    for (const std::string& piece : wrapText(text, width))
    {
        lines.push_back(Line{lines.empty() ? piece : INDENT + piece, bright});
    }
    return lines;
}

void ScrollList::reset(std::vector<Line> lines, std::size_t page)
{
    lines_ = std::move(lines);
    page_ = std::max<std::size_t>(page, 1);
    first_ = lastFirst();
}

void ScrollList::update(std::vector<Line> lines)
{
    const bool atEnd = first_ >= lastFirst();
    lines_ = std::move(lines);
    first_ = atEnd ? lastFirst() : std::min(first_, lastFirst());
}

void ScrollList::scroll(int lines)
{
    const std::ptrdiff_t moved = static_cast<std::ptrdiff_t>(first_) + lines;
    first_ = static_cast<std::size_t>(std::clamp<std::ptrdiff_t>(
        moved, 0, static_cast<std::ptrdiff_t>(lastFirst())));
}

void ScrollList::pageBack()
{
    scroll(-static_cast<int>(page_));
}

void ScrollList::pageOn()
{
    scroll(static_cast<int>(page_));
}

bool ScrollList::handle(const SDL_Event& event)
{
    if (event.type == SDL_EVENT_MOUSE_WHEEL)
    {
        // Turned away from you, the wheel moves back up the list, unless
        // the system is set to turn that round
        float turned = event.wheel.y;
        if (event.wheel.direction == SDL_MOUSEWHEEL_FLIPPED)
        {
            turned = -turned;
        }
        if (turned > 0.0f)
        {
            scroll(-WHEEL_LINES);
        }
        else if (turned < 0.0f)
        {
            scroll(WHEEL_LINES);
        }
        return true;
    }
    if (event.type != SDL_EVENT_KEY_DOWN)
    {
        return false;
    }
    switch (event.key.key)
    {
    case SDLK_UP:
        scroll(-1);
        return true;
    case SDLK_DOWN:
        scroll(1);
        return true;
    case SDLK_PAGEUP:
        pageBack();
        return true;
    case SDLK_PAGEDOWN:
        pageOn();
        return true;
    case SDLK_HOME:
        first_ = 0;
        return true;
    case SDLK_END:
        first_ = lastFirst();
        return true;
    default:
        return false;
    }
}

bool ScrollList::canGoBack() const
{
    return first_ > 0;
}

bool ScrollList::canGoOn() const
{
    return first_ < lastFirst();
}

void ScrollList::draw(SDL_Renderer* renderer, float x, float y, float step,
                      float scale) const
{
    const std::size_t last = std::min(first_ + page_, lines_.size());
    for (std::size_t line = first_; line < last; ++line)
    {
        setColor(renderer, lines_[line].bright ? EDGE : TEXT);
        drawText(renderer, x, y, scale, lines_[line].text);
        y += step;
    }
}

std::string ScrollList::where() const
{
    if (lines_.size() <= page_)
    {
        return "";
    }
    const std::size_t last = std::min(first_ + page_, lines_.size());
    return "Lines " + std::to_string(first_ + 1) + " to " +
           std::to_string(last) + " of " + std::to_string(lines_.size());
}

std::size_t ScrollList::lastFirst() const
{
    return lines_.size() > page_ ? lines_.size() - page_ : 0;
}

}
