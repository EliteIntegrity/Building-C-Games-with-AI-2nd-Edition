#include "ProblemList.h"
#include <algorithm>   // std::clamp and std::min, to keep the list in range
#include <cstddef>     // std::ptrdiff_t, for moving back up the list
#include <utility>     // std::move, to keep the heading
#include "DebugDraw.h"

namespace game
{

namespace
{

// How far a problem's lines after its first are set in, so the start of
// each problem stands out
const std::string INDENT = "    ";

// How many lines the list moves for each step the mouse wheel turns
constexpr int WHEEL_LINES = 3;

}

ProblemList::ProblemList(std::string heading, const std::string& note,
                         const std::vector<std::string>& problems)
    : heading_(std::move(heading)), note_(wrapText(note, PAGE_CHARACTERS))
{
    for (const std::string& problem : problems)
    {
        const std::vector<std::string> wrapped =
            wrapText(problem, PAGE_CHARACTERS - INDENT.size());
        for (std::size_t line = 0; line < wrapped.size(); ++line)
        {
            lines_.push_back(line == 0 ? wrapped[line]
                                       : INDENT + wrapped[line]);
        }
    }
}

const char* ProblemList::title() const
{
    return "Wickdown";
}

bool ProblemList::handle(const SDL_Event& event)
{
    const int page = static_cast<int>(linesShown());
    switch (event.type)
    {
    case SDL_EVENT_KEY_DOWN:
        switch (event.key.key)
        {
        case SDLK_ESCAPE:
            return false;
        case SDLK_UP:
            scroll(-1);
            break;
        case SDLK_DOWN:
            scroll(1);
            break;
        case SDLK_PAGEUP:
            scroll(-page);
            break;
        case SDLK_PAGEDOWN:
            scroll(page);
            break;
        default:
            break;
        }
        break;

    case SDL_EVENT_MOUSE_WHEEL:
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
        break;
    }

    default:
        break;
    }
    return true;
}

void ProblemList::draw(SDL_Renderer* renderer)
{
    drawTitle(renderer, heading_);
    float y = PAGE_TOP;
    for (const std::string& line : note_)
    {
        drawLine(renderer, y, line, true);
        y += LINE_HEIGHT;
    }

    const std::size_t shown = linesShown();
    const std::size_t last = std::min(first_ + shown, lines_.size());
    y = listTop();
    for (std::size_t line = first_; line < last; ++line)
    {
        drawLine(renderer, y, lines_[line], false);
        y += LINE_HEIGHT;
    }

    // When the list doesn't all fit, its last line says which lines show
    if (shown < lines_.size())
    {
        drawLine(renderer, PAGE_BOTTOM - LINE_HEIGHT,
                 "Lines " + std::to_string(first_ + 1) + " to " +
                     std::to_string(last) + " of " +
                     std::to_string(lines_.size()) +
                     ". The mouse wheel and the arrow keys scroll them",
                 true);
    }
}

float ProblemList::listTop() const
{
    // A blank line comes between the note and the list
    return PAGE_TOP + static_cast<float>(note_.size() + 1) * LINE_HEIGHT;
}

std::size_t ProblemList::linesShown() const
{
    const auto room =
        static_cast<std::size_t>((PAGE_BOTTOM - listTop()) / LINE_HEIGHT);
    if (lines_.size() <= room)
    {
        return room;
    }

    // A line is kept to say which lines show
    return room > 1 ? room - 1 : 1;
}

void ProblemList::scroll(int lines)
{
    // The first line shown is never past the first of the last page
    const std::size_t shown = linesShown();
    const std::size_t lastFirst =
        lines_.size() > shown ? lines_.size() - shown : 0;
    const std::ptrdiff_t moved = static_cast<std::ptrdiff_t>(first_) + lines;
    const std::ptrdiff_t kept = std::clamp<std::ptrdiff_t>(
        moved, 0, static_cast<std::ptrdiff_t>(lastFirst));
    first_ = static_cast<std::size_t>(kept);
}

}
