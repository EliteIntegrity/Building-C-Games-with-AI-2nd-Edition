// How a ButtonScreen takes presses and releases on its buttons, and how
// the deck picker lays out and draws the deck, as ButtonScreen.h says.
#include "ButtonScreen.h"
#include <algorithm>   // std::min, for the cards the picker shows
#include <cmath>       // std::floor, for a point in game units
#include <cstddef>     // std::size_t, for places in the deck
#include <SDL3/SDL.h>
#include "screen/Pictures.h"
#include "screen/table/Cards.h"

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

// From playtest 8, how the deck picker lays out a page of pairs: this many
// a row, each this big, room for two of the hand's cards, each 140 units
// across, with 10 between, and this far apart, across and down, in rows
// from the same height, which end above Back
constexpr int PAIR_COLUMNS = 4;
constexpr int PAIR_ROWS = 3;
constexpr int PAIR_WIDTH = 290;
constexpr int PAIR_HEIGHT = 152;
constexpr int PAIR_ACROSS = 24;
constexpr int PAIR_DOWN = 12;

static_assert(DeckPicker::PAIRS_A_PAGE == PAIR_COLUMNS * PAIR_ROWS,
              "A page of pairs is as many pairs as fit on it");

// How many of the deck's cards a page laid out this way shows
int cardsAPage(PickerPage page)
{
    return page == PickerPage::Pairs ? DeckPicker::PAIRS_A_PAGE
                                     : DeckPicker::CARDS_A_PAGE;
}

// Where the card at this place on the page goes on the deck picker, on a
// page laid out this way
draw::Box pickArea(int place, PickerPage page)
{
    const bool pairs = page == PickerPage::Pairs;
    const int columns = pairs ? PAIR_COLUMNS : PICK_COLUMNS;
    const int width = pairs ? PAIR_WIDTH : PICK_WIDTH;
    const int height = pairs ? PAIR_HEIGHT : PICK_HEIGHT;
    const int across = pairs ? PAIR_ACROSS : PICK_GAP;
    const int down = pairs ? PAIR_DOWN : PICK_GAP;
    const int wide = columns * width + (columns - 1) * across;
    const int left = (draw::SCREEN_WIDTH - wide) / 2;
    return draw::Box{left + place % columns * (width + across),
                     PICK_TOP + place / columns * (height + down), width,
                     height};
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

bool moveOf(const SDL_Event& event, draw::Point& point)
{
    if (event.type != SDL_EVENT_MOUSE_MOTION)
    {
        return false;
    }
    point = draw::Point{static_cast<int>(std::floor(event.motion.x)),
                        static_cast<int>(std::floor(event.motion.y))};
    return true;
}

Asked ButtonScreen::handle(const SDL_Event& event, const rules::Run& run)
{
    draw::Point point;
    if (moveOf(event, point))
    {
        this->point(point);
        return Asked{};
    }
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

void ButtonScreen::point(draw::Point point)
{
    presser_.point(point);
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

void ButtonScreen::leave()
{
    presser_.pointerGone();
}

void ButtonScreen::cancelPress()
{
    presser_.drop();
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

void drawFramedPage(draw::Canvas& canvas, const std::string& heading)
{
    // The title's painting, lit as the title is, and veiled as the card
    // table is under a fight's end, so the page reads over it
    constexpr draw::Color PAGE_VEIL = {0, 0, 0, 150};
    canvas.fillBox(draw::SCREEN, CAVE);
    canvas.drawPicture(std::string(TITLE_PICTURE), draw::SCREEN);
    canvas.lightScreen(rules::MAX_LIGHT - 2);
    canvas.fillBox(draw::SCREEN, PAGE_VEIL);
    table::drawFrame(canvas, PAGE_FRAME);
    drawHeading(canvas, heading, PAGE_HEADING_TOP, LIGHT);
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
                      int option, CardFace face, PickerPage page)
{
    open_ = true;
    heading_ = heading;
    choice_ = choice;
    option_ = option;
    face_ = face;
    layout_ = page;
    page_ = 0;
}

int DeckPicker::pageOf(const rules::Run& run) const
{
    const int deck = static_cast<int>(run.view().deck.size());
    const int last = deck > 0 ? (deck - 1) / cardsAPage(layout_) : 0;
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
    const int page = cardsAPage(layout_);
    const int first = pageOf(run) * page;
    const int shown = std::min(deck - first, page);
    for (int at = 0; at < shown; ++at)
    {
        all.push_back(Button{pickArea(at, layout_), "",
                             run.canApply(choice_(first + at, option_))});
    }
    all.push_back(Button{BACK_AREA, "Back"});
    if (deck > page)
    {
        all.push_back(Button{EARLIER_AREA, "Earlier Cards", first > 0});
        all.push_back(Button{MORE_AREA, "More Cards", first + shown < deck});
    }
    return all;
}

Asked DeckPicker::click(int place, const rules::Run& run)
{
    const int page = pageOf(run);
    const int first = page * cardsAPage(layout_);
    const int cards =
        std::min(static_cast<int>(run.view().deck.size()) - first,
                 cardsAPage(layout_));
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
        static_cast<std::size_t>(pageOf(run) * cardsAPage(layout_));
    const std::size_t cards =
        std::min(view.deck.size() - first,
                 static_cast<std::size_t>(cardsAPage(layout_)));
    for (std::size_t at = 0; at < cards; ++at)
    {
        // From Chapter 28, with the face the screen handed it, if it did
        const std::string& id = view.deck[first + at];
        const bool lifted = static_cast<int>(at) == pressed;
        if (face_ != nullptr)
        {
            face_(canvas, catalog, id, all[at].area, all[at].allowed, lifted);
        }
        else
        {
            drawSmallCard(canvas, catalog, id, all[at].area, all[at].allowed,
                          lifted, "");
        }
    }
    const std::vector<Button> rest(
        all.begin() + static_cast<std::ptrdiff_t>(cards), all.end());
    const int back = static_cast<int>(cards);
    drawButtons(canvas, rest, pressed >= back ? pressed - back : -1,
                pointer);
}

}
