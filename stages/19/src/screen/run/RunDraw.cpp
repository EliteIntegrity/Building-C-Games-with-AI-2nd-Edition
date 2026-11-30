#include "RunDraw.h"
#include <cstddef>   // std::size_t, for places among the buttons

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

void drawButtons(draw::Canvas& canvas, const std::vector<Button>& buttons,
                 int pressed)
{
    for (std::size_t place = 0; place < buttons.size(); ++place)
    {
        const Button& button = buttons[place];
        const bool down = static_cast<int>(place) == pressed;
        canvas.fillBox(button.area, down ? LEATHER_LIFTED : LEATHER);
        canvas.outlineBox(button.area, button.allowed ? BRASS : DIM,
                          button.allowed ? 2 : 1);
        canvas.drawText(button.label, button.area, button.size,
                        draw::Align::Center, button.allowed ? TEXT : DIM,
                        draw::Weight::SemiBold);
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
              bool lifted)
{
    const rules::CardDef* card = catalog.findCard(id);
    canvas.fillBox(box, lifted ? LEATHER_LIFTED : LEATHER);
    canvas.outlineBox(box, allowed ? BRASS : DIM, lifted ? 4 : 2);
    const draw::Color ink = allowed ? TEXT : DIM;
    const int inside = box.width - 2 * GAP;
    const int name = canvas.lineHeight(draw::TextSize::Medium);

    // A name too long for the card at Small, such as Close the Shutter's,
    // is drawn Tiny, so it stays on the card
    const std::string title = cardName(catalog, id);
    const draw::TextSize size =
        canvas.lineWidth(title, draw::TextSize::Small,
                         draw::Weight::SemiBold) <= inside
            ? draw::TextSize::Small
            : draw::TextSize::Tiny;
    canvas.drawText(title, draw::Box{box.x + GAP, box.y + 10, inside, name},
                    size, draw::Align::Left, ink, draw::Weight::SemiBold);
    if (card == nullptr)
    {
        return;
    }
    const int tiny = canvas.lineHeight(draw::TextSize::Tiny);
    const std::string kind = kindName(card->kind) + ", " +
                             std::to_string(card->cost) + " Stamina";
    canvas.drawText(kind, draw::Box{box.x + GAP, box.y + 10 + name, inside,
                                    tiny},
                    draw::TextSize::Tiny, draw::Align::Left, DIM,
                    draw::Weight::Light);
    drawWrapped(canvas, card->text,
                draw::Box{box.x + GAP, box.y + 18 + name + tiny, inside,
                          box.height},
                draw::TextSize::Tiny, ink);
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
    const rules::CardDef* card = catalog.findCard(id);
    return card != nullptr && !card->name.empty() ? card->name : id;
}

std::string findName(const rules::Catalog& catalog, const std::string& id)
{
    const rules::FindDef* find = catalog.findFind(id);
    return find != nullptr && !find->name.empty() ? find->name : id;
}

std::string zoneName(int level)
{
    if (level > rules::LEVELS)
    {
        return "the bottom of the cave";
    }
    switch (rules::zoneOf(level))
    {
    case rules::Zone::Upper:
        return "the upper caves";
    case rules::Zone::Flooded:
        return "the flooded middle";
    case rules::Zone::Deep:
        return "the deep";
    }
    return "";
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
