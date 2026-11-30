#include "DebugFight.h"
#include <cstddef>   // std::size_t, for counting events
#include <string>    // std::string and std::to_string, for the text
#include <utility>   // std::move, to keep the catalog
#include <vector>    // std::vector, which holds the events

namespace game
{

namespace
{

// The colors of the text, the headings, and the End Turn button's face, its
// face while it's pressed, and its edge
constexpr SDL_Color TEXT = {230, 220, 200, SDL_ALPHA_OPAQUE};
constexpr SDL_Color HEADING = {140, 134, 124, SDL_ALPHA_OPAQUE};
constexpr SDL_Color BUTTON = {72, 60, 44, SDL_ALPHA_OPAQUE};
constexpr SDL_Color BUTTON_PRESSED = {112, 94, 66, SDL_ALPHA_OPAQUE};
constexpr SDL_Color BUTTON_EDGE = {200, 168, 104, SDL_ALPHA_OPAQUE};

// Where things go, in game units
constexpr float LEFT = 64.0f;          // the left edge of the text
constexpr float HEALTH_LEFT = 384.0f;  // the left edge of the health
constexpr SDL_FRect END_TURN = {992.0f, 592.0f, 224.0f, 64.0f};

// The size of SDL's debug text, which is drawn 2 or 4 times as big here
constexpr float CHARACTER = SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE;
constexpr float SMALL = 2.0f;
constexpr float LARGE = 4.0f;

// How many of the latest events are shown
constexpr std::size_t EVENTS_SHOWN = 8;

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

// Health as it's shown, such as "24 / 24 health"
std::string healthText(int health, int maxHealth)
{
    return std::to_string(health) + " / " + std::to_string(maxHealth) +
           " health";
}

// What an event says in the list of what happened
std::string eventText(const rules::Event& event)
{
    switch (event.kind)
    {
    case rules::EventKind::FightStarted:
        return "The fight begins";
    case rules::EventKind::TurnStarted:
        return "Turn " + std::to_string(event.amount) + " begins";
    case rules::EventKind::TurnEnded:
        return "You end your turn";
    }
    return "Something happened";
}

// Draws everyone's health, starting at y: yours, then each enemy's, from
// left to right. Returns the y of the last line
float drawHealth(SDL_Renderer* renderer, const rules::FightState& state,
                 const rules::Catalog& catalog, float y)
{
    setColor(renderer, TEXT);
    drawText(renderer, LEFT, y, SMALL, "You");
    drawText(renderer, HEALTH_LEFT, y, SMALL,
             healthText(state.health, state.maxHealth));

    for (const rules::Enemy& enemy : state.enemies)
    {
        y += 40.0f;
        const rules::EnemyDef* def = catalog.findEnemy(enemy.id);
        drawText(renderer, LEFT, y, SMALL,
                 def != nullptr ? def->name : enemy.id);
        drawText(renderer, HEALTH_LEFT, y, SMALL,
                 healthText(enemy.health, enemy.maxHealth));
    }
    return y;
}

// Draws the latest events under a heading at y, the oldest first
void drawEvents(SDL_Renderer* renderer,
                const std::vector<rules::Event>& events, float y)
{
    setColor(renderer, HEADING);
    drawText(renderer, LEFT, y, SMALL, "What happened");

    setColor(renderer, TEXT);
    const std::size_t first =
        events.size() > EVENTS_SHOWN ? events.size() - EVENTS_SHOWN : 0;
    for (std::size_t i = first; i < events.size(); ++i)
    {
        y += 32.0f;
        drawText(renderer, LEFT, y, SMALL, eventText(events[i]));
    }
}

// Draws the End Turn button, dimmed when ending the turn isn't allowed
void drawEndTurn(SDL_Renderer* renderer, bool allowed, bool pressed)
{
    setColor(renderer, allowed && pressed ? BUTTON_PRESSED : BUTTON);
    SDL_RenderFillRect(renderer, &END_TURN);
    setColor(renderer, allowed ? BUTTON_EDGE : HEADING);
    SDL_RenderRect(renderer, &END_TURN);

    const std::string label = "End Turn";
    const float width = static_cast<float>(label.size()) * CHARACTER * SMALL;
    const float height = CHARACTER * SMALL;
    setColor(renderer, allowed ? TEXT : HEADING);
    drawText(renderer, END_TURN.x + (END_TURN.w - width) / 2.0f,
             END_TURN.y + (END_TURN.h - height) / 2.0f, SMALL, label);
}

// Whether a point, in game units, is on the End Turn button
bool onEndTurn(float x, float y)
{
    const SDL_FPoint point = {x, y};
    return SDL_PointInRectFloat(&point, &END_TURN);
}

}

DebugFight::DebugFight(rules::Catalog catalog,
                       const rules::FightSetup& setup)
    : catalog_(std::move(catalog)), fight_(catalog_, setup)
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
            pressing_ = onEndTurn(event.button.x, event.button.y);
        }
        break;

    case SDL_EVENT_MOUSE_BUTTON_UP:
        // A click counts if it begins and ends on the button. If ending
        // the turn isn't allowed, apply() changes nothing
        if (event.button.button == SDL_BUTTON_LEFT)
        {
            if (pressing_ && onEndTurn(event.button.x, event.button.y))
            {
                fight_.apply(rules::Choice::endTurn());
            }
            pressing_ = false;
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

    setColor(renderer, TEXT);
    drawText(renderer, LEFT, 56.0f, LARGE,
             "Turn " + std::to_string(state.turn));

    const float lastLine = drawHealth(renderer, state, catalog_, 136.0f);
    drawEvents(renderer, fight_.events(), lastLine + 80.0f);
    drawEndTurn(renderer, fight_.canApply(rules::Choice::endTurn()),
                pressing_);
}

}
