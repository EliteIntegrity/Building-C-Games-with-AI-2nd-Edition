// How the expedition log's screen draws itself and takes clicks, as
// ExpeditionsScreen.h says.
#include "ExpeditionsScreen.h"
#include <algorithm>   // std::clamp and std::min, for the pages
#include <cstddef>     // std::size_t, for places in the log
#include <utility>     // std::pair, for a card and how many
#include "EndScreens.h"
#include "screen/Palette.h"
#include "words/Words.h"

// From Chapter 30, the expedition log: a framed page over the title's
// painting, as the settings' is, listing the expeditions a page at a time,
// or one opened, at the book's text sizes

namespace screen::run
{

namespace
{

// Where the line under the heading goes, the list's rows, and how far in
// from a row's edge its words start
constexpr int COUNT_TOP = 116;
constexpr int ROWS_TOP = 160;
constexpr int ROW_HEIGHT = 40;
constexpr int ROW_LEFT = 184;
constexpr int ROW_WIDTH = 912;
constexpr int ROW_INSET = 16;

// Where the buttons go, under it all, and how big they are
constexpr int BUTTON_TOP = 600;
constexpr int BUTTON_WIDTH = 200;
constexpr int BUTTON_HEIGHT = 56;

// Where an expedition opened says its line and version, and its deck's and
// its finds' columns, and the space between their lines
constexpr int OPENED_LINE_TOP = 112;
constexpr int OPENED_VERSION_TOP = 150;
constexpr int DECK_TOP = 196;
constexpr int DECK_COLUMNS = 4;
constexpr int FIND_COLUMNS = 3;
constexpr int SECTION_GAP = 16;
constexpr int LINE_GAP = 4;

// What the list's line says with none, and how wide it wraps
constexpr int NONE_WIDTH = 880;

// The places among the buttons of Back, and on the list, of Previous, Next
// and the first expedition on the page
constexpr int BACK = 0;
constexpr int PREVIOUS = 1;
constexpr int NEXT = 2;
constexpr int FIRST_ROW = 3;

// How many pages a list of this many has: one, even for none
int pagesOf(std::size_t count)
{
    const int all = static_cast<int>(count);
    return std::max(1, (all + EXPEDITIONS_A_PAGE - 1) / EXPEDITIONS_A_PAGE);
}

// The button this many steps from Back, which is in the middle of the page
draw::Box buttonArea(int step)
{
    const int middle = PAGE_FRAME.x + PAGE_FRAME.width / 2;
    return {middle - BUTTON_WIDTH / 2 + step * (BUTTON_WIDTH + 16),
            BUTTON_TOP, BUTTON_WIDTH, BUTTON_HEIGHT};
}

// The list's row at this place on its page, from the top
draw::Box rowBox(int row)
{
    return {ROW_LEFT, ROWS_TOP + row * ROW_HEIGHT, ROW_WIDTH, ROW_HEIGHT};
}

// The size this text fits at, in this width: Small, or Tiny if it doesn't
draw::TextSize fitted(const draw::Canvas& canvas, const std::string& text,
                      int width)
{
    return canvas.lineWidth(text, draw::TextSize::Small,
                            draw::Weight::Light) <= width
               ? draw::TextSize::Small
               : draw::TextSize::Tiny;
}

// Draws these lines in columns this many across, from this top, each in
// its own color, and returns the height they took
int drawColumns(draw::Canvas& canvas,
                const std::vector<std::pair<std::string, draw::Color>>& lines,
                int columns, int top)
{
    const int width = ROW_WIDTH / columns;
    const int step = canvas.lineHeight(draw::TextSize::Small) + LINE_GAP;
    for (std::size_t place = 0; place < lines.size(); ++place)
    {
        const int column = static_cast<int>(place) % columns;
        const int row = static_cast<int>(place) / columns;
        const draw::Box box = {ROW_LEFT + column * width, top + row * step,
                               width - 8, step};
        canvas.drawText(lines[place].first, box,
                        fitted(canvas, lines[place].first, box.width),
                        draw::Align::Left, lines[place].second,
                        draw::Weight::Light);
    }
    const int rows =
        (static_cast<int>(lines.size()) + columns - 1) / columns;
    return rows * step;
}

}

std::string expeditionLine(const Expedition& expedition)
{
    const std::string seed = "Seed " + std::to_string(expedition.seed) + ": ";
    const std::string ended = expedition.won ? "won" : "lost";
    if (expedition.level > rules::LEVELS)
    {
        return seed + ended + " at the bottom of the cave";
    }
    return seed + ended + " on level " + std::to_string(expedition.level) +
           ", " + words::zoneName(expedition.level);
}

ExpeditionsScreen::ExpeditionsScreen(const rules::Catalog& catalog)
    : catalog_(catalog)
{
}

void ExpeditionsScreen::reset()
{
    presser_.drop();
    page_ = 0;
    opened_ = -1;
}

void ExpeditionsScreen::press(draw::Point point,
                              const std::vector<Expedition>& log)
{
    presser_.press(buttons(log), point);
}

void ExpeditionsScreen::point(draw::Point point)
{
    presser_.point(point);
}

Asked ExpeditionsScreen::release(draw::Point point,
                                 const std::vector<Expedition>& log)
{
    const int clicked = presser_.release(buttons(log), point);
    if (clicked < 0)
    {
        return Asked{};
    }
    sound().play(sound::Cue::UiClick);
    if (clicked == BACK)
    {
        return escape();
    }
    page_ = shownPage(log);
    if (clicked == PREVIOUS)
    {
        --page_;
    }
    else if (clicked == NEXT)
    {
        ++page_;
    }
    else
    {
        opened_ = page_ * EXPEDITIONS_A_PAGE + clicked - FIRST_ROW;
    }
    return Asked{};
}

void ExpeditionsScreen::leave()
{
    presser_.pointerGone();
}

void ExpeditionsScreen::cancelPress()
{
    presser_.drop();
}

Asked ExpeditionsScreen::escape()
{
    presser_.drop();
    if (opened_ >= 0)
    {
        opened_ = -1;
        return Asked{};
    }
    return Asked{Asked::Kind::Title};
}

void ExpeditionsScreen::draw(draw::Canvas& canvas,
                             const std::vector<Expedition>& log) const
{
    drawFramedPage(canvas, EXPEDITION_LOG);
    const int opened = shownOpened(log);
    if (opened >= 0)
    {
        drawOpened(canvas, log[static_cast<std::size_t>(opened)]);
    }
    else
    {
        drawList(canvas, log);
    }

    // Its buttons, as every button is drawn; the list's rows are drawn
    // with the list, as lines
    const std::vector<Button> all = buttons(log);
    const std::size_t shown = opened >= 0 ? 1 : FIRST_ROW;
    const std::vector<Button> row(all.begin(),
                                  all.begin() +
                                      static_cast<std::ptrdiff_t>(shown));
    drawButtons(canvas, row, presser_.pressed(), presser_.pointer());
}

std::vector<Button> ExpeditionsScreen::buttons(
    const std::vector<Expedition>& log) const
{
    std::vector<Button> all = {Button{buttonArea(0), EXPEDITIONS_BACK}};
    if (shownOpened(log) >= 0)
    {
        return all;
    }
    const int page = shownPage(log);
    all.push_back(
        Button{buttonArea(-1), EXPEDITIONS_PREVIOUS, page > 0});
    all.push_back(Button{buttonArea(1), EXPEDITIONS_NEXT,
                         page + 1 < pagesOf(log.size())});
    const int first = page * EXPEDITIONS_A_PAGE;
    const int last = std::min(static_cast<int>(log.size()),
                              first + EXPEDITIONS_A_PAGE);
    for (int place = first; place < last; ++place)
    {
        all.push_back(Button{
            rowBox(place - first),
            expeditionLine(log[static_cast<std::size_t>(place)])});
    }
    return all;
}

int ExpeditionsScreen::shownPage(const std::vector<Expedition>& log) const
{
    return std::clamp(page_, 0, pagesOf(log.size()) - 1);
}

int ExpeditionsScreen::shownOpened(const std::vector<Expedition>& log) const
{
    return opened_ >= 0 && static_cast<std::size_t>(opened_) < log.size()
               ? opened_
               : -1;
}

void ExpeditionsScreen::drawList(draw::Canvas& canvas,
                                 const std::vector<Expedition>& log) const
{
    const int small = canvas.lineHeight(draw::TextSize::Small);
    if (log.empty())
    {
        // Said at a size a phone can read, wrapped, each line in the middle
        const int step = canvas.lineHeight(draw::TextSize::Medium);
        const std::vector<std::string> lines = canvas.wrapText(
            NO_EXPEDITIONS, NONE_WIDTH, draw::TextSize::Medium,
            draw::Weight::Light);
        const int height = step * static_cast<int>(lines.size());
        int top = (ROWS_TOP + BUTTON_TOP - height) / 2;
        for (const std::string& line : lines)
        {
            canvas.drawText(line,
                            draw::Box{PAGE_FRAME.x, top, PAGE_FRAME.width,
                                      step},
                            draw::TextSize::Medium, draw::Align::Center,
                            TEXT, draw::Weight::Light);
            top += step;
        }
        return;
    }
    const int pages = pagesOf(log.size());
    const std::string count =
        std::to_string(log.size()) +
        (log.size() == 1 ? " expedition" : " expeditions, newest first") +
        (pages > 1 ? ": page " + std::to_string(shownPage(log) + 1) +
                         " of " + std::to_string(pages)
                   : "");
    canvas.drawText(count,
                    draw::Box{PAGE_FRAME.x, COUNT_TOP, PAGE_FRAME.width,
                              small},
                    draw::TextSize::Small, draw::Align::Center, DIM,
                    draw::Weight::Light);

    // Each row a line, as the Field Journal's list is: lit as it's pointed
    // at, pushed in as it's pressed, with a line under it, and a won
    // expedition's words in health's green
    const std::vector<Button> all = buttons(log);
    const int first = shownPage(log) * EXPEDITIONS_A_PAGE;
    for (std::size_t place = FIRST_ROW; place < all.size(); ++place)
    {
        const Button& row = all[place];
        const bool pressed = presser_.pressed() == static_cast<int>(place);
        const bool pointed = presser_.pressed() < 0 &&
                             presser_.pointer().has_value() &&
                             row.area.contains(*presser_.pointer());
        if (pressed || pointed)
        {
            canvas.fillBox(row.area, pressed ? LEATHER_SPENT : LEATHER_DARK);
        }
        canvas.drawLine(
            draw::Point{row.area.x, row.area.y + row.area.height - 1},
            draw::Point{row.area.x + row.area.width,
                        row.area.y + row.area.height - 1},
            PANEL_EDGE, 1);
        const auto at = static_cast<std::size_t>(first) + place - FIRST_ROW;
        const draw::Box words = {row.area.x + ROW_INSET, row.area.y,
                                 row.area.width - 2 * ROW_INSET,
                                 row.area.height};
        const draw::TextSize size =
            canvas.lineWidth(row.label, draw::TextSize::Medium,
                             draw::Weight::Light) <= words.width
                ? draw::TextSize::Medium
                : draw::TextSize::Small;
        canvas.drawText(row.label, words, size, draw::Align::Left,
                        log[at].won ? HEALING : (pointed ? LIGHT : TEXT),
                        draw::Weight::Light);
    }
}

void ExpeditionsScreen::drawOpened(draw::Canvas& canvas,
                                   const Expedition& expedition) const
{
    const int medium = canvas.lineHeight(draw::TextSize::Medium);
    const int small = canvas.lineHeight(draw::TextSize::Small);
    canvas.drawText(expeditionLine(expedition),
                    draw::Box{PAGE_FRAME.x, OPENED_LINE_TOP, PAGE_FRAME.width,
                              medium},
                    draw::TextSize::Medium, draw::Align::Center,
                    expedition.won ? HEALING : TEXT, draw::Weight::SemiBold);
    canvas.drawText("Played with version " + expedition.version,
                    draw::Box{PAGE_FRAME.x, OPENED_VERSION_TOP,
                              PAGE_FRAME.width, small},
                    draw::TextSize::Small, draw::Align::Center, DIM,
                    draw::Weight::Light);

    // The deck, each card once, in the order the deck first has it, with
    // how many of it there are
    std::vector<std::pair<std::string, int>> counted;
    for (const std::string& id : expedition.deck)
    {
        auto found = std::find_if(counted.begin(), counted.end(),
                                  [&](const auto& one)
                                  { return one.first == id; });
        if (found == counted.end())
        {
            counted.emplace_back(id, 1);
        }
        else
        {
            ++found->second;
        }
    }
    const std::size_t cards = expedition.deck.size();
    int top = DECK_TOP;
    canvas.drawText("Deck, " + std::to_string(cards) +
                        (cards == 1 ? " card" : " cards"),
                    draw::Box{ROW_LEFT, top, ROW_WIDTH, medium},
                    draw::TextSize::Medium, draw::Align::Left, BRASS,
                    draw::Weight::SemiBold);
    top += medium + LINE_GAP;
    std::vector<std::pair<std::string, draw::Color>> lines;
    for (const auto& [id, count] : counted)
    {
        lines.emplace_back(
            cardName(catalog_, id) + " x" + std::to_string(count), TEXT);
    }
    top += drawColumns(canvas, lines, DECK_COLUMNS, top) + SECTION_GAP;

    // The finds, a broken one dim
    canvas.drawText("Finds", draw::Box{ROW_LEFT, top, ROW_WIDTH, medium},
                    draw::TextSize::Medium, draw::Align::Left, FIND,
                    draw::Weight::SemiBold);
    top += medium + LINE_GAP;
    lines.clear();
    for (const rules::Find& find : expedition.finds)
    {
        lines.emplace_back(findName(catalog_, find.id) +
                               (find.broken ? " (broken)" : ""),
                           find.broken ? DIM : FIND);
    }
    if (lines.empty())
    {
        lines.emplace_back("None", DIM);
    }
    drawColumns(canvas, lines, FIND_COLUMNS, top);
}

}
