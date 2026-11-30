// What each tip on the card table says, from Chapter 28 in the words
// part's words, and how it's drawn, as Tips.h says.
#include "Tips.h"
#include <algorithm>   // std::max and std::min, to keep a tip on screen
#include <cstddef>     // std::size_t, for places
#include <vector>      // std::vector, for a tip's lines
#include "screen/Palette.h"
#include "words/Words.h"

namespace screen::table
{

namespace
{

// How wide a tip's words can be, the space around them, and how far a tip
// stays from what it explains
constexpr int TIP_WIDTH = 340;
constexpr int TIP_PADDING = 10;
constexpr int TIP_GAP = 8;

// From Part 5's review: what an enemy's statuses from this one on do, each
// as its own tip says, one after another, as its "+2" chip explains them,
// and from the look survey's Job 2, the caver's too, as yours
std::string moreStatusWords(rules::Status from,
                            const rules::StatusPoints& points, bool yours)
{
    std::string said;
    bool reached = false;
    for (const rules::Status status : rules::STATUSES)
    {
        reached = reached || status == from;
        if (reached && points[status] > 0)
        {
            said += (said.empty() ? "" : " ") +
                    words::statusWords(status, points[status], yours);
        }
    }
    return said;
}

}

std::string tipText(const Tip& tip, const rules::FightView& view,
                    const rules::Catalog& catalog,
                    const words::Journal& journal)
{
    // From Chapter 28, every tip's words are the words part's, so the
    // runner's show says just what the table does
    const auto place = static_cast<std::size_t>(tip.place);
    switch (tip.kind)
    {
    case Tip::Kind::Intention:
        return place < view.enemies.size()
                   ? words::intentionWords(view, tip.place, catalog, journal)
                   : "";
    case Tip::Kind::Status:
        if (tip.place == rules::HERO)
        {
            return words::statusWords(tip.status, view.statuses[tip.status],
                                      true);
        }
        return place < view.enemies.size()
                   ? words::statusWords(
                         tip.status, view.enemies[place].statuses[tip.status],
                         false)
                   : "";
    case Tip::Kind::MoreStatuses:
        if (tip.place == rules::HERO)
        {
            return moreStatusWords(tip.status, view.statuses, true);
        }
        return place < view.enemies.size()
                   ? moreStatusWords(tip.status,
                                     view.enemies[place].statuses, false)
                   : "";
    case Tip::Kind::Find:
        return place < view.finds.size() &&
                       catalog.findFind(view.finds[place].id) != nullptr
                   ? words::findWords(view.finds[place], catalog)
                   : "";
    case Tip::Kind::Gear:
        return place < view.inPlay.size() &&
                       catalog.findCard(view.inPlay[place].id) != nullptr
                   ? words::gearWords(view.inPlay[place], catalog)
                   : "";
    case Tip::Kind::Light:
        return words::lightWords(view);
    case Tip::Kind::Guard:
        return words::guardWords(view);
    case Tip::Kind::Stamina:
        return words::staminaWords(view);
    case Tip::Kind::Health:
        return words::healthWords(view);
    case Tip::Kind::None:
        break;
    }
    return "";
}

void drawTip(draw::Canvas& canvas, const std::string& text,
             const draw::Box& near)
{
    if (text.empty())
    {
        return;
    }
    const std::vector<std::string> lines = canvas.wrapText(
        text, TIP_WIDTH, draw::TextSize::Small, draw::Weight::Light);
    const int row = canvas.lineHeight(draw::TextSize::Small);
    const int width = TIP_WIDTH + 2 * TIP_PADDING;
    const int height = static_cast<int>(lines.size()) * row +
                       2 * TIP_PADDING;

    // Above what it explains if there's room, or else below it, and never
    // off the screen's edges
    int y = near.y - TIP_GAP - height;
    if (y < 0)
    {
        y = near.y + near.height + TIP_GAP;
    }
    y = std::max(0, std::min(y, draw::SCREEN_HEIGHT - height));
    int x = near.x + near.width / 2 - width / 2;
    x = std::max(4, std::min(x, draw::SCREEN_WIDTH - width - 4));

    const draw::Box box = {x, y, width, height};
    canvas.fillBox(box, {16, 14, 18, 245});
    canvas.outlineBox(box, BRASS, 2);
    int lineTop = y + TIP_PADDING;
    for (const std::string& line : lines)
    {
        canvas.drawText(line,
                        {x + TIP_PADDING, lineTop, TIP_WIDTH, row},
                        draw::TextSize::Small, draw::Align::Left, TEXT,
                        draw::Weight::Light);
        lineTop += row;
    }
}

}
