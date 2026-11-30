// How the Field Journal's screen draws its pages and takes clicks, as
// JournalScreen.h says, from Chapter 28.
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

// Where the page goes: a panel under the heading, the enemy's painting on
// its left, at its own square shape, and its name and the moves seen to
// the right of it
constexpr int HEADING_TOP = 20;
constexpr int COUNT_TOP = 92;
constexpr draw::Box PAGE_AREA = {LEFT, 128, RIGHT - LEFT, 476};
constexpr int INSET = 24;
constexpr int PAINTING_SIZE = PAGE_AREA.height - 2 * INSET;
constexpr draw::Box PAINTING_AREA = {PAGE_AREA.x + INSET, PAGE_AREA.y + INSET,
                                     PAINTING_SIZE, PAINTING_SIZE};
constexpr int WORDS_LEFT = PAINTING_AREA.x + PAINTING_SIZE + 2 * INSET;
constexpr int WORDS_WIDTH = PAGE_AREA.x + PAGE_AREA.width - INSET -
                            WORDS_LEFT;
constexpr int WORDS_BOTTOM = PAGE_AREA.y + PAGE_AREA.height - INSET;

// The space between one move and the next, and under the enemy's name
constexpr int MOVE_GAP = 12;

// The buttons, in a row under the page: Previous, Back and Next, from the
// left, so Previous and Next are where a book's pages turn
constexpr int BUTTON_TOP = 628;
constexpr int BUTTON_WIDTH = 200;
constexpr int BUTTON_HEIGHT = 56;
constexpr draw::Box PREVIOUS_AREA = {640 - BUTTON_WIDTH * 3 / 2 - GAP,
                                     BUTTON_TOP, BUTTON_WIDTH, BUTTON_HEIGHT};
constexpr draw::Box BACK_AREA = {640 - BUTTON_WIDTH / 2, BUTTON_TOP,
                                 BUTTON_WIDTH, BUTTON_HEIGHT};
constexpr draw::Box NEXT_AREA = {640 + BUTTON_WIDTH / 2 + GAP, BUTTON_TOP,
                                 BUTTON_WIDTH, BUTTON_HEIGHT};

// The places of the buttons among buttons()
constexpr int PREVIOUS = 0;
constexpr int NEXT = 1;
constexpr int BACK = 2;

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
    presser_.press(buttons(static_cast<int>(pages(journal).size())), point);
}

void JournalScreen::point(draw::Point point)
{
    presser_.point(point);
}

Asked JournalScreen::release(draw::Point point,
                             const words::Journal& journal)
{
    const int count = static_cast<int>(pages(journal).size());
    const int clicked = presser_.release(buttons(count), point);
    if (clicked < 0)
    {
        return Asked{};
    }
    sound().play(sound::Cue::UiClick);
    if (clicked == BACK)
    {
        return Asked{Asked::Kind::Title};
    }
    const int step = clicked == NEXT ? 1 : (clicked == PREVIOUS ? -1 : 0);
    page_ = std::max(0, std::min(page_ + step, count - 1));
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
    // The cave, lit as the title is, behind a page of the journal
    canvas.fillBox(draw::SCREEN, CAVE);
    const std::vector<const words::JournalEntry*> shown = pages(journal);
    const int count = static_cast<int>(shown.size());
    const int page = std::max(0, std::min(page_, count - 1));
    canvas.fillBox(PAGE_AREA, PANEL);
    canvas.outlineBox(PAGE_AREA, PANEL_EDGE, 2);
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
        // It's said on one line, small enough to fit across the page
        canvas.drawText(NOTHING_MET,
                        draw::Box{PAGE_AREA.x, PAGE_AREA.y,
                                  PAGE_AREA.width, PAGE_AREA.height},
                        draw::TextSize::Tiny, draw::Align::Center, TEXT,
                        draw::Weight::Light);
    }
    else
    {
        canvas.drawText(std::to_string(page + 1) + " of " +
                            std::to_string(count),
                        draw::Box{LEFT, COUNT_TOP, RIGHT - LEFT,
                                  canvas.lineHeight(draw::TextSize::Small)},
                        draw::TextSize::Small, draw::Align::Center, DIM,
                        draw::Weight::Light);
        drawEntry(canvas, *shown[static_cast<std::size_t>(page)]);
    }
    drawButtons(canvas, buttons(count), presser_.pressed(),
                presser_.pointer());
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

std::vector<Button> JournalScreen::buttons(int count) const
{
    return {Button{PREVIOUS_AREA, JOURNAL_PREVIOUS, page_ > 0},
            Button{NEXT_AREA, JOURNAL_NEXT, page_ + 1 < count},
            Button{BACK_AREA, JOURNAL_BACK}};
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
