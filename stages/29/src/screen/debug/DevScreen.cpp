// How the dev screen draws the seed, the events and its commands, and
// turns clicks into the commands, as DevScreen.h says.
#include "DevScreen.h"
#include <algorithm>   // std::clamp and std::min, for the health and pages
#include <cstddef>     // std::size_t, for places in lists
#include <iterator>    // std::size, for how many change buttons there are
#include <SDL3/SDL.h>
#include "DebugDraw.h"
#include "rules/View.h"
#include "words/Words.h"

namespace screen::debug
{

namespace
{

using draw::Box;
using draw::TextSize;

// Where the lines under the title go: the seed's, and how the fight began
constexpr int SEED_TOP = 88;
constexpr int START_TOP = 114;

// The list of events: where its label goes, where its Tiny lines start and
// the step from one to the next, how many show at once, and how wide they
// are, from the left edge to the column of commands
constexpr int LABEL_TOP = 136;
constexpr int LIST_TOP = 162;
constexpr int TINY_LINE = 18;
constexpr std::size_t LIST_SHOWN = 24;
constexpr int COMMANDS_LEFT = 880;
constexpr int LIST_WIDTH = COMMANDS_LEFT - GAP - LEFT;

// How far the pieces of a long event's line after its first are set in
const std::string INDENT = "    ";

// The buttons under the list, where the line saying which lines show goes,
// and the Back button, at the top right
constexpr Box EARLIER_AREA = {64, 616, 160, 48};
constexpr Box LATER_AREA = {240, 616, 160, 48};
constexpr Box WHERE_AREA = {416, 616, 448, 48};
constexpr Box BACK_AREA = {1056, 24, 160, 48};

// The column of commands: its width; the cards' buttons, two across and
// eight down on a page, their size, and the step from one row to the next;
// and the row of buttons that turn the cards' pages, and their width
constexpr int COMMANDS_WIDTH = RIGHT - COMMANDS_LEFT;
constexpr int CARDS_ACROSS = 2;
constexpr int CARD_ROWS = 8;
constexpr int CARDS_ON_PAGE = CARDS_ACROSS * CARD_ROWS;
constexpr int CARD_WIDTH = (COMMANDS_WIDTH - GAP) / CARDS_ACROSS;
constexpr int CARD_HEIGHT = 28;
constexpr int CARD_STEP = 32;
constexpr int PAGES_TOP = LIST_TOP + CARD_ROWS * CARD_STEP;
constexpr int PAGE_BUTTON_WIDTH = 48;
constexpr int PAGES_HEIGHT = 24;

// The health commands: where their label goes, the button that picks whose
// health, the row of buttons that change it and how much each changes it
// by, the button that sets it, and the height of each, with the space
// between the change buttons
constexpr int HEALTH_LABEL_TOP = 452;
constexpr int WHOSE_TOP = 478;
constexpr int CHANGE_TOP = 514;
constexpr int SET_TOP = 550;
constexpr int ROW_HEIGHT = 28;
constexpr int CHANGE_WIDTH = 48;
constexpr int CHANGE_GAP = 8;
constexpr int CHANGES[] = {-10, -1, 1, 10};

// The Save button, and the note under it, in Tiny lines
constexpr int SAVE_TOP = 590;
constexpr int SAVE_HEIGHT = 32;
constexpr int NOTE_TOP = 630;

// A line broken into pieces of at most this many characters, where there's
// a space if there's one to break at, those after the first set in. The
// spaces that line up the event lines' fields are kept
std::vector<std::string> brokenLine(std::string line, std::size_t characters)
{
    std::vector<std::string> pieces;
    std::size_t width = std::max<std::size_t>(characters, 1);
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

// Draws a label of the dev screen, in Small, dim text
void drawLabel(draw::Canvas& canvas, const std::string& text, int x, int y)
{
    drawTextAt(canvas, text, x, y, TextSize::Small, DIM);
}

}

DevScreen::DevScreen(const rules::Catalog& catalog, EventLine eventLine)
    : catalog_(catalog), eventLine_(eventLine)
{
    for (const auto& entry : catalog_.cards)
    {
        cards_.push_back(entry.first);
    }
}

void DevScreen::open(const draw::Canvas& canvas, const rules::Fight& fight)
{
    events_.reset(eventLines(canvas, fight), LIST_SHOWN);
    whose_ = rules::NO_TARGET;
    health_ = healthOf(fight, whose_);
    pressed_ = -1;
    sound().play(sound::Cue::UiPage);
}

void DevScreen::refresh(const draw::Canvas& canvas, const rules::Fight& fight)
{
    events_.update(eventLines(canvas, fight));
}

DevScreen::Asked DevScreen::handle(const SDL_Event& event,
                                   const rules::Fight& fight)
{
    const std::string before = events_.where();
    if (events_.handle(event))
    {
        if (ScrollList::turnsPage(event) && events_.where() != before)
        {
            sound().play(sound::Cue::UiPage);
        }
        return Asked{};
    }
    const bool down = event.type == SDL_EVENT_MOUSE_BUTTON_DOWN;
    const bool up = event.type == SDL_EVENT_MOUSE_BUTTON_UP;
    if ((!down && !up) || event.button.button != SDL_BUTTON_LEFT)
    {
        return Asked{};
    }
    const std::vector<Button> made = buttons(fight);
    const int at =
        buttonAt(made, pointAt(event.button.x, event.button.y));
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

void DevScreen::leave()
{
}

void DevScreen::cancelPress()
{
    pressed_ = -1;
}

void DevScreen::draw(draw::Canvas& canvas, const rules::Fight& fight,
                     const std::string& start, const std::string& note) const
{
    const rules::FightView view = fight.view();
    canvas.fillBox(draw::SCREEN, CAVE);
    drawTitle(canvas, "Dev screen");
    const std::size_t made = fight.choices().size();
    drawTextAt(canvas,
               "Seed " + std::to_string(fight.seed()) + ", turn " +
                   std::to_string(view.turn) + ", " + std::to_string(made) +
                   (made == 1 ? " choice" : " choices") + " made" +
                   (view.over ? ", over" : ""),
               LEFT, SEED_TOP, TextSize::Small, BRASS);
    drawTextAt(canvas,
               start + ". F1, Escape or Back returns to the fight", LEFT,
               START_TOP, TextSize::Tiny, DIM);

    // The events, and which of them show
    drawLabel(canvas, "Every event", LEFT, LABEL_TOP);
    events_.draw(canvas, LEFT, LIST_TOP, LIST_WIDTH, TINY_LINE,
                 TextSize::Tiny);
    canvas.drawText(events_.where(), WHERE_AREA, TextSize::Small,
                    draw::Align::Left, DIM, draw::Weight::Light);

    // The commands' labels, the page of cards when there's more than one,
    // and the health to be set, between the buttons that change it
    drawLabel(canvas, "Give a card", COMMANDS_LEFT, LABEL_TOP);
    drawLabel(canvas, "Set health", COMMANDS_LEFT, HEALTH_LABEL_TOP);
    const int pages =
        (static_cast<int>(cards_.size()) + CARDS_ON_PAGE - 1) / CARDS_ON_PAGE;
    if (pages > 1)
    {
        canvas.drawText("Page " + std::to_string(cardPage_ + 1) + " of " +
                            std::to_string(pages),
                        {COMMANDS_LEFT, PAGES_TOP, COMMANDS_WIDTH,
                         PAGES_HEIGHT},
                        TextSize::Tiny, draw::Align::Center, DIM,
                        draw::Weight::Light);
    }
    const int who = whose(fight);
    canvas.drawText(std::to_string(health_) + " / " +
                        std::to_string(mostOf(fight, who)),
                    {COMMANDS_LEFT, CHANGE_TOP, COMMANDS_WIDTH, ROW_HEIGHT},
                    TextSize::Small, draw::Align::Center, TEXT,
                    draw::Weight::SemiBold);

    const std::vector<Button> shown = buttons(fight);
    for (std::size_t place = 0; place < shown.size(); ++place)
    {
        const Button& button = shown[place];
        drawButton(canvas, button.area, button.label, button.allowed,
                   static_cast<int>(place) == pressed_, button.size);
    }

    // The note, such as where the record was saved, in Tiny lines
    int y = NOTE_TOP;
    for (const std::string& line : canvas.wrapText(
             note, COMMANDS_WIDTH, TextSize::Tiny, draw::Weight::Light))
    {
        canvas.drawText(line, {COMMANDS_LEFT, y, COMMANDS_WIDTH, TINY_LINE},
                        TextSize::Tiny, draw::Align::Left, DIM,
                        draw::Weight::Light);
        y += TINY_LINE;
    }
}

std::vector<DevScreen::Button> DevScreen::buttons(
    const rules::Fight& fight) const
{
    const bool going = !fight.view().over;
    std::vector<Button> made = {
        Button{BACK_AREA, "Back", Does::Back, 0, true, TextSize::Small},
        Button{EARLIER_AREA, "Earlier", Does::Earlier, 0, events_.canGoBack(),
               TextSize::Small},
        Button{LATER_AREA, "Later", Does::Later, 0, events_.canGoOn(),
               TextSize::Small}};

    // The cards on the page shown, two across, each with its name
    const int count = static_cast<int>(cards_.size());
    const int first = cardPage_ * CARDS_ON_PAGE;
    for (int place = first; place < std::min(first + CARDS_ON_PAGE, count);
         ++place)
    {
        const int at = place - first;
        const Box area = {
            COMMANDS_LEFT + (at % CARDS_ACROSS) * (CARD_WIDTH + GAP),
            LIST_TOP + (at / CARDS_ACROSS) * CARD_STEP, CARD_WIDTH,
            CARD_HEIGHT};
        const std::string& id = cards_[static_cast<std::size_t>(place)];
        const rules::CardDef* def = catalog_.findCard(id);
        made.push_back(Button{area, def != nullptr ? def->name : id,
                              Does::Give, place,
                              fight.canApply(rules::Choice::giveCard(id)),
                              TextSize::Tiny});
    }
    if (count > CARDS_ON_PAGE)
    {
        const int pages = (count + CARDS_ON_PAGE - 1) / CARDS_ON_PAGE;
        made.push_back(Button{{COMMANDS_LEFT, PAGES_TOP, PAGE_BUTTON_WIDTH,
                               PAGES_HEIGHT},
                              "<", Does::CardsBack, 0, cardPage_ > 0,
                              TextSize::Tiny});
        made.push_back(Button{{RIGHT - PAGE_BUTTON_WIDTH, PAGES_TOP,
                               PAGE_BUTTON_WIDTH, PAGES_HEIGHT},
                              ">", Does::CardsOn, 0, cardPage_ + 1 < pages,
                              TextSize::Tiny});
    }

    // Whose health, the buttons that change it, two at either end of their
    // row, and the one that sets it
    const int who = whose(fight);
    made.push_back(Button{{COMMANDS_LEFT, WHOSE_TOP, COMMANDS_WIDTH,
                           ROW_HEIGHT},
                          "Whose: " + nameOf(fight, who), Does::Whose, 0,
                          going, TextSize::Tiny});
    const int lefts[] = {COMMANDS_LEFT, COMMANDS_LEFT + CHANGE_WIDTH +
                                            CHANGE_GAP,
                         RIGHT - 2 * CHANGE_WIDTH - CHANGE_GAP,
                         RIGHT - CHANGE_WIDTH};
    for (std::size_t place = 0; place < std::size(CHANGES); ++place)
    {
        const int change = CHANGES[place];
        made.push_back(Button{{lefts[place], CHANGE_TOP, CHANGE_WIDTH,
                               ROW_HEIGHT},
                              (change > 0 ? "+" : "") + std::to_string(change),
                              Does::Change, change, going, TextSize::Tiny});
    }
    made.push_back(Button{
        {COMMANDS_LEFT, SET_TOP, COMMANDS_WIDTH, ROW_HEIGHT},
        "Set health to " + std::to_string(health_), Does::SetHealth, 0,
        fight.canApply(rules::Choice::setHealth(health_, who)),
        TextSize::Tiny});
    made.push_back(Button{{COMMANDS_LEFT, SAVE_TOP, COMMANDS_WIDTH,
                           SAVE_HEIGHT},
                          "Save record so far", Does::Save, 0, true,
                          TextSize::Small});
    return made;
}

int DevScreen::buttonAt(const std::vector<Button>& buttons,
                        draw::Point point)
{
    for (std::size_t place = 0; place < buttons.size(); ++place)
    {
        if (buttons[place].area.contains(point))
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

    // Turning to another page of events or cards turns a page, and every
    // other button clicks
    const bool page = button.does == Does::Earlier ||
                      button.does == Does::Later ||
                      button.does == Does::CardsBack ||
                      button.does == Does::CardsOn;
    sound().play(page ? sound::Cue::UiPage : sound::Cue::UiClick);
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
    return words::enemyName(fight.view(), who, catalog_);
}

std::vector<ScrollList::Line> DevScreen::eventLines(
    const draw::Canvas& canvas, const rules::Fight& fight) const
{
    // Each is numbered from 1, the numbers lined up on the right, and its
    // fields lined up in columns of characters
    const std::size_t characters =
        charactersIn(canvas, LIST_WIDTH, TextSize::Tiny);
    const std::vector<rules::Event>& events = fight.events();
    const std::size_t digits = std::to_string(events.size()).size();
    std::vector<ScrollList::Line> lines;
    for (std::size_t place = 0; place < events.size(); ++place)
    {
        std::string number = std::to_string(place + 1);
        number.insert(0, digits - number.size(), ' ');
        const std::string line = number + " " + eventLine_(events[place]);
        for (const std::string& piece : brokenLine(line, characters))
        {
            lines.push_back(ScrollList::Line{piece});
        }
    }
    return lines;
}

}
