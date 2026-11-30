// How the run's screens draw their shared pieces: the bar, buttons, cards
// and the lines that say what an outcome did, as RunDraw.h says.
#include "RunDraw.h"
#include <algorithm> // std::min and std::max, for a card's picture's height
#include <cstddef>   // std::size_t, for places among the buttons
#include "screen/Buttons.h"
#include "screen/Pictures.h"
#include "screen/table/Cards.h"
#include "words/Words.h"

namespace screen::run
{

namespace
{

// The name of a card's kind, as its box shows it
std::string kindName(rules::CardKind kind)
{
    switch (kind)
    {
    case rules::CardKind::Attack:
        return "Attack";
    case rules::CardKind::Skill:
        return "Skill";
    case rules::CardKind::Gear:
        return "Gear";
    }
    return "Card";
}

// From Chapter 21: the space between a card's edge and its picture, the
// shortest a card's picture is drawn, and the size of a card's picture in
// pixels when the list doesn't have it, as the art orders give it
constexpr int PICTURE_INSET = 8;
constexpr int SMALLEST_PICTURE = 60;
constexpr int CARD_PICTURE_WIDTH = 1024;
constexpr int CARD_PICTURE_HEIGHT = 768;

// A veil over a picture on a card that can't be chosen now
constexpr draw::Color UNCHOSEN = {0, 0, 0, 150};

// The box a card's picture is drawn in, on a card in this box, with this
// much room kept under it for the card's words: of the picture's shape,
// from its size in the list, as wide as the inset leaves, unless the words
// need the room, when it's shorter and narrower, in the middle. A box with
// no height if there's no room for one
draw::Box pictureBox(const rules::Catalog& catalog, const std::string& id,
                     const draw::Box& box, int below)
{
    const Picture* picture = findPicture(cardPicture(catalog, id));
    const int pictureWidth =
        picture != nullptr ? picture->width : CARD_PICTURE_WIDTH;
    const int pictureHeight =
        picture != nullptr ? picture->height : CARD_PICTURE_HEIGHT;
    const int width = box.width - 2 * PICTURE_INSET;
    const int height = std::min(width * pictureHeight / pictureWidth,
                                box.height - PICTURE_INSET - below);
    if (height < SMALLEST_PICTURE)
    {
        return {box.x, box.y, 0, 0};
    }
    return draw::fittedBox(pictureWidth, pictureHeight,
                           {box.x + PICTURE_INSET, box.y + PICTURE_INSET,
                            width, height});
}

// The name of a card's rarity, as its box shows it
std::string rarityName(rules::Rarity rarity)
{
    switch (rarity)
    {
    case rules::Rarity::Starter:
        return "starter";
    case rules::Rarity::Common:
        return "common";
    case rules::Rarity::Uncommon:
        return "uncommon";
    case rules::Rarity::Rare:
        return "rare";
    case rules::Rarity::Mended:
        return "mended";
    }
    return "";
}

// A span of text in a color, in Light, or in SemiBold where it stands out
draw::Span span(const std::string& text, draw::Color color,
                bool bold = false)
{
    return draw::Span{text, color,
                      bold ? draw::Weight::SemiBold : draw::Weight::Light};
}

}

int buttonAt(const std::vector<Button>& buttons, draw::Point point)
{
    for (std::size_t place = 0; place < buttons.size(); ++place)
    {
        if (buttons[place].allowed && buttons[place].area.contains(point))
        {
            return static_cast<int>(place);
        }
    }
    return -1;
}

void Presser::press(const std::vector<Button>& buttons, draw::Point point)
{
    pressed_ = buttonAt(buttons, point);
}

int Presser::release(const std::vector<Button>& buttons, draw::Point point)
{
    const int clicked = buttonAt(buttons, point);
    const int began = pressed_;
    pressed_ = -1;
    return clicked == began ? clicked : -1;
}

int Presser::pressed() const
{
    return pressed_;
}

void Presser::drop()
{
    pressed_ = -1;
}

void Presser::point(draw::Point point)
{
    pointer_ = point;
}

void Presser::pointerGone()
{
    pointer_.reset();
}

std::optional<draw::Point> Presser::pointer() const
{
    return pointer_;
}

void drawButtons(draw::Canvas& canvas, const std::vector<Button>& buttons,
                 int pressed, std::optional<draw::Point> pointer)
{
    for (std::size_t place = 0; place < buttons.size(); ++place)
    {
        const Button& button = buttons[place];
        const bool down = static_cast<int>(place) == pressed;
        const bool pointed = pressed < 0 && pointer.has_value() &&
                             button.area.contains(*pointer);
        screen::drawButton(canvas, button.area, button.label, button.size,
                           buttonState(button.allowed, down, pointed));
    }
}

void drawBackdrop(draw::Canvas& canvas, int lamp)
{
    canvas.fillBox(draw::SCREEN, CAVE);
    canvas.lightScreen(lamp);
}

void drawBar(draw::Canvas& canvas, const rules::RunView& view,
             const rules::Catalog& catalog)
{
    canvas.fillBox(draw::Box{0, 0, draw::SCREEN_WIDTH, BAR_HEIGHT}, PANEL);
    canvas.drawLine(draw::Point{0, BAR_HEIGHT - 1},
                    draw::Point{draw::SCREEN_WIDTH, BAR_HEIGHT - 1}, BRASS,
                    2);
    const std::string where =
        view.level == 0 ? "Above the cave"
                        : view.level > rules::LEVELS
                              ? "The bottom of the cave"
                              : "Level " + std::to_string(view.level) + ", " +
                                    zoneName(view.level);
    const std::vector<draw::Span> stats = {
        span("Health ", DIM),
        span(std::to_string(view.health) + "/" +
                 std::to_string(view.maxHealth),
             view.health * 3 <= view.maxHealth ? DAMAGE : HEALING,
             true),
        span("   Silver ", DIM),
        span(std::to_string(view.silver), SILVER, true),
        span("   Lamp ", DIM),
        span(std::to_string(view.lamp), LIGHT, true),
        span("   Deck ", DIM),
        span(std::to_string(view.deck.size()), BRASS, true),
        span("   " + where, TEXT)};
    canvas.drawSpans(stats, draw::Box{LEFT, 0, RIGHT - LEFT, BAR_HEIGHT / 2},
                     draw::TextSize::Small, draw::Align::Left);

    // The finds, a broken one dim, along the bar's lower half
    std::vector<draw::Span> finds = {span("Finds: ", DIM)};
    if (view.finds.empty())
    {
        finds.push_back(span("none yet", DIM));
    }
    for (std::size_t find = 0; find < view.finds.size(); ++find)
    {
        const rules::Find& one = view.finds[find];
        finds.push_back(span(
            findName(catalog, one.id) + (one.broken ? " (broken)" : "") +
                (find + 1 < view.finds.size() ? ", " : ""),
            one.broken ? DIM : FIND));
    }
    canvas.drawSpans(finds,
                     draw::Box{LEFT, BAR_HEIGHT / 2 - 4, RIGHT - LEFT,
                               BAR_HEIGHT / 2},
                     draw::TextSize::Tiny, draw::Align::Left);
}

void drawHeading(draw::Canvas& canvas, const std::string& title, int y,
                 draw::Color color)
{
    const int height = canvas.lineHeight(draw::TextSize::Huge);
    canvas.drawText(title, draw::Box{LEFT, y, RIGHT - LEFT, height},
                    draw::TextSize::Huge, draw::Align::Center, color,
                    draw::Weight::SemiBold);
}

int drawWrapped(draw::Canvas& canvas, const std::string& text,
                const draw::Box& box, draw::TextSize size, draw::Color color)
{
    const int step = canvas.lineHeight(size);
    int y = box.y;
    for (const std::string& line :
         canvas.wrapText(text, box.width, size, draw::Weight::Light))
    {
        canvas.drawText(line, draw::Box{box.x, y, box.width, step}, size,
                        draw::Align::Left, color, draw::Weight::Light);
        y += step;
    }
    return y - box.y;
}

void drawCard(draw::Canvas& canvas, const rules::Catalog& catalog,
              const std::string& id, const draw::Box& box, bool allowed,
              bool lifted, int wordLines)
{
    const rules::CardDef* card = catalog.findCard(id);
    canvas.fillBox(box, lifted ? LEATHER_LIFTED : LEATHER);
    canvas.outlineBox(box, allowed ? BRASS : DIM, lifted ? 4 : 2);
    const draw::Color ink = allowed ? TEXT : DIM;
    const int inside = box.width - 2 * GAP;
    const int tiny = canvas.lineHeight(draw::TextSize::Tiny);
    const std::string title = cardName(catalog, id);
    if (card == nullptr)
    {
        canvas.drawText(title, draw::Box{box.x + GAP, box.y + 10, inside,
                                         tiny},
                        draw::TextSize::Tiny, draw::Align::Left, ink,
                        draw::Weight::SemiBold);
        return;
    }

    // From Chapter 21, its picture is on top, at its own shape, with room
    // under it for its kind and cost, its text and its rarity. From
    // playtest 12, the room for its text is as many lines as this size's
    // wordiest card takes, whatever its own, unless its own take more
    const std::vector<std::string> text = canvas.wrapText(
        card->text, inside, draw::TextSize::Tiny, draw::Weight::Light);
    const int words =
        std::max(static_cast<int>(text.size()), wordLines) * tiny;
    const draw::Box art =
        pictureBox(catalog, id, box, 4 + tiny + 6 + words + tiny + 12);
    int y = box.y + 10;
    if (art.height > 0)
    {
        canvas.drawPicture(cardPicture(catalog, id), art);
        if (!allowed)
        {
            canvas.fillBox(art, UNCHOSEN);
        }
        y = art.y + art.height;
    }

    // The name, on a banner across the picture's foot: Small if it fits,
    // and else Tiny, in as many lines as it needs, so it stays on the card,
    // and from the look survey's seams, in its kind's leather, edged in
    // brass along its top, as the hand's cards are
    const int across = box.width - 2 * PICTURE_INSET;
    const draw::Weight bold = draw::Weight::SemiBold;
    draw::TextSize size = draw::TextSize::Small;
    std::vector<std::string> name = {title};
    if (canvas.lineWidth(title, size, bold) > across - 8)
    {
        size = draw::TextSize::Tiny;
        name = canvas.wrapText(title, across - 8, size, bold);
    }
    const int row = canvas.lineHeight(size);
    const int banner = static_cast<int>(name.size()) * row + 4;
    if (art.height > 0)
    {
        y -= banner;
        canvas.fillBox(draw::Box{box.x + PICTURE_INSET, y, across, banner},
                       table::cardBanner(card->kind));
        canvas.drawLine({box.x + PICTURE_INSET, y},
                        {box.x + PICTURE_INSET + across, y}, BRASS_DULL, 1);
    }
    y += 2;
    for (const std::string& line : name)
    {
        canvas.drawText(line,
                        draw::Box{box.x + PICTURE_INSET + 4, y, across - 8,
                                  row},
                        size, draw::Align::Center, ink, bold);
        y += row;
    }
    y += 4;
    const std::string kind = kindName(card->kind) + ", " +
                             std::to_string(card->cost) + " Stamina";
    canvas.drawText(kind, draw::Box{box.x + GAP, y, inside, tiny},
                    draw::TextSize::Tiny, draw::Align::Left, DIM,
                    draw::Weight::Light);
    y += tiny + 4;
    for (const std::string& line : text)
    {
        canvas.drawText(line, draw::Box{box.x + GAP, y, inside, tiny},
                        draw::TextSize::Tiny, draw::Align::Left, ink,
                        draw::Weight::Light);
        y += tiny;
    }
    canvas.drawText(rarityName(card->rarity),
                    draw::Box{box.x + GAP, box.y + box.height - tiny - 8,
                              inside, tiny},
                    draw::TextSize::Tiny, draw::Align::Right,
                    card->rarity == rules::Rarity::Mended ? BRASS : DIM,
                    draw::Weight::Light);
}

void drawSmallCard(draw::Canvas& canvas, const rules::Catalog& catalog,
                   const std::string& id, const draw::Box& box,
                   bool allowed, bool lifted, const std::string& caption)
{
    canvas.fillBox(box, lifted ? LEATHER_LIFTED : LEATHER);
    canvas.outlineBox(box, allowed ? BRASS : DIM, lifted ? 4 : 2);
    const draw::Color ink = allowed ? TEXT : DIM;
    const int inside = box.width - GAP;
    const int tiny = canvas.lineHeight(draw::TextSize::Tiny);
    const int left = box.x + GAP / 2;
    canvas.drawText(cardName(catalog, id),
                    draw::Box{left, box.y + 6, inside, tiny},
                    draw::TextSize::Tiny, draw::Align::Left, ink,
                    draw::Weight::SemiBold);

    // As many lines of its text as fit above the caption
    const rules::CardDef* card = catalog.findCard(id);
    const int bottom = box.y + box.height - (caption.empty() ? 6 : tiny + 8);
    int y = box.y + 10 + tiny;
    if (card != nullptr)
    {
        for (const std::string& line : canvas.wrapText(
                 card->text, inside, draw::TextSize::Tiny,
                 draw::Weight::Light))
        {
            if (y + tiny > bottom)
            {
                break;
            }
            canvas.drawText(line, draw::Box{left, y, inside, tiny},
                            draw::TextSize::Tiny, draw::Align::Left, ink,
                            draw::Weight::Light);
            y += tiny;
        }
    }
    if (!caption.empty())
    {
        canvas.drawText(caption,
                        draw::Box{left, box.y + box.height - tiny - 6, inside,
                                  tiny},
                        draw::TextSize::Tiny, draw::Align::Left,
                        allowed ? BRASS : DIM, draw::Weight::SemiBold);
    }
}

std::string cardName(const rules::Catalog& catalog, const std::string& id)
{
    return words::cardName(id, catalog);
}

std::string findName(const rules::Catalog& catalog, const std::string& id)
{
    return words::findName(id, catalog);
}

std::string zoneName(int level)
{
    return words::zoneName(level);
}

std::vector<draw::Span> outcomeSpans(const rules::Event& event,
                                     const rules::Catalog& catalog)
{
    using Kind = rules::EventKind;
    const std::string amount = std::to_string(event.amount);
    const std::string less = std::to_string(-event.amount);
    switch (event.kind)
    {
    case Kind::SilverChanged:
        return event.amount > 0
                   ? std::vector{span("You gain ", TEXT),
                                 span(amount + " silver", SILVER, true)}
                   : std::vector{span("You pay ", TEXT),
                                 span(less + " silver", SILVER, true)};
    case Kind::HealthChanged:
        return event.amount > 0
                   ? std::vector{span("You heal ", TEXT),
                                 span(amount + " health", HEALING, true)}
                   : std::vector{span("You lose ", TEXT),
                                 span(less + " health", DAMAGE, true)};
    case Kind::LampChanged:
        return {span("The lamp burns brighter, by ", TEXT),
                span(amount, LIGHT, true)};
    case Kind::FindGained:
        return {span("You find the ", TEXT),
                span(findName(catalog, event.id), FIND, true)};
    case Kind::CardGained:
        return {span(cardName(catalog, event.id), BRASS, true),
                span(" joins your deck", TEXT)};
    case Kind::CardPacked:
    {
        // From Chapter 31, the words part's words, whole, with the card's
        // name in brass, as a card gained has it
        const std::string name = cardName(catalog, event.id);
        const std::string said = words::packedWords(event, catalog);
        return {span(name, BRASS, true), span(said.substr(name.size()), TEXT)};
    }
    case Kind::CardLeftBehind:
        return {span("You leave ", TEXT),
                span(cardName(catalog, event.id), BRASS, true),
                span(" behind", TEXT)};
    case Kind::CardMended:
        return {span("A card is mended into ", TEXT),
                span(cardName(catalog, event.id), BRASS, true)};
    case Kind::CardsOffered:
        return {span("A choice of ", TEXT),
                span(amount + (event.amount == 1 ? " card" : " cards"), BRASS,
                     true)};
    case Kind::RunWon:
        return {span("The expedition reaches the bottom", LIGHT, true)};
    case Kind::RunLost:
        return {span("The lamp goes out for good", DAMAGE, true)};
    default:
        return {};
    }
}

std::vector<std::vector<draw::Span>> outcomeLines(
    const std::vector<rules::Event>& events, const rules::Catalog& catalog)
{
    std::vector<std::vector<draw::Span>> lines;
    for (const rules::Event& event : events)
    {
        std::vector<draw::Span> line = outcomeSpans(event, catalog);
        if (!line.empty())
        {
            lines.push_back(line);
        }
    }
    return lines;
}

int drawSpanLines(draw::Canvas& canvas,
                  const std::vector<std::vector<draw::Span>>& lines, int x,
                  int y, int width, draw::TextSize size)
{
    const int step = canvas.lineHeight(size);
    int top = y;
    for (const std::vector<draw::Span>& line : lines)
    {
        // A line with no spans is a gap between the others
        if (line.empty())
        {
            top += step;
            continue;
        }
        for (const std::vector<draw::Span>& wrapped :
             canvas.wrapSpans(line, width, size))
        {
            canvas.drawSpans(wrapped, draw::Box{x, top, width, step}, size,
                             draw::Align::Left);
            top += step;
        }
    }
    return top - y;
}

}
