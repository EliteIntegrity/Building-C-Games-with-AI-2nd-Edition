// How the title, a cache, a fight's end and the run's end draw themselves
// and take clicks, as EndScreens.h says.
#include "EndScreens.h"
#include <cstddef>   // std::size_t, for places in the events and the deck
#include <utility>   // std::pair, for the deck's cards and their counts
#include "screen/EventText.h"
#include "screen/Pictures.h"

// From Chapter 16, the title, a fight's end and the run's end, as
// EndScreens.h says
namespace screen::run
{

namespace
{

// Where the title's three buttons go, with room for the line saying where
// the saved run is under Carry On, and the note under them all, and the
// button that goes on from a fight's end or the run's
constexpr draw::Box NEW_AREA = {490, 400, 300, 56};
constexpr draw::Box CARRY_ON_AREA = {490, 480, 300, 56};
constexpr draw::Box PRACTICE_AREA = {490, 580, 300, 56};
constexpr int NOTE_TOP = 652;
constexpr draw::Box ON_AREA = {450, 640, 380, 52};

// From Chapter 20, where the title's volumes go, beside its buttons, on the
// right: a row each, the effects' and then the music's, with its name, the
// button that turns it down, how loud it is, and the one that turns it up
constexpr int VOLUME_LEFT = 860;
constexpr int VOLUME_TOP = 400;
constexpr int VOLUME_ROW = 64;
constexpr int VOLUME_HEIGHT = 48;
constexpr int VOLUME_NAME = 150;
constexpr int VOLUME_BUTTON = 56;
constexpr int VOLUME_VALUE = 96;

// The box of the volume's row's piece that starts this far across it, this
// wide, in the effects' row or the music's
draw::Box volumeBox(bool music, int across, int width)
{
    return draw::Box{VOLUME_LEFT + across,
                     VOLUME_TOP + (music ? VOLUME_ROW : 0), width,
                     VOLUME_HEIGHT};
}

// The button that turns a volume down, or up
draw::Box volumeButton(bool music, bool up)
{
    const int across =
        VOLUME_NAME + (up ? VOLUME_BUTTON + VOLUME_VALUE : 0);
    return volumeBox(music, across, VOLUME_BUTTON);
}

// Draws one volume's row but its buttons: its name, and how loud it is
void drawVolume(draw::Canvas& canvas, bool music, int volume)
{
    canvas.drawText(music ? "Music" : "Effects",
                    volumeBox(music, 0, VOLUME_NAME), draw::TextSize::Small,
                    draw::Align::Left, TEXT, draw::Weight::Light);
    canvas.drawText(std::to_string(volume) + "%",
                    volumeBox(music, VOLUME_NAME + VOLUME_BUTTON,
                              VOLUME_VALUE),
                    draw::TextSize::Small, draw::Align::Center, TEXT,
                    draw::Weight::SemiBold);
}

// From Chapter 21: the panel behind the title's volumes, which are over
// the painting's lit rock, at the right, where the art orders didn't keep
// it dark, as they kept its middle
constexpr draw::Box VOLUME_PANEL = {VOLUME_LEFT - 16, VOLUME_TOP - 12,
                                    VOLUME_NAME + 2 * VOLUME_BUTTON +
                                        VOLUME_VALUE + 32,
                                    VOLUME_ROW + VOLUME_HEIGHT + 24};

// Where the lines under a heading start, and how wide they are
constexpr int LINES_LEFT = 280;
constexpr int LINES_WIDTH = 720;

// A line of one span, in a color
std::vector<draw::Span> lineOf(const std::string& text, draw::Color color,
                               bool bold = false)
{
    return {draw::Span{text, color,
                       bold ? draw::Weight::SemiBold : draw::Weight::Light}};
}

// The run's own events since its last fight ended, which are what that
// fight's end brought
std::vector<rules::Event> sinceFight(const std::vector<rules::Event>& events)
{
    std::size_t from = events.size();
    for (std::size_t event = 0; event < events.size(); ++event)
    {
        if (events[event].kind == rules::EventKind::FightWon ||
            events[event].kind == rules::EventKind::FightLost)
        {
            from = event + 1;
        }
    }
    std::vector<rules::Event> own;
    for (std::size_t event = from; event < events.size(); ++event)
    {
        own.push_back(events[event]);
    }
    return own;
}

}

Asked TitleScreen::handle(const SDL_Event& event, const TitleInfo& info)
{
    draw::Point point;
    bool down = false;
    if (followPointer(event, presser_) || !pointOf(event, point, down))
    {
        return Asked{};
    }
    if (down)
    {
        press(point, info);
        return Asked{};
    }
    return release(point, info);
}

void TitleScreen::press(draw::Point point, const TitleInfo& info)
{
    presser_.press(buttons(info), point);
}

Asked TitleScreen::release(draw::Point point, const TitleInfo& info)
{
    const int clicked = presser_.release(buttons(info), point);
    if (clicked >= 0)
    {
        sound().play(sound::Cue::UiClick);
    }
    switch (clicked)
    {
    case 0:
        return Asked{Asked::Kind::NewRun};
    case 1:
        return Asked{Asked::Kind::CarryOn};
    case 2:
        return Asked{Asked::Kind::Practice};
    case 3:
    case 4:
    case 5:
    case 6:
    {
        // The effects' down and up, and then the music's
        const bool music = clicked >= 5;
        const int by = clicked % 2 == 0 ? VOLUME_STEP : -VOLUME_STEP;
        return Asked{Asked::Kind::Volumes, {},
                     louder(info.volumes, music, by)};
    }
    default:
        return Asked{};
    }
}

std::vector<Button> TitleScreen::buttons(const TitleInfo& info)
{
    std::vector<Button> all = {
        Button{NEW_AREA, "New Expedition"},
        Button{CARRY_ON_AREA, "Carry On", info.canCarryOn},
        Button{PRACTICE_AREA, "Practice Fights"}};
    for (const bool music : {false, true})
    {
        all.push_back(Button{volumeButton(music, false), "-",
                             louder(info.volumes, music, -1) != info.volumes});
        all.push_back(Button{volumeButton(music, true), "+",
                             louder(info.volumes, music, 1) != info.volumes});
    }
    return all;
}

void TitleScreen::draw(draw::Canvas& canvas, const TitleInfo& info) const
{
    // From Chapter 21, the title's painting fills the screen, lit as the
    // backdrop always was. Its middle is dark, where the words go, and the
    // volumes, over its lit rock, have a panel of their own
    canvas.fillBox(draw::SCREEN, CAVE);
    canvas.drawPicture(std::string(TITLE_PICTURE), draw::SCREEN);
    canvas.lightScreen(rules::MAX_LIGHT - 2);
    canvas.fillBox(VOLUME_PANEL, PANEL);
    drawHeading(canvas, "Wickdown", 150, LIGHT);
    drawWrapped(canvas,
                "Long ago, an expedition went down into the cave and never "
                "came back. Follow their chalk marks down, by the light of "
                "a lamp that burns lower in every fight.",
                draw::Box{LINES_LEFT, 240, LINES_WIDTH, 0},
                draw::TextSize::Small, TEXT);
    drawButtons(canvas, buttons(info), presser_.pressed(),
                presser_.pointer());
    drawVolume(canvas, false, info.volumes.effects);
    drawVolume(canvas, true, info.volumes.music);
    const int tiny = canvas.lineHeight(draw::TextSize::Tiny);
    if (!info.saved.empty())
    {
        canvas.drawText(info.saved,
                        draw::Box{0, CARRY_ON_AREA.y + CARRY_ON_AREA.height +
                                         6,
                                  draw::SCREEN_WIDTH, tiny},
                        draw::TextSize::Tiny, draw::Align::Center, DIM,
                        draw::Weight::Light);
    }
    // From Chapter 22's review, a save that failed says so first
    int top = NOTE_TOP;
    for (const std::string* text : {&info.problem, &info.note})
    {
        if (!text->empty())
        {
            top += drawWrapped(canvas, *text,
                               draw::Box{LINES_LEFT, top, LINES_WIDTH, 0},
                               draw::TextSize::Tiny, DAMAGE);
        }
    }
}

std::string savedLine(const rules::Run& run)
{
    const rules::RunView view = run.view();
    const rules::Fight* fight = run.fight();
    const int health = view.phase == rules::RunPhase::Fight && fight != nullptr
                           ? fight->view().health
                           : view.health;
    const std::string where =
        view.level == 0
            ? "Above the cave"
            : view.level > rules::LEVELS
                  ? "At the bottom of the cave"
                  : "Level " + std::to_string(view.level) + ", " +
                        zoneName(view.level);
    return where + ": " + std::to_string(health) + " of " +
           std::to_string(view.maxHealth) + " health, " +
           std::to_string(view.silver) + " silver";
}

CacheScreen::CacheScreen(const rules::Catalog& catalog) : catalog_(catalog)
{
}

std::vector<Button> CacheScreen::buttons(const rules::Run&) const
{
    return {Button{ON_AREA, "Continue"}};
}

Asked CacheScreen::click(int, const rules::Run&)
{
    return Asked{Asked::Kind::Continue};
}

void CacheScreen::draw(draw::Canvas& canvas, const rules::Run& run) const
{
    const rules::RunView view = run.view();
    drawBackdrop(canvas, view.lamp);
    drawBar(canvas, view, catalog_);
    drawHeading(canvas, "A Cache", BODY_TOP + 20, FIND);
    const int height =
        drawWrapped(canvas,
                    "A bundle wrapped in oilcloth, tucked into a niche and "
                    "marked with the first expedition's chalk: a cross in a "
                    "ring, for supplies left behind.",
                    draw::Box{LINES_LEFT, BODY_TOP + 120, LINES_WIDTH, 0},
                    draw::TextSize::Small, TEXT);
    // A find, or once the hero has every one, the silver it holds instead
    const std::vector<rules::Event> here = sinceMoved(run.events());
    std::vector<std::vector<draw::Span>> lines = outcomeLines(here, catalog_);
    bool found = false;
    for (const rules::Event& event : here)
    {
        found = found || event.kind == rules::EventKind::FindGained;
    }
    if (!found)
    {
        lines.insert(lines.begin(),
                     lineOf("It holds nothing you don't carry already",
                            DIM));
    }
    drawSpanLines(canvas, lines, LINES_LEFT, BODY_TOP + 150 + height,
                  LINES_WIDTH, draw::TextSize::Medium);
    drawButtons(canvas, buttons(run), pressed(), pointer());
}

FightEndScreen::FightEndScreen(const rules::Catalog& catalog)
    : catalog_(catalog)
{
}

std::vector<Button> FightEndScreen::buttons(const rules::Run& run) const
{
    const rules::RunPhase phase = run.view().phase;
    const bool over =
        phase == rules::RunPhase::Won || phase == rules::RunPhase::Lost;
    return {Button{ON_AREA, over ? "The Expedition's Log" : "Continue"}};
}

Asked FightEndScreen::click(int, const rules::Run&)
{
    return Asked{Asked::Kind::Continue};
}

std::vector<std::string> FightEndScreen::endLines(
    const rules::Fight& fight) const
{
    const std::vector<rules::Event>& events = fight.events();
    std::size_t from = 0;
    for (std::size_t event = 0; event < events.size(); ++event)
    {
        if (events[event].kind == rules::EventKind::Died)
        {
            from = event + 1;
        }
    }
    const rules::FightView view = fight.view();
    std::vector<std::string> lines;
    for (std::size_t event = from; event < events.size(); ++event)
    {
        const rules::Event& one = events[event];
        if (one.kind == rules::EventKind::FindWoke ||
            (one.kind == rules::EventKind::Healed && one.who == rules::HERO))
        {
            lines.push_back(eventText(one, view, catalog_));
        }
    }
    return lines;
}

void FightEndScreen::draw(draw::Canvas& canvas, const rules::Run& run) const
{
    const rules::RunView view = run.view();
    drawBackdrop(canvas, view.lamp);
    drawBar(canvas, view, catalog_);
    const rules::Fight* fight = run.fight();
    const bool won = fight != nullptr && fight->view().won;
    drawHeading(canvas,
                view.phase == rules::RunPhase::Won ? "The Bottom of the Cave"
                : won ? "The Fight Is Won"
                      : "The Fight Is Lost",
                BODY_TOP + 20, won ? LIGHT : DAMAGE);

    std::vector<std::vector<draw::Span>> lines;
    if (fight != nullptr && won)
    {
        const std::vector<std::string> ending = endLines(*fight);
        if (!ending.empty())
        {
            lines.push_back(lineOf("As the fight ends", BRASS, true));
            for (const std::string& line : ending)
            {
                lines.push_back(lineOf(line, HEALING));
            }
            lines.push_back({});
        }
    }
    lines.push_back(
        {draw::Span{"Your health: ", TEXT},
         draw::Span{std::to_string(view.health) + " of " +
                        std::to_string(view.maxHealth),
                    won ? HEALING : DAMAGE, draw::Weight::SemiBold}});
    const std::vector<std::vector<draw::Span>> rewards =
        outcomeLines(sinceFight(run.events()), catalog_);
    if (!rewards.empty())
    {
        lines.push_back({});
        lines.push_back(lineOf(won ? "Your rewards" : "The end", BRASS, true));
        lines.insert(lines.end(), rewards.begin(), rewards.end());
    }
    drawSpanLines(canvas, lines, LINES_LEFT, BODY_TOP + 120, LINES_WIDTH,
                  draw::TextSize::Small);
    drawButtons(canvas, buttons(run), pressed(), pointer());
}

RunEndScreen::RunEndScreen(const rules::Catalog& catalog)
    : catalog_(catalog)
{
}

std::vector<Button> RunEndScreen::buttons(const rules::Run&) const
{
    return {Button{ON_AREA, "Back to the Title"}};
}

Asked RunEndScreen::click(int, const rules::Run&)
{
    return Asked{Asked::Kind::Title};
}

std::vector<std::string> RunEndScreen::logLines(const rules::Run& run,
                                                const rules::Catalog& catalog)
{
    const rules::RunView view = run.view();
    std::vector<std::string> lines;
    if (view.phase == rules::RunPhase::Won)
    {
        lines.push_back("Reached the bottom of the cave, and beat what "
                        "waited there");
    }
    else
    {
        lines.push_back(view.level == 0
                            ? "Lost before the first level"
                            : "Lost on level " + std::to_string(view.level) +
                                  ", in " + zoneName(view.level));
    }
    int fights = 0;
    for (const rules::Event& event : run.events())
    {
        fights += event.kind == rules::EventKind::FightWon ? 1 : 0;
    }
    lines.push_back("Seed " + std::to_string(run.seed()));
    lines.push_back("Fights won: " + std::to_string(fights));
    lines.push_back("Health at the end: " + std::to_string(view.health) +
                    " of " + std::to_string(view.maxHealth));
    lines.push_back("Silver: " + std::to_string(view.silver));

    // The deck, card by card in the order each first joined it, with how
    // many of each
    std::vector<std::pair<std::string, int>> counts;
    for (const std::string& id : view.deck)
    {
        bool counted = false;
        for (auto& [card, count] : counts)
        {
            if (card == id)
            {
                ++count;
                counted = true;
            }
        }
        if (!counted)
        {
            counts.push_back({id, 1});
        }
    }
    std::string deck = "Deck, " + std::to_string(view.deck.size()) +
                       " cards:";
    for (std::size_t one = 0; one < counts.size(); ++one)
    {
        deck += (one == 0 ? " " : ", ") + std::to_string(counts[one].second) +
                " " + cardName(catalog, counts[one].first);
    }
    lines.push_back(deck);
    std::string finds = "Finds:";
    for (std::size_t one = 0; one < view.finds.size(); ++one)
    {
        finds += (one == 0 ? " " : ", ") +
                 findName(catalog, view.finds[one].id) +
                 (view.finds[one].broken ? " (broken)" : "");
    }
    lines.push_back(view.finds.empty() ? "Finds: none" : finds);
    return lines;
}

void RunEndScreen::draw(draw::Canvas& canvas, const rules::Run& run) const
{
    const rules::RunView view = run.view();
    const bool won = view.phase == rules::RunPhase::Won;
    drawBackdrop(canvas, won ? rules::MAX_LIGHT : 0);
    drawHeading(canvas, "The Expedition's Log", 40, won ? LIGHT : TEXT);
    const std::vector<std::string> log = logLines(run, catalog_);
    std::vector<std::vector<draw::Span>> lines;
    for (std::size_t line = 0; line < log.size(); ++line)
    {
        const draw::Color color = line == 0   ? (won ? LIGHT : DAMAGE)
                                  : line == 5 ? BRASS
                                  : line == 6 ? FIND
                                              : TEXT;
        lines.push_back(lineOf(log[line], color, line == 0));
        lines.push_back({});
    }
    drawSpanLines(canvas, lines, LINES_LEFT - 80, 140, LINES_WIDTH + 160,
                  draw::TextSize::Small);
    drawButtons(canvas, buttons(run), pressed(), pointer());
}

}
