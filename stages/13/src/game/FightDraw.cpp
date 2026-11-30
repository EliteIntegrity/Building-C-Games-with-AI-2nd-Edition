#include "FightDraw.h"
#include <algorithm> // std::max, for where a card's text starts
#include "DebugDraw.h"
#include "EventText.h"
#include "rules/Enemy.h"
#include "rules/EnemyName.h"
#include "rules/Status.h"

namespace game
{

namespace
{

// Where things go: the left edge of your numbers, the tops of your lines,
// of the events and of the note under them, and the space inside a card or
// an enemy's box, and inside a narrow enemy's box
constexpr float NUMBERS_LEFT = 224.0f;
constexpr float HERO_TOP = 88.0f;
constexpr float EVENTS_TOP = 320.0f;
constexpr float NOTE_TOP = 488.0f;
constexpr float PADDING = 12.0f;
constexpr float NARROW_PADDING = 8.0f;

// The tab on the top edge of a box of an enemy that has just arrived: what
// it says, the space around its text, how far in from the box's right-hand
// corner it is, and how far down into the box it reaches
constexpr const char* ARRIVED_LABEL = "Arrived";
constexpr float TAB_PADDING = 4.0f;
constexpr float TAB_INSET = 8.0f;
constexpr float TAB_OVERLAP = 6.0f;

// Where a card's name starts, the lowest its text starts, and how far above
// its bottom its cost is
constexpr float CARD_NAME_TOP = 14.0f;
constexpr float CARD_TEXT_TOP = 52.0f;
constexpr float CARD_COST_UP = 26.0f;

// The space from one line of your numbers, of an enemy's, of a narrow
// enemy's, of a card's, of tiny text, of a card's tiny text, and of the
// events, to the next, and how much lower tiny text sits in a line of the
// usual size
constexpr float HERO_LINE = 28.0f;
constexpr float ENEMY_LINE = 28.0f;
constexpr float NARROW_ENEMY_LINE = 16.0f;
constexpr float CARD_LINE = 18.0f;
constexpr float TINY_LINE = 12.0f;
constexpr float TINY_CARD_LINE = 10.0f;
constexpr float EVENT_LINE = 24.0f;
constexpr float TINY_DROP = 4.0f;

// How many of the latest events are shown
constexpr std::size_t EVENTS_SHOWN = 6;

// The statuses' names, as they're shown, in the order of rules::STATUSES
const char* const STATUS_NAMES[] = {"Might", "Footing", "Bleed", "Shaken",
                                    "Exposed"};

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

// The name of a kind of move, as an intention shows it
const char* moveKindName(rules::MoveKind kind)
{
    switch (kind)
    {
    case rules::MoveKind::Attack:
        return "Attack";
    case rules::MoveKind::Guard:
        return "Guard";
    case rules::MoveKind::Trick:
        return "Trick";
    }
    return "Move";
}

// What you can see of what a living enemy will do in the enemies' turn:
// whether it will act at all, whatever the Light, as in "Next: won't act",
// and of a move it will make, its kind and number in the Bright, such as
// "Next: Attack 6", its kind in the Dim, and in the Dark, "Next: hidden".
// Empty for an enemy that's dead
std::string intentionText(const rules::EnemyView& enemy)
{
    if (enemy.health <= 0)
    {
        return "";
    }
    const rules::Intention& intention = enemy.intention;
    if (!intention.acts)
    {
        return "Next: won't act";
    }
    if (!intention.kind.has_value())
    {
        return "Next: hidden";
    }
    std::string text = std::string("Next: ") + moveKindName(*intention.kind);
    if (intention.amount.has_value())
    {
        text += " " + std::to_string(*intention.amount);
    }
    return text;
}

// How many times an attack's hit lands, where that shows and it's more than
// once, as the line under its number says it: "hits twice" or "hits 3
// times". Empty otherwise
std::string hitsText(const rules::Intention& intention)
{
    if (!intention.hits.has_value() || *intention.hits <= 1)
    {
        return "";
    }
    if (*intention.hits == 2)
    {
        return "hits twice";
    }
    return "hits " + std::to_string(*intention.hits) + " times";
}

// Someone's statuses as they're shown, each with its points, such as
// "Might 2" and "Bleed 3", in order. None for no statuses
std::vector<std::string> statusItems(const rules::StatusPoints& points)
{
    std::vector<std::string> items;
    std::size_t place = 0;
    for (const rules::Status status : rules::STATUSES)
    {
        if (points[status] != 0)
        {
            items.push_back(std::string(STATUS_NAMES[place]) + " " +
                            std::to_string(points[status]));
        }
        ++place;
    }
    return items;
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

// Draws an enemy's statuses from this height, in the box's width, after
// this much space at its left: on one line in the usual size when they fit
// and the box isn't narrow, or else in tiny lines
void drawStatuses(SDL_Renderer* renderer, const SDL_FRect& area, float y,
                  float padding, bool narrow,
                  const rules::StatusPoints& points)
{
    const std::vector<std::string> items = statusItems(points);
    const float width = area.w - 2.0f * padding;
    std::vector<std::string> lines =
        packItems(items, charactersIn(width, SMALL));
    float scale = SMALL;
    if (narrow || lines.size() > 1)
    {
        lines = packItems(items, charactersIn(width, TINY));
        scale = TINY;
    }
    for (const std::string& line : lines)
    {
        drawText(renderer, area.x + padding, y, scale, line);
        y += scale == SMALL ? ENEMY_LINE : TINY_LINE;
    }
}

// Draws the tab on the top edge of an enemy's box, near its right-hand
// corner, that says the enemy has just arrived, its text tiny on a narrow
// box
void drawArrivedTab(SDL_Renderer* renderer, const SDL_FRect& area,
                    bool narrow)
{
    const float scale = narrow ? TINY : SMALL;
    const float width = textWidth(ARRIVED_LABEL, scale) + 2.0f * TAB_PADDING;
    const float height = textHeight(scale) + 2.0f * TAB_PADDING;
    const SDL_FRect tab = {area.x + area.w - TAB_INSET - width,
                           area.y + TAB_OVERLAP - height, width, height};
    drawBox(renderer, tab, FACE_LIFTED, EDGE, 1);
    setColor(renderer, TEXT);
    drawText(renderer, tab.x + TAB_PADDING, tab.y + TAB_PADDING, scale,
             ARRIVED_LABEL);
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

std::vector<std::size_t> enemiesShown(const rules::FightView& view)
{
    // The dead keep their places in the View, so a fight that calls enemies
    // in can hold more than the row has room for. Then only the living,
    // no more than MOST_ENEMIES, have boxes
    const bool roomy = view.enemies.size() <= ROOMY_ENEMIES;
    std::vector<std::size_t> shown;
    for (std::size_t place = 0; place < view.enemies.size(); ++place)
    {
        if (roomy || view.enemies[place].health > 0)
        {
            shown.push_back(place);
        }
    }
    return shown;
}

std::vector<bool> newArrivals(const std::vector<rules::Event>& events,
                              std::size_t enemies)
{
    // From the latest event back to the last TurnEnded, or to the first
    std::vector<bool> arrived(enemies, false);
    for (auto event = events.rbegin(); event != events.rend(); ++event)
    {
        if (event->kind == rules::EventKind::TurnEnded)
        {
            break;
        }
        const auto place = static_cast<std::size_t>(event->who);
        if (event->kind == rules::EventKind::Arrived && event->who >= 0 &&
            place < enemies)
        {
            arrived[place] = true;
        }
    }
    return arrived;
}

void drawEnemy(SDL_Renderer* renderer, const SDL_FRect& area,
               const rules::FightView& view, std::size_t place,
               const rules::Catalog& catalog, bool target, bool arrived)
{
    drawBox(renderer, area, PANEL, target ? EDGE : DIM, target ? 3 : 1);

    // A narrow box, in a crowded row, has tiny text, closer together
    const bool narrow = area.w < ENEMY_WIDTH;
    const float scale = narrow ? TINY : SMALL;
    const float line = narrow ? NARROW_ENEMY_LINE : ENEMY_LINE;
    const float padding = narrow ? NARROW_PADDING : PADDING;

    const rules::EnemyView& enemy = view.enemies[place];
    const std::string name =
        rules::enemyName(view, static_cast<int>(place), catalog);
    const float x = area.x + padding;
    const float y = area.y + padding;
    setColor(renderer, enemy.health > 0 ? TEXT : DIM);
    drawText(renderer, x, y, scale, capitalized(name));
    drawText(renderer, x, y + line, scale,
             healthText(enemy.health, enemy.maxHealth));
    drawText(renderer, x, y + 2.0f * line, scale,
             "Guard " + std::to_string(enemy.guard));

    // What it will do, or that it won't act, is in brass, with how many
    // times an attack lands under it when that's more than once, and what
    // the Dark hides is dim. A fight that's over has nothing more to show.
    // The statuses come after
    float statusLine = 4.0f;
    if (!view.over)
    {
        const rules::Intention& intention = enemy.intention;
        const bool hidden = intention.acts && !intention.kind.has_value();
        setColor(renderer, hidden ? DIM : EDGE);
        drawText(renderer, x, y + 3.0f * line, scale, intentionText(enemy));
        const std::string hits = hitsText(intention);
        if (enemy.health > 0 && !hits.empty())
        {
            drawText(renderer, x, y + 4.0f * line, scale, hits);
            statusLine = 5.0f;
        }
    }
    setColor(renderer, enemy.health > 0 ? TEXT : DIM);
    drawStatuses(renderer, area, y + statusLine * line, padding, narrow,
                 enemy.statuses);

    if (arrived && enemy.health > 0)
    {
        drawArrivedTab(renderer, area, narrow);
    }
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
