#include "DebugDraw.h"
#include <algorithm> // std::max, for how many characters fit
#include <sstream>   // std::istringstream, to split text into words

namespace game
{

namespace
{

// The size of a character of SDL's debug text, at its own scale
constexpr float CHARACTER = SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE;

// Where the enemies go, and the height of an enemy's box, which has room
// for its statuses under an attack that hits more than once, with two tiny
// lines of the parts of its number between. Its usual width is in
// DebugDraw.h
constexpr float ENEMY_TOP = 88.0f;
constexpr float ENEMY_HEIGHT = 208.0f;

// Where the hand goes, the size of a card when there's room to spare, the
// space between cards when there isn't, and how far a card rises when it's
// picked up
constexpr float HAND_TOP = 520.0f;
constexpr float HAND_WIDTH = RIGHT - LEFT;
constexpr float CARD_WIDTH = 200.0f;
constexpr float CARD_HEIGHT = 168.0f;
constexpr float NARROW_GAP = 8.0f;
constexpr float LIFT = 16.0f;
constexpr std::size_t ROOMY_HAND = 5;

}

void setColor(SDL_Renderer* renderer, const SDL_Color& color)
{
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
}

void drawText(SDL_Renderer* renderer, float x, float y, float scale,
              const std::string& text)
{
    SDL_SetRenderScale(renderer, scale, scale);
    SDL_RenderDebugText(renderer, x / scale, y / scale, text.c_str());
    SDL_SetRenderScale(renderer, 1.0f, 1.0f);
}

float textWidth(const std::string& text, float scale)
{
    return static_cast<float>(text.size()) * CHARACTER * scale;
}

std::size_t charactersIn(float width, float scale)
{
    return static_cast<std::size_t>(std::max(width, 0.0f) /
                                    (CHARACTER * scale));
}

float textHeight(float scale)
{
    return CHARACTER * scale;
}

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

std::string capitalized(std::string text)
{
    if (!text.empty() && text[0] >= 'a' && text[0] <= 'z')
    {
        text[0] = static_cast<char>(text[0] - 'a' + 'A');
    }
    return text;
}

SDL_FRect enemyArea(std::size_t place, std::size_t count)
{
    // A longer row starts where ROOMY_ENEMIES boxes of the usual width
    // would, and its boxes share that room
    float width = ENEMY_WIDTH;
    if (count > ROOMY_ENEMIES)
    {
        const float room =
            static_cast<float>(ROOMY_ENEMIES) * (ENEMY_WIDTH + GAP) - GAP;
        const auto boxes = static_cast<float>(count);
        width = (room - (boxes - 1.0f) * GAP) / boxes;
    }
    const float step = width + GAP;
    const float left = RIGHT + GAP - static_cast<float>(count) * step;
    return {left + static_cast<float>(place) * step, ENEMY_TOP, width,
            ENEMY_HEIGHT};
}

SDL_FRect cardArea(std::size_t place, std::size_t count, bool pickedUp)
{
    // Up to five cards keep their full width. More share the hand's width,
    // with less space between them
    float width = CARD_WIDTH;
    float gap = GAP;
    if (count > ROOMY_HAND)
    {
        gap = NARROW_GAP;
        const auto cards = static_cast<float>(count);
        width = (HAND_WIDTH - (cards - 1.0f) * gap) / cards;
    }
    return {LEFT + static_cast<float>(place) * (width + gap),
            HAND_TOP - (pickedUp ? LIFT : 0.0f), width, CARD_HEIGHT};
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

std::vector<std::string> packItems(const std::vector<std::string>& items,
                                   std::size_t characters)
{
    std::vector<std::string> lines;
    std::string line;
    for (std::size_t place = 0; place < items.size(); ++place)
    {
        // Each item but the last has its comma after it, on its own line
        const std::string item =
            items[place] + (place + 1 < items.size() ? "," : "");
        if (!line.empty() && line.size() + 1 + item.size() > characters)
        {
            lines.push_back(line);
            line.clear();
        }
        line += (line.empty() ? "" : " ") + item;
    }
    if (!line.empty())
    {
        lines.push_back(line);
    }
    return lines;
}

float fitScale(std::string& text, float width)
{
    if (textWidth(text, SMALL) <= width)
    {
        return SMALL;
    }
    const std::size_t most = charactersIn(width, TINY);
    if (text.size() > most && most > 3)
    {
        text = text.substr(0, most - 3) + "...";
    }
    return TINY;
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

void drawButton(SDL_Renderer* renderer, const SDL_FRect& area,
                const std::string& label, bool allowed, bool pressed,
                float scale)
{
    drawBox(renderer, area, allowed && pressed ? FACE_LIFTED : FACE,
            allowed ? EDGE : DIM, 1);

    const float width = textWidth(label, scale);
    const float height = CHARACTER * scale;
    setColor(renderer, allowed ? TEXT : DIM);
    drawText(renderer, area.x + (area.w - width) / 2.0f,
             area.y + (area.h - height) / 2.0f, scale, label);
}

void drawOption(SDL_Renderer* renderer, const SDL_FRect& area,
                const std::string& label, bool chosen, bool pressed)
{
    drawBox(renderer, area, chosen || pressed ? FACE_LIFTED : FACE,
            chosen ? EDGE : DIM, chosen ? 3 : 1);

    const float width = textWidth(label, SMALL);
    const float height = CHARACTER * SMALL;
    setColor(renderer, TEXT);
    drawText(renderer, area.x + (area.w - width) / 2.0f,
             area.y + (area.h - height) / 2.0f, SMALL, label);
}

}
