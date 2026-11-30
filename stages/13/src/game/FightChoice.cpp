#include "FightChoice.h"
#include <cstddef>   // std::size_t, for places in the rows
#include <iterator>  // std::size, for how many foes and decks there are
#include <utility>   // std::move, to keep the starting deck
#include "DebugDraw.h"

namespace game
{

namespace
{

// How many foes and decks there are to choose from, and how many options
// fit side by side on the left, so the foes go in as many lines as they
// need
constexpr std::size_t FOE_COUNT = std::size(rules::FOES);
constexpr std::size_t DECK_COUNT = std::size(rules::DECKS);
constexpr std::size_t OPTIONS_ACROSS = 2;
constexpr std::size_t FOE_LINES =
    (FOE_COUNT + OPTIONS_ACROSS - 1) / OPTIONS_ACROSS;

// Where the rows go: the left one's labels and options, for the foes and
// the decks, with what the chosen deck holds under them, and the right
// one's, for the finds, with what the chosen find does under it. The
// space between a row's label and its options, between the foes' last
// line and the decks' label, and between the decks and what they hold
constexpr float LABEL_GAP = 24.0f;
constexpr float ROW_GAP = 32.0f;
constexpr float ROW_LABEL_TOP = 104.0f;
constexpr float OPTIONS_TOP = ROW_LABEL_TOP + LABEL_GAP;
constexpr float OPTION_WIDTH = 288.0f;
constexpr float OPTION_HEIGHT = 56.0f;
constexpr float FOES_BOTTOM =
    OPTIONS_TOP + static_cast<float>(FOE_LINES) * (OPTION_HEIGHT + GAP) - GAP;
constexpr float DECK_LABEL_TOP = FOES_BOTTOM + ROW_GAP;
constexpr float DECKS_TOP = DECK_LABEL_TOP + LABEL_GAP;
constexpr float DECK_TEXT_TOP = DECKS_TOP + OPTION_HEIGHT + LABEL_GAP;
constexpr float FINDS_LEFT = 720.0f;
constexpr float FIND_WIDTH = RIGHT - FINDS_LEFT;
constexpr float FIND_HEIGHT = 36.0f;
constexpr float FIND_STEP = 44.0f;
constexpr float FIND_TEXT_GAP = 20.0f;

// Where the Start button goes, at the bottom right
constexpr SDL_FRect START_AREA = {992.0f, 616.0f, 224.0f, 64.0f};

// Where the option at this place among the foes, or the decks, goes, with
// OPTIONS_ACROSS side by side in each line, from this top down
SDL_FRect leftOption(std::size_t place, float top)
{
    const std::size_t across = place % OPTIONS_ACROSS;
    const std::size_t down = place / OPTIONS_ACROSS;
    return {LEFT + static_cast<float>(across) * (OPTION_WIDTH + GAP),
            top + static_cast<float>(down) * (OPTION_HEIGHT + GAP),
            OPTION_WIDTH, OPTION_HEIGHT};
}

// Where the option at this place in the finds' row goes, in a column
SDL_FRect findOption(std::size_t place)
{
    return {FINDS_LEFT, OPTIONS_TOP + static_cast<float>(place) * FIND_STEP,
            FIND_WIDTH, FIND_HEIGHT};
}

// Draws lines of small, dim text from this point down
void drawLines(SDL_Renderer* renderer, float x, float y,
               const std::vector<std::string>& lines)
{
    setColor(renderer, DIM);
    for (const std::string& line : lines)
    {
        drawText(renderer, x, y, SMALL, line);
        y += LINE_HEIGHT;
    }
}

}

FightChoice::FightChoice(const rules::Catalog& catalog,
                         std::vector<std::string> startingDeck)
    : catalog_(catalog), startingDeck_(std::move(startingDeck))
{
    for (const auto& entry : catalog_.finds)
    {
        finds_.push_back(entry.first);
    }
}

std::optional<rules::FightStart> FightChoice::handle(const SDL_Event& event)
{
    if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN &&
        event.button.button == SDL_BUTTON_LEFT)
    {
        pressed_ = spotAt(event.button.x, event.button.y);
        return std::nullopt;
    }
    if (event.type != SDL_EVENT_MOUSE_BUTTON_UP ||
        event.button.button != SDL_BUTTON_LEFT)
    {
        return std::nullopt;
    }

    // A click counts if it begins and ends on the same spot
    const Spot pressed = pressed_;
    pressed_ = Spot{};
    if (spotAt(event.button.x, event.button.y) != pressed)
    {
        return std::nullopt;
    }
    switch (pressed.kind)
    {
    case Spot::Kind::Foe:
        foe_ = pressed.place;
        break;
    case Spot::Kind::Deck:
        deck_ = pressed.place;
        break;
    case Spot::Kind::Find:
        find_ = pressed.place;
        break;
    case Spot::Kind::Start:
        return start();
    case Spot::Kind::Nothing:
        break;
    }
    return std::nullopt;
}

