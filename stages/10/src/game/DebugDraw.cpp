#include "DebugDraw.h"
#include <algorithm> // std::max, for where a card's text starts
#include <sstream>   // std::istringstream, to split text into words
#include "EventText.h"
#include "rules/Enemy.h"
#include "rules/EnemyName.h"

namespace game
{

namespace
{

// The colors: the text; the headings, and whatever can't be used now; the
// face of a card or the button, and of one that's pressed or picked up; an
// enemy's face; and the edge of whatever can be clicked now, which is also
// the color of what an enemy will do next
constexpr SDL_Color TEXT = {230, 220, 200, SDL_ALPHA_OPAQUE};
constexpr SDL_Color DIM = {140, 134, 124, SDL_ALPHA_OPAQUE};
constexpr SDL_Color FACE = {72, 60, 44, SDL_ALPHA_OPAQUE};
constexpr SDL_Color FACE_LIFTED = {112, 94, 66, SDL_ALPHA_OPAQUE};
constexpr SDL_Color PANEL = {36, 38, 50, SDL_ALPHA_OPAQUE};
constexpr SDL_Color EDGE = {200, 168, 104, SDL_ALPHA_OPAQUE};

// Where things go. The enemies stand in a row that ends at the right edge,
// and the hand has room for five cards
constexpr float LEFT = 64.0f;           // the left edge of the text
constexpr float RIGHT = 1216.0f;        // the right edge of the enemies
constexpr float NUMBERS_LEFT = 224.0f;  // the left edge of your numbers
constexpr float HEADING_TOP = 40.0f;
constexpr float HERO_TOP = 112.0f;
constexpr float ENEMY_TOP = 104.0f;
constexpr float EVENTS_TOP = 248.0f;
constexpr float NOTE_TOP = 480.0f;
constexpr float HAND_TOP = 512.0f;
constexpr float ENEMY_WIDTH = 256.0f;
constexpr float ENEMY_HEIGHT = 128.0f;
constexpr float CARD_WIDTH = 200.0f;
constexpr float CARD_HEIGHT = 168.0f;
constexpr float GAP = 16.0f;       // between enemies, and between cards
constexpr float PADDING = 12.0f;   // inside a card or an enemy's box
constexpr float LIFT = 16.0f;      // how far a card rises when picked up

// Where the buttons for the choice of fight go, and the space between them
constexpr float CHOICE_TOP = 312.0f;
constexpr float CHOICE_WIDTH = 320.0f;
constexpr float CHOICE_HEIGHT = 96.0f;
constexpr float CHOICE_GAP = 64.0f;

// The size of SDL's debug text, which is drawn 2 or 4 times as big here,
// and the space from one line of your numbers, of an enemy's, of a card's,
// and of the rest, to the next
constexpr float CHARACTER = SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE;
constexpr float SMALL = 2.0f;
constexpr float LARGE = 4.0f;
constexpr float HERO_LINE = 32.0f;
constexpr float ENEMY_LINE = 28.0f;
constexpr float CARD_LINE = 20.0f;
constexpr float LINE = 24.0f;

// How many of the latest events are shown, and how many characters of a
// card's name or text fit on one of its lines
constexpr std::size_t EVENTS_SHOWN = 8;
constexpr auto CARD_CHARACTERS = static_cast<std::size_t>(
    (CARD_WIDTH - 2.0f * PADDING) / (CHARACTER * SMALL));

// Sets the color for what the renderer draws next
void setColor(SDL_Renderer* renderer, const SDL_Color& color)
{
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
}

// Draws a line of debug text at this scale, with its top-left corner at
// x, y
void drawText(SDL_Renderer* renderer, float x, float y, float scale,
              const std::string& text)
{
    SDL_SetRenderScale(renderer, scale, scale);
    SDL_RenderDebugText(renderer, x / scale, y / scale, text.c_str());
    SDL_SetRenderScale(renderer, 1.0f, 1.0f);
}

// How wide a line of debug text is at this scale
float textWidth(const std::string& text, float scale)
{
    return static_cast<float>(text.size()) * CHARACTER * scale;
}

// Draws a box with this face, and an edge this many units thick
void drawBox(SDL_Renderer* renderer, const SDL_FRect& box,
             const SDL_Color& face, const SDL_Color& edge, int thickness)
{
    setColor(renderer, face);
    SDL_RenderFillRect(renderer, &box);
    setColor(renderer, edge);
    for (int ring = 0; ring < thickness; ++ring)
    {
        const float inset = static_cast<float>(ring);
        const SDL_FRect line = {box.x + inset, box.y + inset,
                                box.w - 2.0f * inset, box.h - 2.0f * inset};
        SDL_RenderRect(renderer, &line);
    }
}

// Text with a capital at its start, as a name on its own is shown, such as
// "Left Drip Bat"
std::string capitalized(std::string text)
{
    if (!text.empty() && text[0] >= 'a' && text[0] <= 'z')
    {
        text[0] = static_cast<char>(text[0] - 'a' + 'A');
    }
    return text;
}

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

// What you can see of a living enemy's next move: its kind and number in
// the Bright, such as "Next: Attack 6", its kind in the Dim, and in the
// Dark, "Next: hidden". Empty for an enemy that's dead, or that you can see
// never moves
std::string intentionText(const rules::EnemyView& enemy,
                          rules::Visibility seen)
{
    if (enemy.health <= 0)
    {
        return "";
    }
    const rules::Intention& intention = enemy.intention;
    if (!intention.kind.has_value())
    {
        return seen == rules::Visibility::Dark ? "Next: hidden" : "";
    }
    std::string text = std::string("Next: ") + moveKindName(*intention.kind);
    if (intention.amount.has_value())
    {
        text += " " + std::to_string(*intention.amount);
    }
    return text;
}

// A card's name or text in lines of at most CARD_CHARACTERS characters,
// broken between words
std::vector<std::string> wrapped(const std::string& text)
{
    return wrapText(text, CARD_CHARACTERS);
}

// Draws one line of your numbers: its label, and its value beside it
void drawHeroLine(SDL_Renderer* renderer, int line, const std::string& label,
                  const std::string& value)
{
    const float y = HERO_TOP + static_cast<float>(line) * HERO_LINE;
    drawText(renderer, LEFT, y, SMALL, label);
    drawText(renderer, NUMBERS_LEFT, y, SMALL, value);
}

}

SDL_FRect enemyArea(std::size_t place, std::size_t count)
{
    const float step = ENEMY_WIDTH + GAP;
    const float left = RIGHT + GAP - static_cast<float>(count) * step;
    return {left + static_cast<float>(place) * step, ENEMY_TOP, ENEMY_WIDTH,
            ENEMY_HEIGHT};
}

SDL_FRect cardArea(std::size_t place, bool pickedUp)
{
    return {LEFT + static_cast<float>(place) * (CARD_WIDTH + GAP),
            HAND_TOP - (pickedUp ? LIFT : 0.0f), CARD_WIDTH, CARD_HEIGHT};
}

SDL_FRect choiceArea(std::size_t place, std::size_t count)
{
    const float step = CHOICE_WIDTH + CHOICE_GAP;
    const float width = static_cast<float>(count) * step - CHOICE_GAP;
    const float left = (LEFT + RIGHT - width) / 2.0f;
    return {left + static_cast<float>(place) * step, CHOICE_TOP,
            CHOICE_WIDTH, CHOICE_HEIGHT};
}

bool isIn(float x, float y, const SDL_FRect& area)
{
    const SDL_FPoint point = {x, y};
    return SDL_PointInRectFloat(&point, &area);
}

std::vector<std::string> wrapText(const std::string& text,
                                  std::size_t characters)
{
    const std::size_t most = std::max<std::size_t>(characters, 1);
    std::vector<std::string> lines;
    std::istringstream words(text);
    std::string word;
    std::string line;
    while (words >> word)
    {
        while (word.size() > most)
        {
            if (!line.empty())
            {
                lines.push_back(line);
                line.clear();
            }
            lines.push_back(word.substr(0, most));
            word.erase(0, most);
        }
        if (!line.empty() && line.size() + 1 + word.size() > most)
        {
            lines.push_back(line);
            line.clear();
        }
        line += (line.empty() ? "" : " ") + word;
    }
    if (!line.empty())
    {
        lines.push_back(line);
    }
    return lines;
}

void drawTitle(SDL_Renderer* renderer, const std::string& title)
{
    setColor(renderer, TEXT);
    drawText(renderer, LEFT, HEADING_TOP, LARGE, title);
}

void drawLine(SDL_Renderer* renderer, float y, const std::string& text,
              bool dim)
{
    setColor(renderer, dim ? DIM : TEXT);
    drawText(renderer, LEFT, y, SMALL, text);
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

void drawHero(SDL_Renderer* renderer, const rules::FightView& view)
{
    setColor(renderer, TEXT);
    drawHeroLine(renderer, 0, "You", healthText(view.health, view.maxHealth));
    drawHeroLine(renderer, 1, "Guard", std::to_string(view.guard));
    drawHeroLine(renderer, 2, "Stamina", std::to_string(view.stamina));
    drawHeroLine(renderer, 3, "Light", lightText(view.light, view.visibility));
}

void drawEnemy(SDL_Renderer* renderer, const SDL_FRect& area,
               const rules::FightView& view, std::size_t place,
               const rules::Catalog& catalog, bool target)
{
    drawBox(renderer, area, PANEL, target ? EDGE : DIM, target ? 3 : 1);

    const rules::EnemyView& enemy = view.enemies[place];
    const std::string name =
        rules::enemyName(view, static_cast<int>(place), catalog);
    const float x = area.x + PADDING;
    const float y = area.y + 16.0f;
    setColor(renderer, enemy.health > 0 ? TEXT : DIM);
    drawText(renderer, x, y, SMALL, capitalized(name));
    drawText(renderer, x, y + ENEMY_LINE, SMALL,
             healthText(enemy.health, enemy.maxHealth));
    drawText(renderer, x, y + 2.0f * ENEMY_LINE, SMALL,
             "Guard " + std::to_string(enemy.guard));

    // What it will do next is in brass, and what the Dark hides is dim
    setColor(renderer, enemy.intention.kind.has_value() ? EDGE : DIM);
    drawText(renderer, x, y + 3.0f * ENEMY_LINE, SMALL,
             intentionText(enemy, view.visibility));
}

void drawCard(SDL_Renderer* renderer, const SDL_FRect& area,
              const rules::Card& card, const rules::Catalog& catalog,
              bool canPlay, bool lifted)
{
    drawBox(renderer, area, lifted ? FACE_LIFTED : FACE,
            canPlay ? EDGE : DIM, 1);

    const float x = area.x + PADDING;
    const rules::CardDef* def = catalog.findCard(card.id);
    if (def == nullptr)
    {
        setColor(renderer, DIM);
        drawText(renderer, x, area.y + 16.0f, SMALL, card.id);
        return;
    }

    // The text starts at the same height on every card, unless a long name,
    // such as Trim the Wick's, takes two lines and pushes it lower. The
    // cost stays at the bottom
    setColor(renderer, canPlay ? TEXT : DIM);
    float y = area.y + 16.0f;
    for (const std::string& line : wrapped(def->name))
    {
        drawText(renderer, x, y, SMALL, line);
        y += CARD_LINE;
    }
    y = std::max(area.y + 56.0f, y + 12.0f);
    for (const std::string& line : wrapped(def->text))
    {
        drawText(renderer, x, y, SMALL, line);
        y += CARD_LINE;
    }
    drawText(renderer, x, area.y + area.h - 28.0f, SMALL,
             std::to_string(def->cost) + " Stamina");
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
    float y = EVENTS_TOP + 8.0f;
    for (std::size_t i = first; i < events.size(); ++i)
    {
        y += LINE;
        drawText(renderer, LEFT, y, SMALL,
                 eventText(events[i], view, catalog));
    }
}

void drawNote(SDL_Renderer* renderer, const std::string& note)
{
    setColor(renderer, DIM);
    drawText(renderer, LEFT, NOTE_TOP, SMALL, note);
}

void drawButton(SDL_Renderer* renderer, const SDL_FRect& area,
                const std::string& label, bool allowed, bool pressed)
{
    drawBox(renderer, area, allowed && pressed ? FACE_LIFTED : FACE,
            allowed ? EDGE : DIM, 1);

    const float width = textWidth(label, SMALL);
    const float height = CHARACTER * SMALL;
    setColor(renderer, allowed ? TEXT : DIM);
    drawText(renderer, area.x + (area.w - width) / 2.0f,
             area.y + (area.h - height) / 2.0f, SMALL, label);
}

}
