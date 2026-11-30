#include "DevScreen.h"
#include <algorithm>   // std::clamp and std::min, for the health and pages
#include <cstddef>     // std::size_t, for places in lists
#include <iterator>    // std::size, for how many change buttons there are
#include "DebugDraw.h"
#include "rules/Describe.h"
#include "rules/EnemyName.h"
#include "rules/View.h"

namespace game
{

namespace
{

// The size of a character of SDL's debug text, at its own scale
constexpr float CHARACTER = SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE;

// Where the lines under the title go: the seed's, and how the fight began
constexpr float SEED_TOP = 84.0f;
constexpr float START_TOP = 108.0f;

// The list of events: where its label goes, where its tiny lines start and
// how far apart they are, how many show at once, and how many characters
// fit on one, from the left edge to the column of commands
constexpr float LABEL_TOP = 128.0f;
constexpr float LIST_TOP = 152.0f;
constexpr float TINY_LINE = 12.0f;
constexpr std::size_t LIST_SHOWN = 37;
constexpr float COMMANDS_LEFT = 880.0f;
constexpr auto LIST_CHARACTERS =
    static_cast<std::size_t>((COMMANDS_LEFT - GAP - LEFT) / CHARACTER);

// How far the pieces of a long event's line after its first are set in
const std::string INDENT = "    ";

// The buttons under the list, where the line saying which lines show goes,
// and the Back button, at the top right
constexpr SDL_FRect EARLIER_AREA = {64.0f, 616.0f, 160.0f, 48.0f};
constexpr SDL_FRect LATER_AREA = {240.0f, 616.0f, 160.0f, 48.0f};
constexpr float WHERE_LEFT = 416.0f;
constexpr float WHERE_TOP = 632.0f;
constexpr SDL_FRect BACK_AREA = {1056.0f, 24.0f, 160.0f, 48.0f};

// The column of commands: its width; the cards' buttons, two across and
// eight down on a page, their size, and the step from one row to the next;
// and the row of buttons that turn the cards' pages, and their width
constexpr float COMMANDS_WIDTH = RIGHT - COMMANDS_LEFT;
constexpr int CARDS_ACROSS = 2;
constexpr int CARD_ROWS = 8;
constexpr int CARDS_ON_PAGE = CARDS_ACROSS * CARD_ROWS;
constexpr float CARD_WIDTH = (COMMANDS_WIDTH - GAP) / CARDS_ACROSS;
constexpr float CARD_HEIGHT = 28.0f;
constexpr float CARD_STEP = 34.0f;
constexpr float PAGES_TOP = LIST_TOP + CARD_ROWS * CARD_STEP;
constexpr float PAGE_WIDTH = 48.0f;
constexpr float PAGE_HEIGHT = 24.0f;

// The health commands: where their label goes, the button that picks whose
// health, the row of buttons that change it and how much each changes it
// by, the button that sets it, and the height of each, with the space
// between the change buttons
constexpr float HEALTH_LABEL_TOP = 464.0f;
constexpr float WHOSE_TOP = 488.0f;
constexpr float CHANGE_TOP = 524.0f;
constexpr float SET_TOP = 560.0f;
constexpr float ROW_HEIGHT = 28.0f;
constexpr float CHANGE_WIDTH = 48.0f;
constexpr float CHANGE_GAP = 8.0f;
constexpr int CHANGES[] = {-10, -1, 1, 10};

// The Save button, and the note under it, and how many tiny characters fit
// on a line of the note
constexpr float SAVE_TOP = 608.0f;
constexpr float SAVE_HEIGHT = 32.0f;
constexpr float NOTE_TOP = 648.0f;
constexpr auto NOTE_CHARACTERS =
    static_cast<std::size_t>(COMMANDS_WIDTH / CHARACTER);

// A line broken into pieces of at most this many characters, where there's
// a space if there's one to break at, those after the first set in. The
// spaces that line up the event lines' fields are kept
std::vector<std::string> brokenLine(std::string line, std::size_t characters)
{
    std::vector<std::string> pieces;
    std::size_t width = characters;
    while (line.size() > width)
    {
        std::size_t cut = line.rfind(' ', width);
        if (cut == std::string::npos || cut == 0)
        {
            cut = width;
        }
        pieces.push_back((pieces.empty() ? "" : INDENT) + line.substr(0, cut));
        line.erase(0, line.find_first_not_of(' ', cut));
        width = characters > INDENT.size() ? characters - INDENT.size() : 1;
    }
    pieces.push_back((pieces.empty() ? "" : INDENT) + line);
    return pieces;
}

// How the fight began, as its save says it, as in "foe bats, deck starting,
// finds glowstone"
std::string startText(const rules::FightStart& start)
{
    std::string finds;
    for (const std::string& find : start.finds)
    {
        finds += " " + find;
    }
    return "foe " + rules::foeName(start.foe) + ", deck " +
           rules::deckName(start.deck) + ", finds" +
           (finds.empty() ? " none" : finds);
}

}

DevScreen::DevScreen(const rules::Catalog& catalog) : catalog_(catalog)
{
    for (const auto& entry : catalog_.cards)
    {
        cards_.push_back(entry.first);
    }
}

void DevScreen::open(const rules::Fight& fight)
{
    events_.reset(eventLines(fight), LIST_SHOWN);
    whose_ = rules::NO_TARGET;
    health_ = healthOf(fight, whose_);
    pressed_ = -1;
}

void DevScreen::refresh(const rules::Fight& fight)
{
    events_.update(eventLines(fight));
}

DevScreen::Asked DevScreen::handle(const SDL_Event& event,
                                   const rules::Fight& fight)
{
    if (events_.handle(event))
    {
        return Asked{};
    }
    const bool down = event.type == SDL_EVENT_MOUSE_BUTTON_DOWN;
    const bool up = event.type == SDL_EVENT_MOUSE_BUTTON_UP;
    if ((!down && !up) || event.button.button != SDL_BUTTON_LEFT)
    {
        return Asked{};
    }
    const std::vector<Button> made = buttons(fight);
    const int at = buttonAt(made, event.button.x, event.button.y);
    if (down)
    {
        pressed_ = at;
        return Asked{};
    }

    // A click counts if it begins and ends on the same button
    const int pressed = pressed_;
    pressed_ = -1;
    if (at < 0 || at != pressed)
    {
        return Asked{};
    }
    return click(made[static_cast<std::size_t>(at)], fight);
}

void DevScreen::draw(SDL_Renderer* renderer, const rules::Fight& fight,
                     const rules::FightStart& start,
                     const std::string& note) const
{
    const rules::FightView view = fight.view();
    drawTitle(renderer, "Dev screen");
    setColor(renderer, EDGE);
    const std::size_t made = fight.choices().size();
    drawText(renderer, LEFT, SEED_TOP, SMALL,
             "Seed " + std::to_string(fight.seed()) + ", turn " +
                 std::to_string(view.turn) + ", " + std::to_string(made) +
                 (made == 1 ? " choice" : " choices") + " made" +
                 (view.over ? ", over" : ""));
    setColor(renderer, DIM);
    drawText(renderer, LEFT, START_TOP, TINY,
             startText(start) + ". F1, Escape or Back returns to the fight");

    // The events, and which of them show
    drawText(renderer, LEFT, LABEL_TOP, SMALL, "Every event");
    events_.draw(renderer, LEFT, LIST_TOP, TINY_LINE, TINY);
    setColor(renderer, DIM);
    drawText(renderer, WHERE_LEFT, WHERE_TOP, SMALL, events_.where());

    // The commands' labels, the page of cards when there's more than one,
    // and the health to be set, between the buttons that change it
    drawText(renderer, COMMANDS_LEFT, LABEL_TOP, SMALL, "Give a card");
    drawText(renderer, COMMANDS_LEFT, HEALTH_LABEL_TOP, SMALL, "Set health");
    const int pages =
        (static_cast<int>(cards_.size()) + CARDS_ON_PAGE - 1) / CARDS_ON_PAGE;
    if (pages > 1)
    {
        const std::string page = "Page " + std::to_string(cardPage_ + 1) +
                                 " of " + std::to_string(pages);
        drawText(renderer,
                 COMMANDS_LEFT + (COMMANDS_WIDTH - textWidth(page, TINY)) /
                                     2.0f,
                 PAGES_TOP + (PAGE_HEIGHT - textHeight(TINY)) / 2.0f, TINY,
                 page);
    }
    const int who = whose(fight);
    const std::string health = std::to_string(health_) + " / " +
                               std::to_string(mostOf(fight, who));
    setColor(renderer, TEXT);
    drawText(renderer,
             COMMANDS_LEFT + (COMMANDS_WIDTH - textWidth(health, SMALL)) /
                                 2.0f,
             CHANGE_TOP + (ROW_HEIGHT - textHeight(SMALL)) / 2.0f, SMALL,
             health);

    const std::vector<Button> shown = buttons(fight);
    for (std::size_t place = 0; place < shown.size(); ++place)
    {
        const Button& button = shown[place];
        drawButton(renderer, button.area, button.label, button.allowed,
                   static_cast<int>(place) == pressed_, button.scale);
    }

    // The note, such as where the record was saved, in tiny lines
    setColor(renderer, DIM);
    float y = NOTE_TOP;
    for (const std::string& line : wrapText(note, NOTE_CHARACTERS))
    {
        drawText(renderer, COMMANDS_LEFT, y, TINY, line);
        y += TINY_LINE;
    }
}

std::vector<DevScreen::Button> DevScreen::buttons(
    const rules::Fight& fight) const
{
    const bool going = !fight.view().over;
    std::vector<Button> made = {
        Button{BACK_AREA, "Back", Does::Back, 0, true, SMALL},
        Button{EARLIER_AREA, "Earlier", Does::Earlier, 0, events_.canGoBack(),
               SMALL},
        Button{LATER_AREA, "Later", Does::Later, 0, events_.canGoOn(),
               SMALL}};

    // The cards on the page shown, two across, each with its name
    const int count = static_cast<int>(cards_.size());
    const int first = cardPage_ * CARDS_ON_PAGE;
    for (int place = first; place < std::min(first + CARDS_ON_PAGE, count);
         ++place)
    {
        const int at = place - first;
        const SDL_FRect area = {
            COMMANDS_LEFT +
                static_cast<float>(at % CARDS_ACROSS) * (CARD_WIDTH + GAP),
            LIST_TOP + static_cast<float>(at / CARDS_ACROSS) * CARD_STEP,
            CARD_WIDTH, CARD_HEIGHT};
        const std::string& id = cards_[static_cast<std::size_t>(place)];
        const rules::CardDef* def = catalog_.findCard(id);
        made.push_back(Button{area, def != nullptr ? def->name : id,
                              Does::Give, place,
                              fight.canApply(rules::Choice::giveCard(id)),
                              TINY});
    }
    if (count > CARDS_ON_PAGE)
    {
        const int pages = (count + CARDS_ON_PAGE - 1) / CARDS_ON_PAGE;
        made.push_back(Button{{COMMANDS_LEFT, PAGES_TOP, PAGE_WIDTH,
                               PAGE_HEIGHT},
                              "<", Does::CardsBack, 0, cardPage_ > 0, TINY});
        made.push_back(Button{{RIGHT - PAGE_WIDTH, PAGES_TOP, PAGE_WIDTH,
                               PAGE_HEIGHT},
                              ">", Does::CardsOn, 0, cardPage_ + 1 < pages,
                              TINY});
    }

    // Whose health, the buttons that change it, two at either end of their
    // row, and the one that sets it
    const int who = whose(fight);
    made.push_back(Button{{COMMANDS_LEFT, WHOSE_TOP, COMMANDS_WIDTH,
                           ROW_HEIGHT},
                          "Whose: " + nameOf(fight, who), Does::Whose, 0,
                          going, TINY});
    const float lefts[] = {COMMANDS_LEFT, COMMANDS_LEFT + CHANGE_WIDTH +
                                              CHANGE_GAP,
                           RIGHT - 2.0f * CHANGE_WIDTH - CHANGE_GAP,
                           RIGHT - CHANGE_WIDTH};
    for (std::size_t place = 0; place < std::size(CHANGES); ++place)
    {
        const int change = CHANGES[place];
        made.push_back(Button{{lefts[place], CHANGE_TOP, CHANGE_WIDTH,
                               ROW_HEIGHT},
                              (change > 0 ? "+" : "") + std::to_string(change),
                              Does::Change, change, going, TINY});
    }
    made.push_back(Button{
        {COMMANDS_LEFT, SET_TOP, COMMANDS_WIDTH, ROW_HEIGHT},
        "Set health to " + std::to_string(health_), Does::SetHealth, 0,
        fight.canApply(rules::Choice::setHealth(health_, who)), TINY});
    made.push_back(Button{{COMMANDS_LEFT, SAVE_TOP, COMMANDS_WIDTH,
                           SAVE_HEIGHT},
                          "Save record so far", Does::Save, 0, true, SMALL});
    return made;
}

int DevScreen::buttonAt(const std::vector<Button>& buttons, float x, float y)
{
    for (std::size_t place = 0; place < buttons.size(); ++place)
    {
        if (isIn(x, y, buttons[place].area))
        {
            return static_cast<int>(place);
        }
    }
    return -1;
}

DevScreen::Asked DevScreen::click(const Button& button,
                                  const rules::Fight& fight)
{
    if (!button.allowed)
    {
        return Asked{};
    }
    switch (button.does)
    {
    case Does::Earlier:
        events_.pageBack();
        break;
    case Does::Later:
        events_.pageOn();
        break;
    case Does::Back:
        return Asked{Asked::Kind::Close};
    case Does::Give:
        return Asked{Asked::Kind::Choose,
                     rules::Choice::giveCard(
                         cards_[static_cast<std::size_t>(button.value)])};
    case Does::CardsBack:
        --cardPage_;
        break;
    case Does::CardsOn:
        ++cardPage_;
        break;
    case Does::Whose:
    {
        // The next living enemy to the right, or after the last, the hero,
        // and the health to set starts at what they have now
        const rules::FightView view = fight.view();
        int next = rules::NO_TARGET;
        for (int place = whose(fight) + 1;
             place < static_cast<int>(view.enemies.size()); ++place)
        {
            if (view.enemies[static_cast<std::size_t>(place)].health > 0)
            {
                next = place;
                break;
            }
        }
        whose_ = next;
        health_ = healthOf(fight, next);
        break;
    }
    case Does::Change:
        health_ = std::clamp(health_ + button.value, 1,
                             mostOf(fight, whose(fight)));
        break;
    case Does::SetHealth:
        return Asked{Asked::Kind::Choose,
                     rules::Choice::setHealth(health_, whose(fight))};
    case Does::Save:
        return Asked{Asked::Kind::Save};
    }
    return Asked{};
}

int DevScreen::whose(const rules::Fight& fight) const
{
    const rules::FightView view = fight.view();
    if (whose_ >= 0 && whose_ < static_cast<int>(view.enemies.size()) &&
        view.enemies[static_cast<std::size_t>(whose_)].health > 0)
    {
        return whose_;
    }
    return rules::NO_TARGET;
}

int DevScreen::healthOf(const rules::Fight& fight, int who)
{
    const rules::FightView view = fight.view();
    if (who == rules::NO_TARGET)
    {
        return view.health;
    }
    return view.enemies[static_cast<std::size_t>(who)].health;
}

int DevScreen::mostOf(const rules::Fight& fight, int who)
{
    const rules::FightView view = fight.view();
    if (who == rules::NO_TARGET)
    {
        return view.maxHealth;
    }
    return view.enemies[static_cast<std::size_t>(who)].maxHealth;
}

std::string DevScreen::nameOf(const rules::Fight& fight, int who) const
{
    if (who == rules::NO_TARGET)
    {
        return "you";
    }
    return rules::enemyName(fight.view(), who, catalog_);
}

std::vector<ScrollList::Line> DevScreen::eventLines(const rules::Fight& fight)
{
    // Each is numbered from 1, the numbers lined up on the right
    const std::vector<rules::Event>& events = fight.events();
    const std::size_t digits = std::to_string(events.size()).size();
    std::vector<ScrollList::Line> lines;
    for (std::size_t place = 0; place < events.size(); ++place)
    {
        std::string number = std::to_string(place + 1);
        number.insert(0, digits - number.size(), ' ');
        const std::string line = number + " " + rules::eventLine(events[place]);
        for (const std::string& piece : brokenLine(line, LIST_CHARACTERS))
        {
            lines.push_back(ScrollList::Line{piece});
        }
    }
    return lines;
}

}
