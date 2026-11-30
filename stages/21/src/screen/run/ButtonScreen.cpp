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

// Where Back goes, on the deck picker and the screens that have one
constexpr draw::Box BACK_AREA = {LEFT, 652, 220, 48};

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

Asked ButtonScreen::handle(const SDL_Event& event, const rules::Run& run)
{
    draw::Point point;
    bool down = false;
    if (!pointOf(event, point, down))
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

Asked chose(const rules::Choice& choice)
{
    return Asked{Asked::Kind::Choose, choice};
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
    const int shown = std::min(static_cast<int>(run.view().deck.size()),
                               PICK_COLUMNS * PICK_ROWS);
    for (int card = 0; card < shown; ++card)
    {
        all.push_back(Button{pickArea(card), "",
                             run.canApply(choice_(card, option_))});
    }
    all.push_back(Button{BACK_AREA, "Back"});
    return all;
}

Asked DeckPicker::click(int place, const rules::Run& run)
{
    const int cards = static_cast<int>(buttons(run).size()) - 1;
    if (place >= cards)
    {
        close();
        return Asked{};
    }
    return chose(choice_(place, option_));
}

void DeckPicker::draw(draw::Canvas& canvas, const rules::Run& run,
                      const rules::Catalog& catalog, int pressed) const
{
    const rules::RunView view = run.view();
    drawHeading(canvas, heading_, BODY_TOP);
    const std::vector<Button> all = buttons(run);
    for (std::size_t card = 0; card + 1 < all.size(); ++card)
    {
        // Mending says what each card that can be mended becomes
        const rules::CardDef* def = catalog.findCard(view.deck[card]);
        const std::string caption =
            mending_ && all[card].allowed && def != nullptr
                ? "To " + cardName(catalog, def->mended)
                : "";
        drawSmallCard(canvas, catalog, view.deck[card], all[card].area,
                      all[card].allowed, static_cast<int>(card) == pressed,
                      caption);
    }
    drawButtons(canvas, {all.back()},
                pressed == static_cast<int>(all.size()) - 1 ? 0 : -1);
}

}
