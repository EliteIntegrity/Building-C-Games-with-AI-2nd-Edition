// How the card table draws a pile looked through, as Cards.h says: from
// playtest 12, in the hand's size while the pile's cards fit, and else
// small, as the deck picker's small cards are.
#include "Cards.h"
#include <algorithm>   // std::sort, for the draw pile by name
#include <cstddef>     // std::size_t, for places in a pile
#include <string>      // std::string, for a card's lines and the heading
#include "screen/Palette.h"
#include "TableLayout.h"

namespace screen::table
{

namespace
{

// Where the pile view's cards start and end, and the space between them
constexpr int PILE_TOP = 96;
constexpr int PILE_BOTTOM = 668;
constexpr int PILE_LEFT = 32;
constexpr int PILE_WIDTH = 1216;
constexpr int PILE_GAP = 16;

// From playtest 12: a pile view's small cards, when there are too many for
// the hand's size: their size, and how far in from their edges their
// words are, as the deck picker's small cards' are, which leaves room for
// 28 of them, and every name's longest word, as in "Sledgehammer+", on one
// line; and the size of the badge that says how many of a card there are,
// over a card's foot
constexpr int SMALL_WIDTH = 158;
constexpr int SMALL_HEIGHT = 112;
constexpr int SMALL_PADDING = 8;
constexpr int COUNT_WIDTH = 40;
constexpr int COUNT_HEIGHT = 26;

// The pile view's heading for a pile of this kind and size
std::string pileHeading(PileKind kind, std::size_t count)
{
    const std::string cards =
        std::to_string(count) + (count == 1 ? " card" : " cards");
    switch (kind)
    {
    case PileKind::Draw:
        return "Draw pile: " + cards + ". Its order is secret";
    case PileKind::Discard:
        return "Discard pile: " + cards + ", the latest last";
    case PileKind::UsedUp:
        return "Used up: " + cards + ", out for the rest of the fight";
    case PileKind::None:
        break;
    }
    return "";
}

// From playtest 12: draws a card small, as the deck picker's small cards
// are, in this box: its leather and brass edge, its name in Tiny, in as
// many lines as it needs, and under it as many lines of its words as fit
// above its foot, this far up from its bottom edge, so nothing runs out of
// the card
void drawSmallCard(draw::Canvas& canvas, const draw::Box& box,
                   const rules::CardDef& def, int foot)
{
    canvas.fillBox(box, LEATHER);
    canvas.outlineBox(box, BRASS, 2);
    const int left = box.x + SMALL_PADDING;
    const int inside = box.width - 2 * SMALL_PADDING;
    const int tiny = canvas.lineHeight(draw::TextSize::Tiny);
    int y = box.y + 6;
    for (const std::string& line :
         canvas.wrapText(def.name, inside, draw::TextSize::Tiny,
                         draw::Weight::SemiBold))
    {
        canvas.drawText(line, {left, y, inside, tiny}, draw::TextSize::Tiny,
                        draw::Align::Left, TEXT, draw::Weight::SemiBold);
        y += tiny;
    }
    y += 4;
    const int bottom = box.y + box.height - foot;
    for (const std::string& line :
         canvas.wrapText(def.text, inside, draw::TextSize::Tiny,
                         draw::Weight::Light))
    {
        if (y + tiny > bottom)
        {
            break;
        }
        canvas.drawText(line, {left, y, inside, tiny}, draw::TextSize::Tiny,
                        draw::Align::Left, TEXT, draw::Weight::Light);
        y += tiny;
    }
}

}

std::vector<CardCount> countByName(const std::vector<rules::Card>& pile,
                                   const rules::Catalog& catalog)
{
    std::vector<CardCount> counts;
    for (const rules::Card& card : pile)
    {
        bool found = false;
        for (CardCount& count : counts)
        {
            if (count.card.id == card.id)
            {
                ++count.count;
                found = true;
            }
        }
        if (!found)
        {
            counts.push_back({rules::Card{card.id, -1}, 1});
        }
    }
    const auto nameOf = [&catalog](const rules::Card& card)
    {
        const rules::CardDef* def = catalog.findCard(card.id);
        return def != nullptr ? def->name : card.id;
    };
    std::sort(counts.begin(), counts.end(),
              [&nameOf](const CardCount& a, const CardCount& b)
              { return nameOf(a.card) < nameOf(b.card); });
    return counts;
}

void drawPileView(draw::Canvas& canvas, PileKind kind,
                  const std::vector<rules::Card>& pile,
                  const rules::Catalog& catalog)
{
    canvas.fillBox(draw::SCREEN, VEIL);
    canvas.drawText(pileHeading(kind, pile.size()), {PILE_LEFT, 24,
                    PILE_WIDTH, 48}, draw::TextSize::Large,
                    draw::Align::Left, TEXT, draw::Weight::SemiBold);

    // The draw pile shows one of each kind, with how many; the others,
    // every card, in order
    std::vector<CardCount> cards;
    if (kind == PileKind::Draw)
    {
        cards = countByName(pile, catalog);
    }
    else
    {
        for (const rules::Card& card : pile)
        {
            cards.push_back({card, 1});
        }
    }

    // At the hand's size while they fit, and smaller when they don't
    int width = CARD_WIDTH;
    int height = CARD_HEIGHT;
    const auto fits = [&cards](int w, int h)
    {
        const int columns = (PILE_WIDTH + PILE_GAP) / (w + PILE_GAP);
        const int rows = (PILE_BOTTOM - PILE_TOP + PILE_GAP) / (h + PILE_GAP);
        return static_cast<int>(cards.size()) <= columns * rows;
    };
    const bool small = !fits(width, height);
    if (small)
    {
        width = SMALL_WIDTH;
        height = SMALL_HEIGHT;
    }
    const int columns = (PILE_WIDTH + PILE_GAP) / (width + PILE_GAP);
    int x = PILE_LEFT;
    int y = PILE_TOP;
    std::size_t shown = 0;
    for (const CardCount& one : cards)
    {
        if (y + height > PILE_BOTTOM)
        {
            break;
        }
        const draw::Box box = {x, y, width, height};
        const bool counted = one.count > 1 || kind == PileKind::Draw;
        const rules::CardDef* def = catalog.findCard(one.card.id);
        if (small && def != nullptr)
        {
            drawSmallCard(canvas, box, *def,
                          counted ? COUNT_HEIGHT + 2 : 6);
        }
        else
        {
            drawCard(canvas, box, one.card, catalog, true, false);
        }
        if (counted)
        {
            const draw::Box badge = {box.x + box.width - COUNT_WIDTH,
                                     box.y + box.height - COUNT_HEIGHT,
                                     COUNT_WIDTH, COUNT_HEIGHT};
            canvas.fillBox(badge, CAVE);
            canvas.drawText("x" + std::to_string(one.count), badge,
                            draw::TextSize::Small, draw::Align::Center,
                            TEXT, draw::Weight::SemiBold);
        }
        ++shown;
        x += width + PILE_GAP;
        if (static_cast<int>(shown) % columns == 0)
        {
            x = PILE_LEFT;
            y += height + PILE_GAP;
        }
    }
    std::string foot = "Click anywhere to go back to the fight";
    if (shown < cards.size())
    {
        foot = "and " + std::to_string(cards.size() - shown) +
               " more. " + foot;
    }
    if (cards.empty())
    {
        foot = "It's empty. " + foot;
    }
    canvas.drawText(foot, {PILE_LEFT, PILE_BOTTOM + 8, PILE_WIDTH, 36},
                    draw::TextSize::Medium, draw::Align::Left, DIM,
                    draw::Weight::Light);
}

}