void FightChoice::draw(SDL_Renderer* renderer) const
{
    drawTitle(renderer, "Choose a fight");
    setColor(renderer, DIM);
    drawText(renderer, LEFT, ROW_LABEL_TOP, SMALL, "Enemies");
    drawText(renderer, LEFT, DECK_LABEL_TOP, SMALL, "Deck");
    drawText(renderer, FINDS_LEFT, ROW_LABEL_TOP, SMALL, "Find");

    // Each row's options, with the chosen one marked
    const Spot::Kind rows[] = {Spot::Kind::Foe, Spot::Kind::Deck,
                               Spot::Kind::Find};
    for (const Spot::Kind row : rows)
    {
        const std::vector<std::string> labels = optionLabels(row);
        for (std::size_t place = 0; place < labels.size(); ++place)
        {
            const int at = static_cast<int>(place);
            SDL_FRect area = findOption(place);
            int chosen = find_;
            if (row == Spot::Kind::Foe)
            {
                area = leftOption(place, OPTIONS_TOP);
                chosen = foe_;
            }
            else if (row == Spot::Kind::Deck)
            {
                area = leftOption(place, DECKS_TOP);
                chosen = deck_;
            }
            drawOption(renderer, area, labels[place], at == chosen,
                       pressed_ == Spot{row, at});
        }
    }

    // What the chosen deck holds, and what the chosen find does
    const float leftWidth = 2.0f * OPTION_WIDTH + GAP;
    drawLines(renderer, LEFT, DECK_TEXT_TOP,
              wrapText(deckText(), charactersIn(leftWidth, SMALL)));
    const SDL_FRect lastFind = findOption(finds_.size());
    drawLines(renderer, FINDS_LEFT, lastFind.y + lastFind.h + FIND_TEXT_GAP,
              wrapText(findText(), charactersIn(FIND_WIDTH, SMALL)));

    drawButton(renderer, START_AREA, "Start", true,
               pressed_ == Spot{Spot::Kind::Start});
}

FightChoice::Spot FightChoice::spotAt(float x, float y) const
{
    if (isIn(x, y, START_AREA))
    {
        return Spot{Spot::Kind::Start};
    }
    for (std::size_t place = 0; place < FOE_COUNT; ++place)
    {
        if (isIn(x, y, leftOption(place, OPTIONS_TOP)))
        {
            return Spot{Spot::Kind::Foe, static_cast<int>(place)};
        }
    }
    for (std::size_t place = 0; place < DECK_COUNT; ++place)
    {
        if (isIn(x, y, leftOption(place, DECKS_TOP)))
        {
            return Spot{Spot::Kind::Deck, static_cast<int>(place)};
        }
    }
    for (std::size_t place = 0; place <= finds_.size(); ++place)
    {
        if (isIn(x, y, findOption(place)))
        {
            return Spot{Spot::Kind::Find, static_cast<int>(place)};
        }
    }
    return Spot{};
}

rules::FightStart FightChoice::start() const
{
    rules::FightStart start;
    start.foe = rules::FOES[static_cast<std::size_t>(foe_)];
    start.deck = rules::DECKS[static_cast<std::size_t>(deck_)];
    if (find_ > 0)
    {
        start.finds = {finds_[static_cast<std::size_t>(find_ - 1)]};
    }
    return start;
}

std::string FightChoice::foeLabel(rules::Foe foe) const
{
    // Each kind of enemy, in the order they stand, by its name, with how
    // many there are when there's more than one. An s makes each name so
    // far a plural
    std::vector<std::string> ids;
    std::vector<int> counts;
    for (const std::string& id : rules::foeEnemies(foe))
    {
        if (!ids.empty() && ids.back() == id)
        {
            ++counts.back();
            continue;
        }
        ids.push_back(id);
        counts.push_back(1);
    }

    std::string label;
    for (std::size_t kind = 0; kind < ids.size(); ++kind)
    {
        const rules::EnemyDef* def = catalog_.findEnemy(ids[kind]);
        const std::string name = def != nullptr ? def->name : ids[kind];
        label += kind == 0 ? "" : " and ";
        label += counts[kind] == 1
                     ? name
                     : std::to_string(counts[kind]) + " " + name + "s";
    }
    return label;
}

std::string FightChoice::deckText() const
{
    // Each card, in the order the deck first has it, with how many copies
    // it has when there's more than one
    const std::vector<std::string> deck = rules::deckCards(
        rules::DECKS[static_cast<std::size_t>(deck_)], catalog_,
        startingDeck_);
    std::vector<std::string> ids;
    std::vector<int> counts;
    for (const std::string& id : deck)
    {
        std::size_t place = 0;
        while (place < ids.size() && ids[place] != id)
        {
            ++place;
        }
        if (place == ids.size())
        {
            ids.push_back(id);
            counts.push_back(0);
        }
        ++counts[place];
    }

    std::string text = std::to_string(deck.size()) + " cards:";
    for (std::size_t place = 0; place < ids.size(); ++place)
    {
        const rules::CardDef* def = catalog_.findCard(ids[place]);
        const std::string name = def != nullptr ? def->name : ids[place];
        text += place == 0 ? " " : ", ";
        text += counts[place] == 1
                    ? name
                    : std::to_string(counts[place]) + " " + name;
    }
    return text;
}

std::string FightChoice::findText() const
{
    if (find_ == 0)
    {
        return "You bring no find";
    }
    const rules::FindDef* def =
        catalog_.findFind(finds_[static_cast<std::size_t>(find_ - 1)]);
    return def != nullptr ? def->name + ": " + def->text : "";
}

std::vector<std::string> FightChoice::optionLabels(Spot::Kind row) const
{
    std::vector<std::string> labels;
    switch (row)
    {
    case Spot::Kind::Foe:
        for (const rules::Foe foe : rules::FOES)
        {
            labels.push_back(foeLabel(foe));
        }
        break;
    case Spot::Kind::Deck:
        for (const rules::Deck deck : rules::DECKS)
        {
            labels.push_back(deck == rules::Deck::Starting
                                 ? "Starting deck"
                                 : "One of every card");
        }
        break;
    case Spot::Kind::Find:
        labels.push_back("None");
        for (const std::string& id : finds_)
        {
            const rules::FindDef* def = catalog_.findFind(id);
            labels.push_back(def != nullptr ? def->name : id);
        }
        break;
    default:
        break;
    }
    return labels;
}

}
