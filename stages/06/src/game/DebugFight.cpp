#include "DebugFight.h"
#include <cstddef>   // std::size_t, for places in the hand and the fight
#include <sstream>   // std::istringstream, to split a card's text into words
#include <string>    // std::string and std::to_string, for the text
#include <utility>   // std::move, to keep the catalog
#include <vector>    // std::vector, for the events and a text's lines
#include "EventText.h"
#include "rules/Card.h"
#include "rules/Choice.h"
#include "rules/Event.h"

namespace game
{

namespace
{

// The colors: the text; the headings, and whatever can't be used now; the
// face of a card or the button, and of one that's pressed or picked up; an
// enemy's face; and the edge of whatever can be clicked now
constexpr SDL_Color TEXT = {230, 220, 200, SDL_ALPHA_OPAQUE};
constexpr SDL_Color DIM = {140, 134, 124, SDL_ALPHA_OPAQUE};
constexpr SDL_Color FACE = {72, 60, 44, SDL_ALPHA_OPAQUE};
constexpr SDL_Color FACE_LIFTED = {112, 94, 66, SDL_ALPHA_OPAQUE};
constexpr SDL_Color PANEL = {36, 38, 50, SDL_ALPHA_OPAQUE};
constexpr SDL_Color EDGE = {200, 168, 104, SDL_ALPHA_OPAQUE};

// Where things go, in game units. The enemies stand in a row that ends at
// the right edge, and the hand has room for five cards
constexpr float LEFT = 64.0f;           // the left edge of the text
constexpr float RIGHT = 1216.0f;        // the right edge of the enemies
constexpr float NUMBERS_LEFT = 224.0f;  // the left edge of your numbers
constexpr float HEADING_TOP = 40.0f;
constexpr float HERO_TOP = 112.0f;
constexpr float ENEMY_TOP = 104.0f;
constexpr float EVENTS_TOP = 248.0f;
constexpr float HAND_TOP = 512.0f;
constexpr SDL_FRect BUTTON_AREA = {992.0f, 400.0f, 224.0f, 64.0f};
constexpr float ENEMY_WIDTH = 256.0f;
constexpr float ENEMY_HEIGHT = 128.0f;
constexpr float CARD_WIDTH = 200.0f;
constexpr float CARD_HEIGHT = 168.0f;
constexpr float GAP = 16.0f;       // between enemies, and between cards
constexpr float PADDING = 12.0f;   // inside a card or an enemy's box
constexpr float LIFT = 16.0f;      // how far a card rises when picked up

// The size of SDL's debug text, which is drawn 2 or 4 times as big here,
// and the space from one line of your numbers, and of the rest, to the next
constexpr float CHARACTER = SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE;
constexpr float SMALL = 2.0f;
constexpr float LARGE = 4.0f;
constexpr float HERO_LINE = 32.0f;
constexpr float LINE = 24.0f;

// How many of the latest events are shown, and how many characters of a
// card's text fit on one of its lines
constexpr std::size_t EVENTS_SHOWN = 8;
constexpr auto CARD_LINE = static_cast<std::size_t>(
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

// Health as it's shown, such as "24 / 24 health"
std::string healthText(int health, int maxHealth)
{
    return std::to_string(health) + " / " + std::to_string(maxHealth) +
           " health";
}

// A card's text in lines of at most CARD_LINE characters, broken between
// words
std::vector<std::string> wrapped(const std::string& text)
{
    std::vector<std::string> lines;
    std::istringstream words(text);
    std::string word;
    std::string line;
    while (words >> word)
    {
        if (!line.empty() && line.size() + 1 + word.size() > CARD_LINE)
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

// Where the enemy at this place goes, in a row of this many
SDL_FRect enemyArea(std::size_t place, std::size_t count)
{
    const float step = ENEMY_WIDTH + GAP;
    const float left = RIGHT + GAP - static_cast<float>(count) * step;
    return {left + static_cast<float>(place) * step, ENEMY_TOP, ENEMY_WIDTH,
            ENEMY_HEIGHT};
}

// Where the card at this place in the hand goes, a little higher when it's
// picked up
SDL_FRect cardArea(std::size_t place, bool pickedUp)
{
    return {LEFT + static_cast<float>(place) * (CARD_WIDTH + GAP),
            HAND_TOP - (pickedUp ? LIFT : 0.0f), CARD_WIDTH, CARD_HEIGHT};
}

// Whether a point, in game units, is in this area
bool isIn(float x, float y, const SDL_FRect& area)
{
    const SDL_FPoint point = {x, y};
    return SDL_PointInRectFloat(&point, &area);
}

// Draws your health, Guard and Stamina
void drawHero(SDL_Renderer* renderer, const rules::FightState& state)
{
    setColor(renderer, TEXT);
    drawText(renderer, LEFT, HERO_TOP, SMALL, "You");
    drawText(renderer, NUMBERS_LEFT, HERO_TOP, SMALL,
             healthText(state.health, state.maxHealth));
    drawText(renderer, LEFT, HERO_TOP + HERO_LINE, SMALL, "Guard");
    drawText(renderer, NUMBERS_LEFT, HERO_TOP + HERO_LINE, SMALL,
             std::to_string(state.guard));
    drawText(renderer, LEFT, HERO_TOP + 2.0f * HERO_LINE, SMALL, "Stamina");
    drawText(renderer, NUMBERS_LEFT, HERO_TOP + 2.0f * HERO_LINE, SMALL,
             std::to_string(state.stamina));
}

// Draws an enemy: its name, health and Guard. Its edge is thick when the
// picked-up card can be played at it, and it's dimmed once it's dead
void drawEnemy(SDL_Renderer* renderer, const SDL_FRect& area,
               const rules::Enemy& enemy, const rules::Catalog& catalog,
               bool target)
{
    drawBox(renderer, area, PANEL, target ? EDGE : DIM, target ? 3 : 1);

    const rules::EnemyDef* def = catalog.findEnemy(enemy.id);
    const float x = area.x + PADDING;
    setColor(renderer, enemy.health > 0 ? TEXT : DIM);
    drawText(renderer, x, area.y + 16.0f, SMALL,
             def != nullptr ? def->name : enemy.id);
    drawText(renderer, x, area.y + 48.0f, SMALL,
             healthText(enemy.health, enemy.maxHealth));
    drawText(renderer, x, area.y + 80.0f, SMALL,
             "Guard " + std::to_string(enemy.guard));
}

// Draws a card from the hand: its name, its text and its cost. Its edge is
// bright when it can be played, and its face lighter while it's lifted,
// which is while it's pressed or picked up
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

    setColor(renderer, canPlay ? TEXT : DIM);
    drawText(renderer, x, area.y + 16.0f, SMALL, def->name);
    float y = area.y + 56.0f;
    for (const std::string& line : wrapped(def->text))
    {
        drawText(renderer, x, y, SMALL, line);
        y += LINE;
    }
    drawText(renderer, x, area.y + area.h - 32.0f, SMALL,
             std::to_string(def->cost) + " Stamina");
}

// Draws the latest events under a heading, the oldest first
void drawEvents(SDL_Renderer* renderer, const rules::Fight& fight,
                const rules::Catalog& catalog)
{
    setColor(renderer, DIM);
    drawText(renderer, LEFT, EVENTS_TOP, SMALL, "What happened");

    setColor(renderer, TEXT);
    const std::vector<rules::Event>& events = fight.events();
    const std::size_t first =
        events.size() > EVENTS_SHOWN ? events.size() - EVENTS_SHOWN : 0;
    float y = EVENTS_TOP + 8.0f;
    for (std::size_t i = first; i < events.size(); ++i)
    {
        y += LINE;
        drawText(renderer, LEFT, y, SMALL,
                 eventText(events[i], fight.state(), catalog));
    }
}

// Draws the button with this label: with a bright edge when it can be
// clicked, and a lighter face while it's pressed
void drawButton(SDL_Renderer* renderer, const std::string& label,
                bool allowed, bool pressed)
{
    drawBox(renderer, BUTTON_AREA, allowed && pressed ? FACE_LIFTED : FACE,
            allowed ? EDGE : DIM, 1);

    const float width = static_cast<float>(label.size()) * CHARACTER * SMALL;
    const float height = CHARACTER * SMALL;
    setColor(renderer, allowed ? TEXT : DIM);
    drawText(renderer, BUTTON_AREA.x + (BUTTON_AREA.w - width) / 2.0f,
             BUTTON_AREA.y + (BUTTON_AREA.h - height) / 2.0f, SMALL, label);
}

}

DebugFight::DebugFight(rules::Catalog catalog,
                       const rules::FightSetup& setup)
    : catalog_(std::move(catalog)), setup_(setup), fight_(catalog_, setup_)
{
}

const char* DebugFight::title() const
{
    return "Wickdown";
}

bool DebugFight::handle(const SDL_Event& event)
{
    switch (event.type)
    {
    case SDL_EVENT_KEY_DOWN:
        if (event.key.key == SDLK_ESCAPE)
        {
            return false;
        }
        break;

    case SDL_EVENT_MOUSE_BUTTON_DOWN:
        if (event.button.button == SDL_BUTTON_LEFT)
        {
            pressed_ = spotAt(event.button.x, event.button.y);
        }
        break;

    case SDL_EVENT_MOUSE_BUTTON_UP:
        // A click counts if it begins and ends on the same spot
        if (event.button.button == SDL_BUTTON_LEFT)
        {
            const Spot pressed = pressed_;
            pressed_ = Spot{};
            const Spot released = spotAt(event.button.x, event.button.y);
            if (released == pressed)
            {
                click(released);
            }
        }
        break;

    default:
        break;
    }
    return true;
}

void DebugFight::draw(SDL_Renderer* renderer)
{
    const rules::FightState& state = fight_.state();

    if (state.won)
    {
        setColor(renderer, EDGE);
        drawText(renderer, LEFT, HEADING_TOP, LARGE, "You've won!");
    }
    else
    {
        setColor(renderer, TEXT);
        drawText(renderer, LEFT, HEADING_TOP, LARGE,
                 "Turn " + std::to_string(state.turn));
    }

    drawHero(renderer, state);
    for (std::size_t place = 0; place < state.enemies.size(); ++place)
    {
        const bool target =
            picked_ != NO_CARD &&
            fight_.canApply(
                rules::Choice::play(picked_, static_cast<int>(place)));
        drawEnemy(renderer, enemyArea(place, state.enemies.size()),
                  state.enemies[place], catalog_, target);
    }
    drawEvents(renderer, fight_, catalog_);

    for (std::size_t place = 0; place < state.hand.size(); ++place)
    {
        const int at = static_cast<int>(place);
        const bool lifted =
            at == picked_ || pressed_ == Spot{Spot::Kind::Card, at};
        drawCard(renderer, cardArea(place, at == picked_), state.hand[place],
                 catalog_, playable(at), lifted);
    }

    const bool pressed = pressed_ == Spot{Spot::Kind::Button};
    if (state.over)
    {
        drawButton(renderer, "Start Again", true, pressed);
    }
    else
    {
        drawButton(renderer, "End Turn",
                   fight_.canApply(rules::Choice::endTurn()), pressed);
    }
}

DebugFight::Spot DebugFight::spotAt(float x, float y) const
{
    if (isIn(x, y, BUTTON_AREA))
    {
        return Spot{Spot::Kind::Button};
    }

    const rules::FightState& state = fight_.state();
    for (std::size_t place = 0; place < state.enemies.size(); ++place)
    {
        if (isIn(x, y, enemyArea(place, state.enemies.size())))
        {
            return Spot{Spot::Kind::Enemy, static_cast<int>(place)};
        }
    }
    for (std::size_t place = 0; place < state.hand.size(); ++place)
    {
        const int at = static_cast<int>(place);
        if (isIn(x, y, cardArea(place, at == picked_)))
        {
            return Spot{Spot::Kind::Card, at};
        }
    }
    return Spot{};
}

void DebugFight::click(const Spot& spot)
{
    switch (spot.kind)
    {
    case Spot::Kind::Card:
        clickCard(spot.place);
        break;

    case Spot::Kind::Enemy:
        // The picked-up card is played at the enemy, if it can be. If not,
        // it stays picked up
        if (picked_ != NO_CARD &&
            fight_.apply(rules::Choice::play(picked_, spot.place)))
        {
            picked_ = NO_CARD;
        }
        break;

    case Spot::Kind::Button:
        if (fight_.state().over)
        {
            restart();
        }
        else
        {
            fight_.apply(rules::Choice::endTurn());
            picked_ = NO_CARD;
        }
        break;

    case Spot::Kind::Nothing:
        // A click on nothing puts the picked-up card back
        picked_ = NO_CARD;
        break;
    }
}

void DebugFight::clickCard(int place)
{
    // A click on the picked-up card puts it back
    if (place == picked_)
    {
        picked_ = NO_CARD;
        return;
    }

    picked_ = NO_CARD;
    const rules::Card& card =
        fight_.state().hand[static_cast<std::size_t>(place)];
    const rules::CardDef* def = catalog_.findCard(card.id);
    if (def == nullptr)
    {
        return;
    }
    if (!rules::needsTarget(*def))
    {
        fight_.apply(rules::Choice::play(place, rules::NO_TARGET));
    }
    else if (playable(place))
    {
        picked_ = place;
    }
}

bool DebugFight::playable(int place) const
{
    if (fight_.canApply(rules::Choice::play(place, rules::NO_TARGET)))
    {
        return true;
    }
    const int enemies = static_cast<int>(fight_.state().enemies.size());
    for (int target = 0; target < enemies; ++target)
    {
        if (fight_.canApply(rules::Choice::play(place, target)))
        {
            return true;
        }
    }
    return false;
}

void DebugFight::restart()
{
    fight_ = rules::Fight(catalog_, setup_);
    picked_ = NO_CARD;
}

}
