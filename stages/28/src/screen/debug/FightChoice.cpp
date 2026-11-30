// How the choice of a practice fight lays out and draws its options, and
// takes clicks on them, as FightChoice.h says.
#include "FightChoice.h"
#include <algorithm> // std::min, for the finds' step when they're many
#include <utility>   // std::move, to keep the offer
#include <SDL3/SDL.h>
#include "DebugDraw.h"

namespace screen::debug
{

namespace
{

// How many options fit side by side on the left, so the foes go in as
// many lines as they need
constexpr std::size_t OPTIONS_ACROSS = 2;

// Where the rows go: the left one's labels and options, for the foes and
// the decks, with what the chosen deck holds under them, and what the
// chosen find does under that, and the right one's, for the finds, in one
// column, or two when one won't fit above the Start button, each a little
// shorter if they need to be. The space between a row's label and its
// options, between the foes' last line and the decks' label, and between
// the decks and what they hold
constexpr int LABEL_GAP = 30;
constexpr int ROW_GAP = 26;
constexpr int ROW_LABEL_TOP = 98;
constexpr int OPTIONS_TOP = ROW_LABEL_TOP + LABEL_GAP;
constexpr int OPTION_WIDTH = 288;
constexpr int OPTION_HEIGHT = 56;
constexpr int LEFT_WIDTH = 2 * OPTION_WIDTH + GAP;
constexpr int FINDS_LEFT = 720;
constexpr int FIND_WIDTH = RIGHT - FINDS_LEFT;
constexpr int FIND_HEIGHT = 36;
constexpr int FIND_STEP = 44;
constexpr int FIND_SPACE = FIND_STEP - FIND_HEIGHT;
constexpr int FINDS_BOTTOM = 600;

// How many lines what the chosen deck holds may take, before what the
// chosen find does
constexpr int DECK_LINES = 2;

// Where the Start button goes, at the bottom right
constexpr draw::Box START_AREA = {992, 616, 224, 64};

// How many columns this many finds take: one, if they fit above the Start
// button, or else two
int findColumns(std::size_t count)
{
    const auto rows = static_cast<int>(count);
    return OPTIONS_TOP + rows * FIND_STEP - FIND_SPACE <= FINDS_BOTTOM ? 1
                                                                       : 2;
}

// Draws lines of Small, dim text from this point down, wrapped to this
// width
void drawLines(draw::Canvas& canvas, int x, int y, int width,
               const std::string& text)
{
    for (const std::string& line : canvas.wrapText(
             text, width, draw::TextSize::Small, draw::Weight::Light))
    {
        canvas.drawText(line, {x, y, width, LINE_HEIGHT},
                        draw::TextSize::Small, draw::Align::Left, DIM,
                        draw::Weight::Light);
        y += LINE_HEIGHT;
    }
}

// The option at this place in a row, or none if there isn't one there
const Option* optionIn(const std::vector<Option>& row, int place)
{
    if (place < 0 || place >= static_cast<int>(row.size()))
    {
        return nullptr;
    }
    return &row[static_cast<std::size_t>(place)];
}

}

FightChoice::FightChoice(Offer offer) : offer_(std::move(offer))
{
}

std::optional<Chosen> FightChoice::handle(const SDL_Event& event)
{
    const bool left = (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN ||
                       event.type == SDL_EVENT_MOUSE_BUTTON_UP) &&
                      event.button.button == SDL_BUTTON_LEFT;
    if (!left)
    {
        return std::nullopt;
    }
    const draw::Point point = pointAt(event.button.x, event.button.y);
    if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN)
    {
        press(point);
        return std::nullopt;
    }
    return release(point);
}

void FightChoice::press(draw::Point point)
{
    pressed_ = spotAt(point);
}

std::optional<Chosen> FightChoice::release(draw::Point point)
{
    // A click counts if it begins and ends on the same spot
    const Spot pressed = pressed_;
    pressed_ = Spot{};
    if (spotAt(point) != pressed)
    {
        return std::nullopt;
    }
    if (pressed.kind != Spot::Kind::Nothing)
    {
        sound().play(sound::Cue::UiClick);
    }
    switch (pressed.kind)
    {
    case Spot::Kind::Foe:
        chosen_.foe = pressed.place;
        break;
    case Spot::Kind::Deck:
        chosen_.deck = pressed.place;
        break;
    case Spot::Kind::Find:
        chosen_.find = pressed.place;
        break;
    case Spot::Kind::Start:
        return chosen_;
    case Spot::Kind::Nothing:
        break;
    }
    return std::nullopt;
}

void FightChoice::leave()
{
}

void FightChoice::cancelPress()
{
    pressed_ = Spot{};
}

