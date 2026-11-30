#include "FightDraw.h"
#include <algorithm> // std::max, for where a card's text starts
#include <cstddef>   // std::size_t, for places in the hand and the events
#include <sstream>   // std::istringstream, to split a name into words
#include "DebugDraw.h"
#include "EnemyDraw.h"
#include "rules/Status.h"
#include "screen/EventText.h"
#include "screen/PartText.h"

namespace screen::debug
{

namespace
{

// Where things go: the left edge of your numbers, the tops of your lines,
// of the events and of the note under them, and the width of an event's
// line, up to the buttons
constexpr int NUMBERS_LEFT = 224;
constexpr int HERO_TOP = 88;
constexpr int EVENTS_TOP = 320;
constexpr int NOTE_TOP = 488;
constexpr int EVENTS_WIDTH = BUTTON_AREA.x - GAP - LEFT;

// The step from one line of your numbers to the next, and of the events
constexpr int HERO_LINE = 28;
constexpr int EVENT_LINE = 24;

// How many of the latest events are shown
constexpr std::size_t EVENTS_SHOWN = 6;

// A card's insides: the space between its sides and its text, where its
// name starts, the lowest its text starts, how far above its bottom its
// cost is, and the space under its name
constexpr int CARD_PADDING = 12;
constexpr int CARD_NAME_TOP = 10;
constexpr int CARD_TEXT_TOP = 46;
constexpr int CARD_COST_UP = 32;
constexpr int NAME_GAP = 6;

// The step from one line of a card's name to the next, in Small text and in
// Tiny, and of its text
constexpr int NAME_ROW = 24;
constexpr int TINY_NAME_ROW = 18;
constexpr int CARD_ROW = 22;
constexpr int TINY_CARD_ROW = 17;

// Health as it's shown, such as "24 / 24 health"
std::string healthText(int health, int maxHealth)
{
    return std::to_string(health) + " / " + std::to_string(maxHealth) +
           " health";
}

// The Light as it's shown, with what the lamp lets you see, such as
// "6 (Bright)"
std::string lightText(int light, rules::Visibility seen)
{
    const char* name = "Dark";
    if (seen == rules::Visibility::Bright)
    {
        name = "Bright";
    }
    else if (seen == rules::Visibility::Dim)
    {
        name = "Dim";
    }
    return std::to_string(light) + " (" + name + ")";
}

// Names joined with commas, or "none" when there are none
std::string listText(const std::vector<std::string>& names)
{
    if (names.empty())
    {
        return "none";
    }
    std::string text;
    for (const std::string& name : names)
    {
        text += (text.empty() ? "" : ", ") + name;
    }
    return text;
}

// The names of a pile's cards, from the catalog, or their ids when it
// doesn't have them
std::vector<std::string> cardNames(const std::vector<rules::Card>& pile,
                                   const rules::Catalog& catalog)
{
    std::vector<std::string> names;
    for (const rules::Card& card : pile)
    {
        const rules::CardDef* def = catalog.findCard(card.id);
        names.push_back(def != nullptr ? def->name : card.id);
    }
    return names;
}

// The names of your finds, from the catalog, with the broken ones marked
std::vector<std::string> findNames(const std::vector<rules::Find>& finds,
                                   const rules::Catalog& catalog)
{
    std::vector<std::string> names;
    for (const rules::Find& find : finds)
    {
        const rules::FindDef* def = catalog.findFind(find.id);
        const std::string name = def != nullptr ? def->name : find.id;
        names.push_back(find.broken ? name + " (broken)" : name);
    }
    return names;
}

// Draws one line of your numbers: its label, and its value beside it, in
// this width, Tiny when it wouldn't fit
void drawHeroLine(draw::Canvas& canvas, int line, const std::string& label,
                  std::string value, int width)
{
    const int y = HERO_TOP + line * HERO_LINE;
    canvas.drawText(label, {LEFT, y, NUMBERS_LEFT - LEFT, HERO_LINE},
                    draw::TextSize::Small, draw::Align::Left, TEXT,
                    draw::Weight::Light);
    const draw::TextSize size = fitSize(canvas, value, width);
    canvas.drawText(value, {NUMBERS_LEFT, y, width, HERO_LINE}, size,
                    draw::Align::Left, TEXT, draw::Weight::Light);
}

// Whether every word of the text fits on a line this wide at this size
bool wordsFit(const draw::Canvas& canvas, const std::string& text, int width,
              draw::TextSize size)
{
    std::istringstream words(text);
    std::string word;
    while (words >> word)
    {
        if (canvas.lineWidth(word, size, draw::Weight::SemiBold) > width)
        {
            return false;
        }
    }
    return true;
}

// Draws lines of a card at this size, the first in this box and each after
// it the box's height lower, as many as there's room for above the bottom
// given. Returns where the next line would go
int drawCardLines(draw::Canvas& canvas, const draw::Box& lines, int bottom,
                  draw::TextSize size, const std::vector<std::string>& texts,
                  draw::Color color, draw::Weight weight)
{
    int y = lines.y;
    for (const std::string& text : texts)
    {
        if (y + lines.height > bottom)
        {
            break;
        }
        canvas.drawText(text, {lines.x, y, lines.width, lines.height}, size,
                        draw::Align::Left, color, weight);
        y += lines.height;
    }
    return y;
}

}

void drawHeading(draw::Canvas& canvas, const rules::FightView& view)
{
    if (view.over)
    {
        drawTitle(canvas, view.won ? "You've won!" : "You've lost", EDGE);
    }
    else
    {
        drawTitle(canvas, "Turn " + std::to_string(view.turn));
    }
}

void drawHero(draw::Canvas& canvas, const rules::FightView& view,
              const rules::Catalog& catalog)
{
    // The values have the room up to the enemies
    const std::size_t shown = enemiesShown(view).size();
    const int right = enemyArea(0, std::max<std::size_t>(shown, 1)).x - GAP;
    const int width = right - NUMBERS_LEFT;
    drawHeroLine(canvas, 0, "You", healthText(view.health, view.maxHealth),
                 width);
    drawHeroLine(canvas, 1, "Guard", std::to_string(view.guard), width);
    drawHeroLine(canvas, 2, "Stamina", std::to_string(view.stamina), width);
    drawHeroLine(canvas, 3, "Light", lightText(view.light, view.visibility),
                 width);
    drawHeroLine(canvas, 4, "Statuses", listText(statusItems(view.statuses)),
                 width);
    drawHeroLine(canvas, 5, "Finds", listText(findNames(view.finds, catalog)),
                 width);
    drawHeroLine(canvas, 6, "In play",
                 listText(cardNames(view.inPlay, catalog)), width);
    drawHeroLine(canvas, 7, "Used up",
                 listText(cardNames(view.usedUpPile, catalog)), width);
}

void drawCard(draw::Canvas& canvas, const draw::Box& area,
              const rules::Card& card, const rules::Catalog& catalog,
              bool canPlay, bool lifted)
{
    using draw::TextSize;
    drawBox(canvas, area, lifted ? FACE_LIFTED : FACE, canPlay ? EDGE : DIM,
            1);

    const int x = area.x + CARD_PADDING;
    const int width = area.width - 2 * CARD_PADDING;
    const rules::CardDef* def = catalog.findCard(card.id);
    if (def == nullptr)
    {
        std::string id = card.id;
        const TextSize size = fitSize(canvas, id, width);
        canvas.drawText(id, {x, area.y + CARD_NAME_TOP, width, NAME_ROW},
                        size, draw::Align::Left, DIM, draw::Weight::Light);
        return;
    }

    // The text starts at the same height on every card, unless a long name
    // takes two lines and pushes it lower. A name with a word too long for
    // a narrow card is drawn Tiny. The cost stays at the bottom
    const draw::Color color = canPlay ? TEXT : DIM;
    const int costTop = area.y + area.height - CARD_COST_UP;
    const bool roomy = wordsFit(canvas, def->name, width, TextSize::Small);
    const TextSize nameSize = roomy ? TextSize::Small : TextSize::Tiny;
    int y = drawCardLines(
        canvas,
        {x, area.y + CARD_NAME_TOP, width, roomy ? NAME_ROW : TINY_NAME_ROW},
        costTop, nameSize,
        canvas.wrapText(def->name, width, nameSize, draw::Weight::SemiBold),
        color, draw::Weight::SemiBold);
    y = std::max(area.y + CARD_TEXT_TOP, y + NAME_GAP);

    // A text with more lines than there's room for is drawn Tiny, and cut
    // short if even that won't fit
    const int room = (costTop - y) / CARD_ROW;
    std::vector<std::string> lines = canvas.wrapText(
        def->text, width, TextSize::Small, draw::Weight::Light);
    TextSize size = TextSize::Small;
    int row = CARD_ROW;
    if (static_cast<int>(lines.size()) > room)
    {
        lines = canvas.wrapText(def->text, width, TextSize::Tiny,
                                draw::Weight::Light);
        size = TextSize::Tiny;
        row = TINY_CARD_ROW;
    }
    drawCardLines(canvas, {x, y, width, row}, costTop, size, lines, color,
                  draw::Weight::Light);

    std::string cost = std::to_string(def->cost) + " Stamina";
    const TextSize costSize = fitSize(canvas, cost, width);
    canvas.drawText(cost, {x, costTop, width, NAME_ROW}, costSize,
                    draw::Align::Left, color, draw::Weight::Light);
}

void drawEvents(draw::Canvas& canvas, const std::vector<rules::Event>& events,
                const rules::FightView& view, const rules::Catalog& catalog)
{
    canvas.drawText("What happened", {LEFT, EVENTS_TOP, EVENTS_WIDTH,
                                      EVENT_LINE},
                    draw::TextSize::Small, draw::Align::Left, DIM,
                    draw::Weight::Light);
    const std::size_t first =
        events.size() > EVENTS_SHOWN ? events.size() - EVENTS_SHOWN : 0;
    int y = EVENTS_TOP;
    for (std::size_t place = first; place < events.size(); ++place)
    {
        y += EVENT_LINE;
        canvas.drawText(eventText(events[place], view, catalog),
                        {LEFT, y, EVENTS_WIDTH, EVENT_LINE},
                        draw::TextSize::Small, draw::Align::Left, TEXT,
                        draw::Weight::Light);
    }
}

void drawNote(draw::Canvas& canvas, const std::string& note)
{
    if (!note.empty())
    {
        canvas.drawText(note, {LEFT, NOTE_TOP, EVENTS_WIDTH, EVENT_LINE},
                        draw::TextSize::Small, draw::Align::Left, DIM,
                        draw::Weight::Light);
    }
}

}
