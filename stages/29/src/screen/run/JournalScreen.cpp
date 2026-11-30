// How the Field Journal's screen draws its pages and its list of the
// enemies met, and takes clicks, as JournalScreen.h says, from Chapter 28.
#include "JournalScreen.h"
#include <algorithm>   // std::min and std::max, to keep the page in range
#include <cstddef>     // std::size_t, for places among the pages
#include "rules/Effect.h"
#include "rules/Enemy.h"
#include "screen/Palette.h"
#include "screen/Pictures.h"
#include "words/Words.h"

namespace screen::run
{

namespace
{

// Where the screen goes: the heading, with the page's place under it, and
// from the look survey, the list of the enemies met down the left, as tall
// as the page and its buttons together, with the page beside it in a
// panel, the enemy's painting on its left, at its own square shape, and
// its name and the moves seen to the right of it, a gap away
constexpr int HEADING_TOP = 20;
constexpr int COUNT_TOP = 92;
constexpr int PAGE_TOP = 128;
constexpr int PAGE_HEIGHT = 476;
constexpr draw::Box LIST_AREA = {LEFT, PAGE_TOP, 280, 556};
constexpr int PAGE_LEFT = LIST_AREA.x + LIST_AREA.width + GAP;
constexpr draw::Box PAGE_AREA = {PAGE_LEFT, PAGE_TOP, RIGHT - PAGE_LEFT,
                                 PAGE_HEIGHT};
constexpr int INSET = 24;
constexpr int PAINTING_SIZE = PAGE_AREA.height - 2 * INSET;
constexpr draw::Box PAINTING_AREA = {PAGE_AREA.x + INSET, PAGE_AREA.y + INSET,
                                     PAINTING_SIZE, PAINTING_SIZE};
constexpr int WORDS_GAP = 32;
constexpr int WORDS_LEFT = PAINTING_AREA.x + PAINTING_SIZE + WORDS_GAP;
constexpr int WORDS_WIDTH = PAGE_AREA.x + PAGE_AREA.width - INSET -
                            WORDS_LEFT;
constexpr int WORDS_BOTTOM = PAGE_AREA.y + PAGE_AREA.height - INSET;

// With nothing met there's no list, and the page goes across the screen,
// with what the journal says then in its middle, wrapped to this width
constexpr draw::Box EMPTY_AREA = {LEFT, PAGE_TOP, RIGHT - LEFT, PAGE_HEIGHT};
constexpr int NOTHING_MET_WIDTH = 1040;

// The space between one move and the next, and under the enemy's name
constexpr int MOVE_GAP = 12;

// The list's rows: each tall enough for a finger to pick on a phone, as
// many as fit inside the list's edges, from the top of the first, and how
// far in from a row's edges its name starts
constexpr int ROW_HEIGHT = 40;
constexpr int LIST_INSET = 8;
constexpr int LIST_ROWS = (LIST_AREA.height - 2 * LIST_INSET) / ROW_HEIGHT;
constexpr int ROWS_TOP =
    LIST_AREA.y + (LIST_AREA.height - LIST_ROWS * ROW_HEIGHT) / 2;
constexpr int NAME_INSET = 10;

// The buttons, in a row under the page: Previous, Back and Next, from the
// left, so Previous and Next are where a book's pages turn
constexpr int BUTTON_TOP = 628;
constexpr int BUTTON_WIDTH = 200;
constexpr int BUTTON_HEIGHT = 56;

// The places of the buttons among buttons(), and of the first name in the
// list after them
constexpr int PREVIOUS = 0;
constexpr int NEXT = 1;
constexpr int BACK = 2;
constexpr int FIRST_NAME = 3;

// Where the button this many steps from Back goes, in the row under this
// page: Previous at -1, Back at 0 and Next at 1
draw::Box buttonArea(const draw::Box& page, int step)
{
    const int middle = page.x + page.width / 2;
    return {middle - BUTTON_WIDTH / 2 + step * (BUTTON_WIDTH + GAP),
            BUTTON_TOP, BUTTON_WIDTH, BUTTON_HEIGHT};
}

// How many names the list shows at once, of this many: all of them, when
// they fit, or else a row fewer than fit, leaving its last for the note
int namesShown(int count)
{
    return count <= LIST_ROWS ? LIST_ROWS : LIST_ROWS - 1;
}

// The place among this many of the first name the list shows, with the
// page at this place shown: the part of the list that holds it, as the
// list is cut into parts from the first
int firstShown(int count, int page)
{
    const int names = namesShown(count);
    return page / names * names;
}

// The list's row at this place, from the top
draw::Box rowBox(int row)
{
    return {LIST_AREA.x + LIST_INSET, ROWS_TOP + row * ROW_HEIGHT,
            LIST_AREA.width - 2 * LIST_INSET, ROW_HEIGHT};
}

// The lines of a move's name, a colon and a space, in its kind's color, and
// its words, wrapped to the words' width at this size
std::vector<std::vector<draw::Span>> moveLines(const draw::Canvas& canvas,
                                              const rules::MoveDef& move,
                                              draw::TextSize size)
{
    const std::vector<draw::Span> spans = {
        draw::Span{move.name + ": ", colorOf(move.kind),
                   draw::Weight::SemiBold},
        draw::Span{words::moveWords(move), TEXT, draw::Weight::Light}};
    return canvas.wrapSpans(spans, WORDS_WIDTH, size);
}

// How tall these moves' lines are at this size, with a gap after each
int movesHeight(const draw::Canvas& canvas,
                const std::vector<const rules::MoveDef*>& moves,
                draw::TextSize size)
{
    int height = 0;
    for (const rules::MoveDef* move : moves)
    {
        height += static_cast<int>(moveLines(canvas, *move, size).size()) *
                      canvas.lineHeight(size) +
                  MOVE_GAP;
    }
    return height;
}

}

JournalScreen::JournalScreen(const rules::Catalog& catalog)
    : catalog_(catalog)
{
}

void JournalScreen::reset()
{
    page_ = 0;
    presser_.drop();
}

void JournalScreen::press(draw::Point point, const words::Journal& journal)
{
    presser_.press(buttons(pages(journal)), point);
}

void JournalScreen::point(draw::Point point)
{
    presser_.point(point);
}

Asked JournalScreen::release(draw::Point point,
                             const words::Journal& journal)
{
    const std::vector<const words::JournalEntry*> shown = pages(journal);
    const int count = static_cast<int>(shown.size());
    const int clicked = presser_.release(buttons(shown), point);
    if (clicked < 0)
    {
        return Asked{};
    }
    sound().play(sound::Cue::UiClick);
    if (clicked == BACK)
    {
        return Asked{Asked::Kind::Title};
    }
    const int page = shownPage(count);
    if (clicked >= FIRST_NAME)
    {
        page_ = firstShown(count, page) + clicked - FIRST_NAME;
        return Asked{};
    }
    const int step = clicked == NEXT ? 1 : -1;
    page_ = std::max(0, std::min(page + step, count - 1));
    return Asked{};
}

void JournalScreen::leave()
{
    presser_.pointerGone();
}

void JournalScreen::cancelPress()
{
    presser_.drop();
}

Asked JournalScreen::escape()
{
    presser_.drop();
    return Asked{Asked::Kind::Title};
}

void JournalScreen::draw(draw::Canvas& canvas,
                         const words::Journal& journal) const
{
    // The cave, lit as the title is, behind the list and a page of the
    // journal
    canvas.fillBox(draw::SCREEN, CAVE);
    const std::vector<const words::JournalEntry*> shown = pages(journal);
    const int count = static_cast<int>(shown.size());
    const int page = shownPage(count);
    if (count > 0)
    {
        canvas.fillBox(LIST_AREA, PANEL);
        canvas.outlineBox(LIST_AREA, PANEL_EDGE, 2);
    }
    const draw::Box& area = count > 0 ? PAGE_AREA : EMPTY_AREA;
    canvas.fillBox(area, PANEL);
    canvas.outlineBox(area, PANEL_EDGE, 2);
    if (count > 0)
    {
        canvas.drawPicture(
            enemyPicture(shown[static_cast<std::size_t>(page)]->enemy),
            PAINTING_AREA);
    }
    canvas.lightScreen(rules::MAX_LIGHT - 2);

    drawHeading(canvas, words::FIELD_JOURNAL, HEADING_TOP, LIGHT);
    if (count == 0)
    {
        // From the look survey, it's said at a size a phone can read,
        // wrapped, each line in the middle
        const std::vector<std::string> lines =
            canvas.wrapText(NOTHING_MET, NOTHING_MET_WIDTH,
                            draw::TextSize::Medium, draw::Weight::Light);
        const int step = canvas.lineHeight(draw::TextSize::Medium);
        const int height = step * static_cast<int>(lines.size());
        int top = EMPTY_AREA.y + (EMPTY_AREA.height - height) / 2;
        for (const std::string& line : lines)
        {
            canvas.drawText(line,
                            draw::Box{EMPTY_AREA.x, top, EMPTY_AREA.width,
                                      step},
                            draw::TextSize::Medium, draw::Align::Center,
                            TEXT, draw::Weight::Light);
            top += step;
        }
    }
    else
    {
        canvas.drawText(std::to_string(page + 1) + " of " +
                            std::to_string(count),
                        draw::Box{LEFT, COUNT_TOP, RIGHT - LEFT,
                                  canvas.lineHeight(draw::TextSize::Small)},
                        draw::TextSize::Small, draw::Align::Center, DIM,
                        draw::Weight::Light);
        drawList(canvas, shown);
        drawEntry(canvas, *shown[static_cast<std::size_t>(page)]);
    }
    const std::vector<Button> all = buttons(shown);
    const std::vector<Button> row(all.begin(), all.begin() + FIRST_NAME);
    drawButtons(canvas, row, presser_.pressed(), presser_.pointer());
}

int JournalScreen::page() const
{
    return page_;
}

std::vector<const words::JournalEntry*> JournalScreen::pages(
    const words::Journal& journal) const
{
    std::vector<const words::JournalEntry*> shown;
    for (const words::JournalEntry& entry : journal.entries)
    {
        if (catalog_.findEnemy(entry.enemy) != nullptr)
        {
            shown.push_back(&entry);
        }
    }
    return shown;
}

int JournalScreen::shownPage(int count) const
{
    return std::max(0, std::min(page_, count - 1));
}

std::vector<Button> JournalScreen::buttons(
    const std::vector<const words::JournalEntry*>& shown) const
{
    const int count = static_cast<int>(shown.size());
    const int page = shownPage(count);
    const draw::Box& area = count > 0 ? PAGE_AREA : EMPTY_AREA;
    std::vector<Button> all = {
        Button{buttonArea(area, -1), JOURNAL_PREVIOUS, page > 0},
        Button{buttonArea(area, 1), JOURNAL_NEXT, page + 1 < count},
        Button{buttonArea(area, 0), JOURNAL_BACK}};
    const int first = firstShown(count, page);
    const int last = std::min(count, first + namesShown(count));
    for (int place = first; place < last; ++place)
    {
        const words::JournalEntry& entry =
            *shown[static_cast<std::size_t>(place)];
        all.push_back(Button{rowBox(place - first),
                             catalog_.findEnemy(entry.enemy)->name,
                             place != page, draw::TextSize::Medium});
    }
    return all;
}

void JournalScreen::drawList(
    draw::Canvas& canvas,
    const std::vector<const words::JournalEntry*>& shown) const
{
    const int count = static_cast<int>(shown.size());
    const int page = shownPage(count);
    const int first = firstShown(count, page);
    const std::vector<Button> all = buttons(shown);
    for (std::size_t place = FIRST_NAME; place < all.size(); ++place)
    {
        // The page shown is marked as a chosen card is, in brass, and the
        // name pointed at is lit, less than the mark, and pushed in while
        // it's pressed
        const Button& name = all[place];
        const draw::Box face = {name.area.x, name.area.y + 2,
                                name.area.width, name.area.height - 4};
        const bool pressed = presser_.pressed() == static_cast<int>(place);
        const bool pointed = presser_.pressed() < 0 &&
                             presser_.pointer().has_value() &&
                             name.area.contains(*presser_.pointer());
        draw::Color color = TEXT;
        draw::Weight weight = draw::Weight::Light;
        if (!name.allowed)
        {
            canvas.fillBox(face, LEATHER);
            canvas.outlineBox(face, BRASS, 2);
            weight = draw::Weight::SemiBold;
        }
        else if (pressed || pointed)
        {
            canvas.fillBox(face, pressed ? LEATHER_SPENT : LEATHER_DARK);
            color = pressed ? TEXT : LIGHT;
        }

        // Each name at the list's size, or smaller if it's too long for it
        const draw::Box words = {name.area.x + NAME_INSET, name.area.y,
                                 name.area.width - 2 * NAME_INSET,
                                 name.area.height};
        const draw::TextSize size =
            canvas.lineWidth(name.label, name.size, weight) <= words.width
                ? name.size
                : draw::TextSize::Small;
        canvas.drawText(name.label, words, size, draw::Align::Left, color,
                        weight);
    }
    if (count > LIST_ROWS)
    {
        const bool before = first > 0;
        const bool after = first + namesShown(count) < count;
        canvas.drawText(before && after ? JOURNAL_MORE_BOTH
                        : before        ? JOURNAL_MORE_BEFORE
                                        : JOURNAL_MORE_AFTER,
                        rowBox(LIST_ROWS - 1), draw::TextSize::Small,
                        draw::Align::Center, DIM, draw::Weight::Light);
    }
}

void JournalScreen::drawEntry(draw::Canvas& canvas,
                              const words::JournalEntry& entry) const
{
    const rules::EnemyDef& enemy = *catalog_.findEnemy(entry.enemy);
    const int nameHeight = canvas.lineHeight(draw::TextSize::Large);
    canvas.drawText(enemy.name,
                    draw::Box{WORDS_LEFT, PAINTING_AREA.y, WORDS_WIDTH,
                              nameHeight},
                    draw::TextSize::Large, draw::Align::Left, TEXT,
                    draw::Weight::SemiBold);
    int top = PAINTING_AREA.y + nameHeight + MOVE_GAP;

    // The moves seen that the catalog still has, in the journal's order,
    // smaller if they'd run past the page at the usual size
    std::vector<const rules::MoveDef*> moves;
    for (const std::string& id : entry.moves)
    {
        const rules::MoveDef* move = enemy.findMove(id);
        if (move != nullptr)
        {
            moves.push_back(move);
        }
    }
    if (moves.empty())
    {
        drawWrapped(canvas,
                    "You haven't seen it make a move in the light yet.",
                    draw::Box{WORDS_LEFT, top, WORDS_WIDTH, 0},
                    draw::TextSize::Small, DIM);
        return;
    }
    const draw::TextSize size =
        top + movesHeight(canvas, moves, draw::TextSize::Small) <=
                WORDS_BOTTOM
            ? draw::TextSize::Small
            : draw::TextSize::Tiny;
    for (const rules::MoveDef* move : moves)
    {
        for (const std::vector<draw::Span>& line :
             moveLines(canvas, *move, size))
        {
            canvas.drawSpans(line,
                             draw::Box{WORDS_LEFT, top, WORDS_WIDTH,
                                       canvas.lineHeight(size)},
                             size, draw::Align::Left);
            top += canvas.lineHeight(size);
        }
        top += MOVE_GAP;
    }
}

}