void FightChoice::draw(draw::Canvas& canvas) const
{
    using Kind = Spot::Kind;
    canvas.fillBox(draw::SCREEN, CAVE);
    drawTitle(canvas, "Choose a fight");
    const int deckLabelTop = decksTop() - LABEL_GAP;
    drawTextAt(canvas, "Enemies", LEFT, ROW_LABEL_TOP, draw::TextSize::Small,
               DIM);
    drawTextAt(canvas, "Deck", LEFT, deckLabelTop, draw::TextSize::Small,
               DIM);
    drawTextAt(canvas, "Find", FINDS_LEFT, ROW_LABEL_TOP,
               draw::TextSize::Small, DIM);

    // Each row's options, with the chosen one marked
    for (const Kind kind : {Kind::Foe, Kind::Deck, Kind::Find})
    {
        const int chosen = kind == Kind::Foe    ? chosen_.foe
                           : kind == Kind::Deck ? chosen_.deck
                                                : chosen_.find;
        const std::vector<Option>& options = row(kind);
        for (std::size_t place = 0; place < options.size(); ++place)
        {
            const int at = static_cast<int>(place);
            const bool narrow =
                kind == Kind::Find && findColumns(options.size()) > 1;
            drawOption(canvas, optionArea(kind, place), options[place].label,
                       at == chosen, pressed_ == Spot{kind, at},
                       narrow ? draw::TextSize::Small
                              : draw::TextSize::Medium);
        }
    }

    // What the chosen deck holds, and what the chosen find does
    const int deckTextTop = decksTop() + OPTION_HEIGHT + LABEL_GAP;
    if (const Option* deck = optionIn(offer_.decks, chosen_.deck))
    {
        drawLines(canvas, LEFT, deckTextTop, LEFT_WIDTH, deck->text);
    }
    if (const Option* find = optionIn(offer_.finds, chosen_.find))
    {
        drawLines(canvas, LEFT,
                  deckTextTop + DECK_LINES * LINE_HEIGHT + ROW_GAP,
                  LEFT_WIDTH, find->text);
    }

    drawButton(canvas, START_AREA, "Start", true,
               pressed_ == Spot{Kind::Start});
}

FightChoice::Spot FightChoice::spotAt(draw::Point point) const
{
    using Kind = Spot::Kind;
    if (START_AREA.contains(point))
    {
        return Spot{Kind::Start};
    }
    for (const Kind kind : {Kind::Foe, Kind::Deck, Kind::Find})
    {
        for (std::size_t place = 0; place < row(kind).size(); ++place)
        {
            if (optionArea(kind, place).contains(point))
            {
                return Spot{kind, static_cast<int>(place)};
            }
        }
    }
    return Spot{};
}

const std::vector<Option>& FightChoice::row(Spot::Kind kind) const
{
    if (kind == Spot::Kind::Foe)
    {
        return offer_.foes;
    }
    return kind == Spot::Kind::Deck ? offer_.decks : offer_.finds;
}

draw::Box FightChoice::optionArea(Spot::Kind kind, std::size_t place) const
{
    if (kind == Spot::Kind::Find)
    {
        // Down the first column, and then the second, each a little
        // closer together if they need to be to fit
        const int columns = findColumns(offer_.finds.size());
        const int count = static_cast<int>(offer_.finds.size());
        const int rows = (count + columns - 1) / columns;
        const int step = std::min(
            FIND_STEP, (FINDS_BOTTOM - OPTIONS_TOP + FIND_SPACE) / rows);
        const int width = (FIND_WIDTH - (columns - 1) * GAP) / columns;
        const int at = static_cast<int>(place);
        return {FINDS_LEFT + (at / rows) * (width + GAP),
                OPTIONS_TOP + (at % rows) * step, width, step - FIND_SPACE};
    }
    const int top = kind == Spot::Kind::Foe ? OPTIONS_TOP : decksTop();
    const auto across = static_cast<int>(place % OPTIONS_ACROSS);
    const auto down = static_cast<int>(place / OPTIONS_ACROSS);
    return {LEFT + across * (OPTION_WIDTH + GAP),
            top + down * (OPTION_HEIGHT + GAP), OPTION_WIDTH, OPTION_HEIGHT};
}

int FightChoice::decksTop() const
{
    const auto lines = static_cast<int>(
        (offer_.foes.size() + OPTIONS_ACROSS - 1) / OPTIONS_ACROSS);
    const int foesBottom = OPTIONS_TOP + lines * (OPTION_HEIGHT + GAP) - GAP;
    return foesBottom + ROW_GAP + LABEL_GAP;
}

}
