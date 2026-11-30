// How the list of problems wraps, draws and scrolls them, as
// ProblemList.h says.
#include "ProblemList.h"
#include <algorithm>   // std::clamp and std::min, to keep the list in range
#include <cstddef>     // std::ptrdiff_t, for moving back up the list
#include <utility>     // std::move, to keep the heading
#include <SDL3/SDL.h>
#include "DebugDraw.h"

namespace screen::debug
{

namespace
{

// How far a problem's lines after its first are set in, so the start of
// each problem stands out
const std::string INDENT = "    ";

// How many lines the list moves for each step the mouse wheel turns
constexpr int WHEEL_LINES = 3;

}

ProblemList::ProblemList(const draw::Canvas& canvas, std::string heading,
                         const std::string& note,
                         const std::vector<std::string>& problems)
    : heading_(std::move(heading)),
      note_(canvas.wrapText(note, PAGE_WIDTH, draw::TextSize::Small,
                            draw::Weight::Light))
{
    const int indent =
        canvas.lineWidth(INDENT, draw::TextSize::Small, draw::Weight::Light);
    for (const std::string& problem : problems)
    {
        const std::vector<std::string> wrapped =
            canvas.wrapText(problem, PAGE_WIDTH - indent,
                            draw::TextSize::Small, draw::Weight::Light);
        for (std::size_t line = 0; line < wrapped.size(); ++line)
        {
            lines_.push_back(line == 0 ? wrapped[line]
                                       : INDENT + wrapped[line]);
        }
    }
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

void ProblemList::leave()
{
}

void ProblemList::cancelPress()
{
}

void ProblemList::draw(draw::Canvas& canvas) const
{
    canvas.fillBox(draw::SCREEN, CAVE);
    drawTitle(canvas, heading_);
    int y = PAGE_TOP;
    for (const std::string& line : note_)
    {
        drawLine(canvas, y, line, true);
        y += LINE_HEIGHT;
    }

    const std::size_t shown = linesShown();
    const std::size_t last = std::min(first_ + shown, lines_.size());
    y = listTop();
    for (std::size_t line = first_; line < last; ++line)
    {
        drawLine(canvas, y, lines_[line], false);
        y += LINE_HEIGHT;
    }

    // When the list doesn't all fit, its last line says which lines show
    if (shown < lines_.size())
    {
        drawLine(canvas, PAGE_BOTTOM - LINE_HEIGHT,
                 "Lines " + std::to_string(first_ + 1) + " to " +
                     std::to_string(last) + " of " +
                     std::to_string(lines_.size()) +
                     ". The mouse wheel and the arrow keys scroll them",
                 true);
    }
}

int ProblemList::listTop() const
{
    // A blank line comes between the note and the list
    return PAGE_TOP + static_cast<int>(note_.size() + 1) * LINE_HEIGHT;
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

std::string problemNote(const std::string& folder, const Device& device)
{
    // Where the game can quit, its data files are the computer's own, in
    // the folder, and Escape closes it, to be started again
    if (device.canQuit)
    {
        return "The data files are in " + folder +
               ". Fix the problems, and start the game again. Escape "
               "closes it.";
    }

    // A page can't quit, and its Escape closes nothing, and the folder the
    // game reads them from is in the page's own files, which no one sees,
    // so it says where they're served from, and to reload the page
    return "The data files are in the page's data folder. Fix the "
           "problems there, and reload the page.";
}

}
