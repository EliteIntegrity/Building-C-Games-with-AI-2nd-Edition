#include "Cards.h"
#include <algorithm>   // std::sort, for the draw pile by name
#include <cstddef>     // std::size_t, for places in a pile
#include <string>      // std::string, for a card's lines
#include "Palette.h"
#include "TableLayout.h"

namespace screen::table
{

namespace
{

// The space inside a card's edge, and the size of its cost's badge
constexpr int CARD_PADDING = 8;
constexpr int COST_SIZE = 28;

// Where the pile view's cards start and end, and the space between them
constexpr int PILE_TOP = 96;
constexpr int PILE_BOTTOM = 668;
constexpr int PILE_LEFT = 32;
constexpr int PILE_WIDTH = 1216;
constexpr int PILE_GAP = 16;

// The name of a kind of card, and its keywords, as its card says them
std::string kindLine(const rules::CardDef& def)
{
    std::string line = "Gear";
    if (def.kind == rules::CardKind::Attack)
    {
        line = "Attack";
    }
    else if (def.kind == rules::CardKind::Skill)
    {
        line = "Skill";
    }
    if (def.kept)
    {
        line += ", Kept";
    }
    if (def.usedUp)
    {
        line += ", Used up";
    }
    return line;
}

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

}

void drawCard(draw::Canvas& canvas, const draw::Box& box,
              const rules::Card& card, const rules::Catalog& catalog,
              bool playable, bool lifted)
{
    canvas.fillBox(box, lifted ? LEATHER_LIFTED : LEATHER);
    canvas.outlineBox(box, playable ? BRASS : BRASS_DULL, lifted ? 3 : 2);
    const rules::CardDef* def = catalog.findCard(card.id);
    if (def == nullptr)
    {
        canvas.drawText(card.id, box, draw::TextSize::Tiny,
                        draw::Align::Center, TEXT, draw::Weight::Light);
        return;
    }

    const int x = box.x + CARD_PADDING;
    const int width = box.width - 2 * CARD_PADDING;
    const draw::Box cost = {box.x + 4, box.y + 4, COST_SIZE, COST_SIZE};
    canvas.fillBox(cost, playable ? STAMINA : DIM);
    canvas.drawText(std::to_string(def->cost), cost, draw::TextSize::Small,
                    draw::Align::Center, CAVE, draw::Weight::SemiBold);

    // The name beside the cost, Tiny if it won't fit Small
    const int nameLeft = cost.x + COST_SIZE + 4;
    const int nameWidth = box.x + box.width - CARD_PADDING / 2 - nameLeft;
    const draw::TextSize nameSize =
        canvas.lineWidth(def->name, draw::TextSize::Small,
                         draw::Weight::SemiBold) <= nameWidth
            ? draw::TextSize::Small
            : draw::TextSize::Tiny;
    canvas.drawText(def->name, {nameLeft, cost.y, nameWidth, COST_SIZE},
                    nameSize, draw::Align::Left, TEXT,
                    draw::Weight::SemiBold);
    const int tiny = canvas.lineHeight(draw::TextSize::Tiny);
    int y = cost.y + COST_SIZE + 2;
    canvas.drawText(kindLine(*def), {x, y, width, tiny},
                    draw::TextSize::Tiny, draw::Align::Left, BRASS,
                    draw::Weight::Light);
    y += tiny + 2;

    // A card big enough has its picture; a small one, only its words
    if (box.height >= CARD_HEIGHT * 3 / 4)
    {
        const int pictureHeight = box.height / 4;
        canvas.drawPicture("cards/" + def->id, {x, y, width, pictureHeight});
        y += pictureHeight + 4;
    }

    // The text, Small if it fits under the picture, and Tiny if not
    const int room = box.y + box.height - CARD_PADDING / 2 - y;
    draw::TextSize size = draw::TextSize::Small;
    std::vector<std::string> lines =
        canvas.wrapText(def->text, width, size, draw::Weight::Light);
    if (static_cast<int>(lines.size()) * canvas.lineHeight(size) > room)
    {
        size = draw::TextSize::Tiny;
        lines = canvas.wrapText(def->text, width, size, draw::Weight::Light);
    }
    const int row = canvas.lineHeight(size);
    for (const std::string& line : lines)
    {
        canvas.drawText(line, {x, y, width, row}, size, draw::Align::Left,
                        TEXT, draw::Weight::Light);
        y += row;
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
    if (!fits(width, height))
    {
        width = 110;
        height = 150;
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
        drawCard(canvas, box, one.card, catalog, true, false);
        if (one.count > 1 || kind == PileKind::Draw)
        {
            const draw::Box badge = {box.x + box.width - 40,
                                     box.y + box.height - 26, 40, 26};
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
