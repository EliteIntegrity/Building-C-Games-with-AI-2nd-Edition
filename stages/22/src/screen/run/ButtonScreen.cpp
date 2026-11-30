// How a ButtonScreen takes presses and releases on its buttons, and how
// the deck picker lays out and draws the deck, as ButtonScreen.h says.
#include "ButtonScreen.h"
#include <algorithm>   // std::min, for the cards the picker shows
#include <cmath>       // std::floor, for a point in game units
#include <cstddef>     // std::size_t, for places in the deck
#include <SDL3/SDL.h>

namespace screen::run
{

namespace
{

// How the deck picker lays the deck out: this many cards a row, each this
// big, and from this height, in as many rows as fit above Back
constexpr int PICK_COLUMNS = 7;
constexpr int PICK_WIDTH = 158;
constexpr int PICK_HEIGHT = 112;
constexpr int PICK_GAP = 10;
constexpr int PICK_TOP = BODY_TOP + 72;
constexpr int PICK_ROWS = 4;

// Where Back goes, on the deck picker and the screens that have one, and
// from Chapter 22's review, where the picker's More Cards and Earlier
// Cards go, at the right of the same row
constexpr draw::Box BACK_AREA = {LEFT, 652, 220, 48};
constexpr draw::Box MORE_AREA = {RIGHT - 220, 652, 220, 48};
constexpr draw::Box EARLIER_AREA = {RIGHT - 2 * 220 - GAP, 652, 220, 48};

static_assert(DeckPicker::CARDS_A_PAGE == PICK_COLUMNS * PICK_ROWS,
              "A page of the deck picker is as many cards as fit on it");

// Where the card at this place in the deck goes on the deck picker
draw::Box pickArea(int place)
{
    const int across = PICK_COLUMNS * PICK_WIDTH +
                       (PICK_COLUMNS - 1) * PICK_GAP;
    const int left = (draw::SCREEN_WIDTH - across) / 2;
    const int column = place % PICK_COLUMNS;
    const int row = place / PICK_COLUMNS;
    return draw::Box{left + column * (PICK_WIDTH + PICK_GAP),
                     PICK_TOP + row * (PICK_HEIGHT + PICK_GAP), PICK_WIDTH,
                     PICK_HEIGHT};
}

}

bool pointOf(const SDL_Event& event, draw::Point& point, bool& down)
{
    const bool pressed = event.type == SDL_EVENT_MOUSE_BUTTON_DOWN;
    const bool released = event.type == SDL_EVENT_MOUSE_BUTTON_UP;
    if ((!pressed && !released) || event.button.button != SDL_BUTTON_LEFT)
    {
        return false;
    }
    point = draw::Point{static_cast<int>(std::floor(event.button.x)),
                        static_cast<int>(std::floor(event.button.y))};
    down = pressed;
    return true;
}

bool followPointer(const SDL_Event& event, Presser& presser)
{
    switch (event.type)
    {
    case SDL_EVENT_MOUSE_MOTION:
        presser.point({static_cast<int>(std::floor(event.motion.x)),
                       static_cast<int>(std::floor(event.motion.y))});
        return true;
    case SDL_EVENT_WINDOW_MOUSE_LEAVE:
        presser.pointerGone();
        return true;
    case SDL_EVENT_MOUSE_BUTTON_UP:
        // A finger that lifts points at nothing, as a mouse still would
        if (event.button.which == SDL_TOUCH_MOUSEID)
        {
            presser.pointerGone();
        }
        return false;
    default:
        return false;
    }
}

Asked ButtonScreen::handle(const SDL_Event& event, const rules::Run& run)
{
    draw::Point point;
    bool down = false;
    if (followPointer(event, presser_) || !pointOf(event, point, down))
    {
        return Asked{};
    }
    if (down)
    {
        press(point, run);
        return Asked{};
    }
    return release(point, run);
}

void ButtonScreen::press(draw::Point point, const rules::Run& run)
{
    presser_.press(buttons(run), point);
}

Asked ButtonScreen::release(draw::Point point, const rules::Run& run)
{
    const int clicked = presser_.release(buttons(run), point);
    if (clicked < 0)
    {
        return Asked{};
    }
    sound().play(sound::Cue::UiClick);
    return click(clicked, run);
}

void ButtonScreen::reset()
{
    presser_.drop();
}

int ButtonScreen::pressed() const
{
    return presser_.pressed();
}

std::optional<draw::Point> ButtonScreen::pointer() const
{
    return presser_.pointer();
}

Asked chose(const rules::Choice& choice)
{
    return Asked{Asked::Kind::Choose, choice};
}

void drawProblem(draw::Canvas& canvas, const std::string& problem)
{
    if (problem.empty())
    {
        return;
    }
    const int tiny = canvas.lineHeight(draw::TextSize::Tiny);
    const draw::Box strip = {0, draw::SCREEN_HEIGHT - tiny - 8,
                             draw::SCREEN_WIDTH, tiny + 8};
    canvas.fillBox(strip, PANEL);
    canvas.drawText(problem,
                    draw::Box{LEFT, strip.y + 4, RIGHT - LEFT, tiny},
                    draw::TextSize::Tiny, draw::Align::Center, DAMAGE,
                    draw::Weight::Light);
}

std::vector<rules::Event> sinceMoved(const std::vector<rules::Event>& events)
{
    std::size_t from = 0;
    for (std::size_t event = 0; event < events.size(); ++event)
    {
        if (events[event].kind == rules::EventKind::Moved)
        {
            from = event + 1;
        }
    }
    std::vector<rules::Event> own;
    for (std::size_t event = from; event < events.size(); ++event)
    {
        if (events[event].kind >= rules::EventKind::RunStarted)
        {
            own.push_back(events[event]);
        }
    }
    return own;
}

void DeckPicker::open(const std::string& heading, DeckChoice choice,
                      int option, bool mending)
{
    open_ = true;
    heading_ = heading;
    choice_ = choice;
    option_ = option;
    mending_ = mending;
    page_ = 0;
}

int DeckPicker::pageOf(const rules::Run& run) const
{
    const int deck = static_cast<int>(run.view().deck.size());
    const int last = deck > 0 ? (deck - 1) / CARDS_A_PAGE : 0;
    return std::min(page_, last);
}

void DeckPicker::close()
{
    open_ = false;
}

bool DeckPicker::isOpen() const
{
    return open_;
}

std::vector<Button> DeckPicker::buttons(const rules::Run& run) const
{
    std::vector<Button> all;
    const int deck = static_cast<int>(run.view().deck.size());
    const int first = pageOf(run) * CARDS_A_PAGE;
    const int shown = std::min(deck - first, CARDS_A_PAGE);
    for (int at = 0; at < shown; ++at)
    {
        all.push_back(Button{pickArea(at), "",
                             run.canApply(choice_(first + at, option_))});
    }
    all.push_back(Button{BACK_AREA, "Back"});
    if (deck > CARDS_A_PAGE)
    {
        all.push_back(Button{EARLIER_AREA, "Earlier Cards", first > 0});
        all.push_back(Button{MORE_AREA, "More Cards", first + shown < deck});
    }
    return all;
}

Asked DeckPicker::click(int place, const rules::Run& run)
{
    const int page = pageOf(run);
    const int first = page * CARDS_A_PAGE;
    const int cards = std::min(
        static_cast<int>(run.view().deck.size()) - first, CARDS_A_PAGE);
    if (place < cards)
    {
        return chose(choice_(first + place, option_));
    }
    if (place == cards)
    {
        close();
        return Asked{};
    }
    page_ = place == cards + 1 ? page - 1 : page + 1;
    return Asked{};
}

void DeckPicker::draw(draw::Canvas& canvas, const rules::Run& run,
                      const rules::Catalog& catalog, int pressed,
                      std::optional<draw::Point> pointer) const
{
    const rules::RunView view = run.view();
    drawHeading(canvas, heading_, BODY_TOP);
    const std::vector<Button> all = buttons(run);
    const std::size_t first =
        static_cast<std::size_t>(pageOf(run) * CARDS_A_PAGE);
    const std::size_t cards =
        std::min(view.deck.size() - first,
                 static_cast<std::size_t>(CARDS_A_PAGE));
    for (std::size_t at = 0; at < cards; ++at)
    {
        // Mending says what each card that can be mended becomes
        const std::string& id = view.deck[first + at];
        const rules::CardDef* def = catalog.findCard(id);
        const std::string caption =
            mending_ && all[at].allowed && def != nullptr
                ? "To " + cardName(catalog, def->mended)
                : "";
        drawSmallCard(canvas, catalog, id, all[at].area, all[at].allowed,
                      static_cast<int>(at) == pressed, caption);
    }
    const std::vector<Button> rest(
        all.begin() + static_cast<std::ptrdiff_t>(cards), all.end());
    const int back = static_cast<int>(cards);
    drawButtons(canvas, rest, pressed >= back ? pressed - back : -1,
                pointer);
}

}
