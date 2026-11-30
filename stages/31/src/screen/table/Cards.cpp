// How the card table draws a card, with its picture, and the frame a
// fight's end is in, as Cards.h says; a pile looked through is in
// PileView.cpp.
#include "Cards.h"
#include <algorithm>   // std::min and std::max, for a picture and a name
#include <cstddef>     // std::size_t, for a name's lines
#include <string>      // std::string, for a card's lines
#include "screen/Palette.h"
#include "screen/Pictures.h"
#include "words/Words.h"
#include "TableLayout.h"

namespace screen::table
{

namespace
{

// The space inside a card's edge, which leaves the hand's cards' text 136
// units across, room for 15 Tiny characters, as in "Attack, Used up"; and
// on a card with no picture, the size of its cost's badge, and the space
// beside it, which leave a name 118 units, room for 13 Tiny characters, as
// in "Sledgehammer+"
constexpr int CARD_PADDING = 7;
constexpr int COST_SIZE = 24;
constexpr int COST_GAP = 2;

// From Chapter 21: the space between a card's edge and its picture, which
// is as wide as that leaves, 140 units on a card in the hand, and as tall
// as its shape makes it, 105, unless the card's text needs the room; the
// size of the cost's badge and the kind's tag over the picture's top
// corners, and the space between them and the card's edge; and the
// shortest a picture is drawn, under which a card has none, as the small
// card played at an enemy has none
constexpr int PICTURE_INSET = 5;
constexpr int BADGE_SIZE = 26;
constexpr int BADGE_INSET = 3;
constexpr int SMALLEST_PICTURE = 56;

// A card's picture's size in pixels, when the list doesn't have it: the
// size the art orders give every card's
constexpr int CARD_PICTURE_WIDTH = 1024;
constexpr int CARD_PICTURE_HEIGHT = 768;

// From the look survey's Job 6: the leather of the banner a card's name is
// on, by its kind, as the first build's were, so an attack and a skill are
// told apart at a glance: oxblood for an attack, as damage is red, slate
// blue for a skill, and olive for Gear, each dark enough for the name to
// read on it
constexpr draw::Color ATTACK_BANNER = {104, 34, 28};
constexpr draw::Color SKILL_BANNER = {36, 58, 84};
constexpr draw::Color GEAR_BANNER = {66, 70, 32};

// The name of a kind of card
std::string kindWord(const rules::CardDef& def)
{
    if (def.kind == rules::CardKind::Attack)
    {
        return "Attack";
    }
    if (def.kind == rules::CardKind::Skill)
    {
        return "Skill";
    }
    return "Gear";
}

// The name of a kind of card, and its keywords, as its card says them
std::string kindLine(const rules::CardDef& def)
{
    std::string line = kindWord(def);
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

}

namespace
{

// Draws a card's text from this height down, Small if it fits in the room
// left, and Tiny if not, and returns nothing
void drawText(draw::Canvas& canvas, const rules::CardDef& def, int x,
              int y, int width, int bottom)
{
    draw::TextSize size = draw::TextSize::Small;
    std::vector<std::string> lines =
        canvas.wrapText(def.text, width, size, draw::Weight::Light);
    if (static_cast<int>(lines.size()) * canvas.lineHeight(size) >
        bottom - y)
    {
        size = draw::TextSize::Tiny;
        lines = canvas.wrapText(def.text, width, size, draw::Weight::Light);
    }
    const int row = canvas.lineHeight(size);
    for (const std::string& line : lines)
    {
        canvas.drawText(line, {x, y, width, row}, size, draw::Align::Left,
                        TEXT, draw::Weight::Light);
        y += row;
    }
}

// Draws a card with no picture, as a card too small for one is drawn: its
// cost's badge, its name beside it, in two Tiny lines when one won't hold
// it, its kind and keywords, and its text
void drawPlainCard(draw::Canvas& canvas, const draw::Box& box,
                   const rules::CardDef& def, bool playable)
{
    const int x = box.x + CARD_PADDING;
    const int width = box.width - 2 * CARD_PADDING;
    const draw::Box cost = {box.x + 4, box.y + 4, COST_SIZE, COST_SIZE};
    canvas.fillBox(cost, playable ? STAMINA : DIM);
    canvas.drawText(std::to_string(def.cost), cost, draw::TextSize::Small,
                    draw::Align::Center, CAVE, draw::Weight::SemiBold);

    // The name beside the cost: one line, Small if it fits, and else Tiny,
    // in as many lines as it needs, as in "Catch Your" and "Breath+"
    const int nameLeft = cost.x + COST_SIZE + COST_GAP;
    const int nameWidth = box.x + box.width - COST_GAP - nameLeft;
    const draw::Weight bold = draw::Weight::SemiBold;
    draw::TextSize nameSize = draw::TextSize::Small;
    std::vector<std::string> name = {def.name};
    if (canvas.lineWidth(def.name, nameSize, bold) > nameWidth)
    {
        nameSize = draw::TextSize::Tiny;
        name = canvas.wrapText(def.name, nameWidth, nameSize, bold);
    }
    const int nameRow = canvas.lineHeight(nameSize);
    const int nameHeight = std::max(
        COST_SIZE, static_cast<int>(name.size()) * nameRow);
    for (std::size_t line = 0; line < name.size(); ++line)
    {
        // A name of one line is beside the badge's middle
        const int top = name.size() == 1
                            ? cost.y
                            : cost.y + static_cast<int>(line) * nameRow;
        canvas.drawText(name[line],
                        {nameLeft, top, nameWidth,
                         name.size() == 1 ? COST_SIZE : nameRow},
                        nameSize, draw::Align::Left, TEXT, bold);
    }
    const int tiny = canvas.lineHeight(draw::TextSize::Tiny);
    const int y = cost.y + nameHeight + 2;
    canvas.drawText(kindLine(def), {x, y, width, tiny},
                    draw::TextSize::Tiny, draw::Align::Left, BRASS,
                    draw::Weight::Light);
    drawText(canvas, def, x, y + tiny + 2, width,
             box.y + box.height - CARD_PADDING / 2);
}

// The box a card's picture is drawn in, on a card in this box: of the
// picture's shape, from its size in the list, as wide as the card's inset
// leaves, and on top, unless its text needs the room below, when it's
// shorter, and narrower, in the middle. A box with no height if the card
// is too small for a picture
draw::Box pictureBox(const draw::Canvas& canvas, const draw::Box& box,
                     const rules::CardDef& def,
                     const rules::Catalog& catalog)
{
    if (box.height < CARD_HEIGHT * 3 / 4)
    {
        return {};
    }
    const Picture* picture = findPicture(cardPicture(catalog, def.id));
    const int pictureWidth =
        picture != nullptr ? picture->width : CARD_PICTURE_WIDTH;
    const int pictureHeight =
        picture != nullptr ? picture->height : CARD_PICTURE_HEIGHT;
    const int width = box.width - 2 * PICTURE_INSET;
    const int full = width * pictureHeight / pictureWidth;

    // The text needs its lines under the picture, Small if they fit under
    // a whole picture, and Tiny if not
    const int textWidth = box.width - 2 * CARD_PADDING;
    const int bottom = box.y + box.height - CARD_PADDING / 2;
    const int under = bottom - (box.y + PICTURE_INSET + full + 3);
    int lines = static_cast<int>(
        canvas.wrapText(def.text, textWidth, draw::TextSize::Small,
                        draw::Weight::Light)
            .size());
    int needs = lines * canvas.lineHeight(draw::TextSize::Small);
    if (needs > under)
    {
        lines = static_cast<int>(
            canvas.wrapText(def.text, textWidth, draw::TextSize::Tiny,
                            draw::Weight::Light)
                .size());
        needs = lines * canvas.lineHeight(draw::TextSize::Tiny);
    }
    const int height =
        std::min(full, bottom - 3 - needs - (box.y + PICTURE_INSET));
    if (height < SMALLEST_PICTURE)
    {
        return {};
    }
    return draw::fittedBox(pictureWidth, pictureHeight,
                           {box.x + PICTURE_INSET, box.y + PICTURE_INSET,
                            width, height});
}

}

void drawFrame(draw::Canvas& canvas, const draw::Box& box,
               std::uint8_t fillAlpha)
{
    // From playtest 11, a fight's end's frame: its fill, how round its
    // corners are, and how far in its inner line is
    constexpr draw::Color FILL = {32, 26, 22};
    constexpr int ROUND = 10;
    constexpr int INSET = 7;
    constexpr draw::Color NONE = {0, 0, 0, 0};
    draw::Color fill = FILL;
    fill.a = fillAlpha;
    canvas.drawRoundedBox(box, ROUND, fill, BRASS, 2);
    canvas.drawRoundedBox({box.x + INSET, box.y + INSET,
                           box.width - 2 * INSET, box.height - 2 * INSET},
                          ROUND - 4, NONE, BRASS_DULL, 1);
}

void drawSupplyMark(draw::Canvas& canvas, const draw::Box& box)
{
    // Under the cost's badge, at the face's left, which a fan of cards each
    // over the one before it leaves showing, as the kind's tag is drawn,
    // but edged in the lamp's color, as its words are
    const int tiny = canvas.lineHeight(draw::TextSize::Tiny);
    const int width = canvas.lineWidth(words::SUPPLY, draw::TextSize::Tiny,
                                       draw::Weight::SemiBold) +
                      10;
    const draw::Box tag = {box.x + BADGE_INSET,
                           box.y + 2 * BADGE_INSET + BADGE_SIZE, width,
                           tiny};
    canvas.fillBox(tag, PANEL);
    canvas.outlineBox(tag, LIGHT, 1);
    canvas.drawText(words::SUPPLY, tag, draw::TextSize::Tiny,
                    draw::Align::Center, LIGHT, draw::Weight::SemiBold);
}

draw::Color cardBanner(rules::CardKind kind)
{
    if (kind == rules::CardKind::Attack)
    {
        return ATTACK_BANNER;
    }
    if (kind == rules::CardKind::Skill)
    {
        return SKILL_BANNER;
    }
    return GEAR_BANNER;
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
    const draw::Box art = pictureBox(canvas, box, *def, catalog);
    if (art.height <= 0)
    {
        drawPlainCard(canvas, box, *def, playable);
        return;
    }

    // The picture, at its own shape, with the cost's badge over its top
    // left corner, and the kind's tag over its top right, as the art
    // orders' frames left room for
    canvas.drawPicture(cardPicture(catalog, def->id), art);
    const draw::Box cost = {box.x + BADGE_INSET, box.y + BADGE_INSET,
                            BADGE_SIZE, BADGE_SIZE};
    canvas.fillBox(cost, playable ? STAMINA : DIM);
    canvas.outlineBox(cost, CAVE, 1);
    canvas.drawText(std::to_string(def->cost), cost, draw::TextSize::Small,
                    draw::Align::Center, CAVE, draw::Weight::SemiBold);
    const int tiny = canvas.lineHeight(draw::TextSize::Tiny);
    const std::string kind = kindWord(*def);
    const int tagWidth = canvas.lineWidth(kind, draw::TextSize::Tiny,
                                          draw::Weight::SemiBold) +
                         10;
    const draw::Box tag = {box.x + box.width - BADGE_INSET - tagWidth,
                           box.y + BADGE_INSET, tagWidth, tiny};
    canvas.fillBox(tag, PANEL);
    canvas.drawText(kind, tag, draw::TextSize::Tiny, draw::Align::Center,
                    BRASS, draw::Weight::SemiBold);

    // The name, on a banner across the picture's foot, from the look
    // survey's Job 6 in its kind's leather, edged in brass: one line, Small
    // if it fits, and else Tiny, in as many lines as it needs
    const int across = box.width - 2 * PICTURE_INSET;
    const int nameWidth = across - 8;
    const draw::Weight bold = draw::Weight::SemiBold;
    draw::TextSize nameSize = draw::TextSize::Small;
    std::vector<std::string> name = {def->name};
    if (canvas.lineWidth(def->name, nameSize, bold) > nameWidth)
    {
        nameSize = draw::TextSize::Tiny;
        name = canvas.wrapText(def->name, nameWidth, nameSize, bold);
    }
    const int nameRow = canvas.lineHeight(nameSize);
    const int bannerHeight = static_cast<int>(name.size()) * nameRow + 2;
    const int bottom = art.y + art.height;
    const draw::Box banner = {box.x + PICTURE_INSET, bottom - bannerHeight,
                              across, bannerHeight};
    canvas.fillBox(banner, cardBanner(def->kind));
    canvas.drawLine({banner.x, banner.y}, {banner.x + banner.width, banner.y},
                    BRASS_DULL, 1);
    int y = bottom - bannerHeight + 1;
    for (const std::string& line : name)
    {
        canvas.drawText(line,
                        {box.x + PICTURE_INSET + 4, y, nameWidth, nameRow},
                        nameSize, draw::Align::Center, TEXT, bold);
        y += nameRow;
    }

    // The text under the picture
    drawText(canvas, *def, box.x + CARD_PADDING, bottom + 3,
             box.width - 2 * CARD_PADDING,
             box.y + box.height - CARD_PADDING / 2);
}

}
