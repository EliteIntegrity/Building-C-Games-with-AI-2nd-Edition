#include "FightDraw.h"
#include <algorithm> // std::max, for where a card's text starts
#include <cstddef>   // std::size_t, for places in the hand and the events
#include "DebugDraw.h"
#include "EnemyDraw.h"
#include "EventText.h"
#include "PartText.h"
#include "rules/Status.h"

namespace game
{

namespace
{

// Where things go: the left edge of your numbers, the tops of your lines,
// of the events and of the note under them, and the space inside a card
constexpr float NUMBERS_LEFT = 224.0f;
constexpr float HERO_TOP = 88.0f;
constexpr float EVENTS_TOP = 320.0f;
constexpr float NOTE_TOP = 488.0f;
constexpr float PADDING = 12.0f;

// Where a card's name starts, the lowest its text starts, and how far above
// its bottom its cost is
constexpr float CARD_NAME_TOP = 14.0f;
constexpr float CARD_TEXT_TOP = 52.0f;
constexpr float CARD_COST_UP = 26.0f;

// The space from one line of your numbers, of a card's, of a card's tiny
// text, and of the events, to the next, and how much lower tiny text sits
// in a line of the usual size
constexpr float HERO_LINE = 28.0f;
constexpr float CARD_LINE = 18.0f;
constexpr float TINY_CARD_LINE = 10.0f;
constexpr float EVENT_LINE = 24.0f;
constexpr float TINY_DROP = 4.0f;

// How many of the latest events are shown
constexpr std::size_t EVENTS_SHOWN = 6;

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
// this width, smaller when it wouldn't fit
void drawHeroLine(SDL_Renderer* renderer, int line, const std::string& label,
                  std::string value, float width)
{
    const float y = HERO_TOP + static_cast<float>(line) * HERO_LINE;
    drawText(renderer, LEFT, y, SMALL, label);
    const float scale = fitScale(value, width);
    drawText(renderer, NUMBERS_LEFT, y + (scale == TINY ? TINY_DROP : 0.0f),
             scale, value);
}

// Whether every word of the text fits on a line of this many characters
bool wordsFit(const std::string& text, std::size_t characters)
{
    std::size_t word = 0;
    for (const char letter : text + " ")
    {
        word = letter == ' ' ? 0 : word + 1;
        if (word > characters)
        {
            return false;
        }
    }
    return true;
}

// Draws lines of a card's text from this height, at this scale, as many
// as there's room for above the bottom given. Returns where the next line
// would go
float drawCardLines(SDL_Renderer* renderer, float x, float y, float bottom,
                    float scale, const std::vector<std::string>& lines)
{
    const float step = scale == SMALL ? CARD_LINE : TINY_CARD_LINE;
    for (const std::string& line : lines)
    {
        if (y + step > bottom)
        {
            break;
        }
        drawText(renderer, x, y, scale, line);
        y += step;
    }
    return y;
}

}

void drawHeading(SDL_Renderer* renderer, const rules::FightView& view)
{
    if (view.over)
    {
        setColor(renderer, EDGE);
        drawText(renderer, LEFT, HEADING_TOP, LARGE,
                 view.won ? "You've won!" : "You've lost");
    }
    else
    {
        setColor(renderer, TEXT);
        drawText(renderer, LEFT, HEADING_TOP, LARGE,
                 "Turn " + std::to_string(view.turn));
    }
}

void drawHero(SDL_Renderer* renderer, const rules::FightView& view,
              const rules::Catalog& catalog)
{
    // The values have the room up to the enemies
    const std::size_t shown = enemiesShown(view).size();
    const float right = enemyArea(0, std::max<std::size_t>(shown, 1)).x - GAP;
    const float width = right - NUMBERS_LEFT;
    setColor(renderer, TEXT);
    drawHeroLine(renderer, 0, "You", healthText(view.health, view.maxHealth),
                 width);
    drawHeroLine(renderer, 1, "Guard", std::to_string(view.guard), width);
    drawHeroLine(renderer, 2, "Stamina", std::to_string(view.stamina), width);
    drawHeroLine(renderer, 3, "Light",
                 lightText(view.light, view.visibility), width);
    drawHeroLine(renderer, 4, "Statuses",
                 listText(statusItems(view.statuses)), width);
    drawHeroLine(renderer, 5, "Finds",
                 listText(findNames(view.finds, catalog)), width);
    drawHeroLine(renderer, 6, "In play",
                 listText(cardNames(view.inPlay, catalog)), width);
    drawHeroLine(renderer, 7, "Used up",
                 listText(cardNames(view.usedUpPile, catalog)), width);
}

void drawCard(SDL_Renderer* renderer, const SDL_FRect& area,
              const rules::Card& card, const rules::Catalog& catalog,
              bool canPlay, bool lifted)
{
    drawBox(renderer, area, lifted ? FACE_LIFTED : FACE,
            canPlay ? EDGE : DIM, 1);

    const float x = area.x + PADDING;
    const float width = area.w - 2.0f * PADDING;
    const rules::CardDef* def = catalog.findCard(card.id);
    if (def == nullptr)
    {
        setColor(renderer, DIM);
        std::string id = card.id;
        drawText(renderer, x, area.y + 16.0f, fitScale(id, width), id);
        return;
    }

    // The text starts at the same height on every card, unless a long name,
    // such as Trim the Wick's, takes two lines and pushes it lower. A name
    // with a word too long for a narrow card is drawn tiny. The cost stays
    // at the bottom
    setColor(renderer, canPlay ? TEXT : DIM);
    const float costTop = area.y + area.h - CARD_COST_UP;
    const float nameScale =
        wordsFit(def->name, charactersIn(width, SMALL)) ? SMALL : TINY;
    float y = drawCardLines(
        renderer, x, area.y + CARD_NAME_TOP, costTop, nameScale,
        wrapText(def->name, charactersIn(width, nameScale)));
    y = std::max(area.y + CARD_TEXT_TOP, y + 10.0f);

    // A text with more lines than there's room for is drawn tiny, and cut
    // short if even that won't fit
    const auto room = static_cast<std::size_t>((costTop - y) / CARD_LINE);
    std::vector<std::string> lines =
        wrapText(def->text, charactersIn(width, SMALL));
    float scale = SMALL;
    if (lines.size() > room)
    {
        lines = wrapText(def->text, charactersIn(width, TINY));
        scale = TINY;
    }
    drawCardLines(renderer, x, y, costTop, scale, lines);

    std::string cost = std::to_string(def->cost) + " Stamina";
    drawText(renderer, x, costTop, fitScale(cost, width), cost);
}

void drawEvents(SDL_Renderer* renderer,
                const std::vector<rules::Event>& events,
                const rules::FightView& view, const rules::Catalog& catalog)
{
    setColor(renderer, DIM);
    drawText(renderer, LEFT, EVENTS_TOP, SMALL, "What happened");

    setColor(renderer, TEXT);
    const std::size_t first =
        events.size() > EVENTS_SHOWN ? events.size() - EVENTS_SHOWN : 0;
    float y = EVENTS_TOP;
    for (std::size_t i = first; i < events.size(); ++i)
    {
        y += EVENT_LINE;
        drawText(renderer, LEFT, y, SMALL,
                 eventText(events[i], view, catalog));
    }
}

void drawNote(SDL_Renderer* renderer, const std::string& note)
{
    setColor(renderer, DIM);
    drawText(renderer, LEFT, NOTE_TOP, SMALL, note);
}

}
