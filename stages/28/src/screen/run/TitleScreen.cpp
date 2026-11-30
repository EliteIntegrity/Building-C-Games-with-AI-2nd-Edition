// How the title draws itself and takes clicks and keys, on the device it's
// told of, as EndScreens.h says.
#include "EndScreens.h"
#include <cstddef>   // std::size_t, for the place of a button clicked
#include <SDL3/SDL.h>
#include "screen/Pictures.h"
#include "words/Journal.h"

// From Chapter 16, the title, from Chapter 20 with its volumes, from
// Chapter 23 on the device the game hands it, and from Chapter 28 with the
// Field Journal's button, as EndScreens.h says
namespace screen::run
{

namespace
{

// Where the title's buttons go, with room for the line saying where the
// saved run is under Carry On, and the note under them all. From Chapter
// 28, Practice Fights and the Field Journal share a row under Carry On,
// side by side, in the painting's dark middle, as New Expedition and
// Carry On are, which stay where they were
constexpr draw::Box NEW_AREA = {490, 400, 300, 56};
constexpr draw::Box CARRY_ON_AREA = {490, 480, 300, 56};
constexpr draw::Box PRACTICE_AREA = {330, 580, 300, 56};
constexpr draw::Box JOURNAL_AREA = {650, 580, 300, 56};
constexpr int NOTE_TOP = 652;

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

// From Chapter 23, where the Full Screen button goes, on a device with no
// key for it: under the volumes, ending where their rows end, and from
// Chapter 28 beside the Field Journal, in the same row, with the same space
// between them as between Practice Fights and the journal
constexpr int VOLUME_RIGHT =
    VOLUME_LEFT + VOLUME_NAME + 2 * VOLUME_BUTTON + VOLUME_VALUE;
constexpr int ROW_GAP =
    JOURNAL_AREA.x - (PRACTICE_AREA.x + PRACTICE_AREA.width);
constexpr int FULL_SCREEN_LEFT =
    JOURNAL_AREA.x + JOURNAL_AREA.width + ROW_GAP;
constexpr draw::Box FULL_SCREEN_AREA = {FULL_SCREEN_LEFT, PRACTICE_AREA.y,
                                        VOLUME_RIGHT - FULL_SCREEN_LEFT,
                                        PRACTICE_AREA.height};

// From Chapter 23, where the words to light the lamp go, in the Dark: where
// the buttons will be
constexpr int LAMP_WORDS_TOP = NEW_AREA.y;

// Where the lines under the title's name start, and how wide they are, as
// on the screens around the places
constexpr int LINES_LEFT = 280;
constexpr int LINES_WIDTH = 720;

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

}

Asked TitleScreen::handle(const SDL_Event& event, const TitleInfo& info)
{
    // From Chapter 23, Escape and the other keys, once for each press
    if (event.type == SDL_EVENT_KEY_DOWN)
    {
        if (event.key.repeat)
        {
            return Asked{};
        }
        return event.key.key == SDLK_ESCAPE ? escape(info) : key(info);
    }
    draw::Point point;
    if (moveOf(event, point))
    {
        this->point(point);
        return Asked{};
    }
    bool down = false;
    if (!pointOf(event, point, down))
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
    // In the Dark, a press is half of the click that lights the lamp
    if (waiting(info))
    {
        pressedInDark_ = true;
        return;
    }
    presser_.press(buttons(info), point);
}

void TitleScreen::point(draw::Point point)
{
    presser_.point(point);
}

Asked TitleScreen::release(draw::Point point, const TitleInfo& info)
{
    if (waiting(info))
    {
        if (!pressedInDark_)
        {
            return Asked{};
        }
        return lightLamp();
    }
    const std::vector<Button> all = buttons(info);
    const int clicked = presser_.release(all, point);
    if (clicked < 0)
    {
        return Asked{};
    }
    sound().play(sound::Cue::UiClick);

    // From Chapter 28, the Field Journal's button comes after the volumes,
    // and then Full Screen's, where there's one, so they're known by their
    // labels
    const std::string& label = all[static_cast<std::size_t>(clicked)].label;
    if (label == words::FIELD_JOURNAL)
    {
        return Asked{Asked::Kind::Journal};
    }
    if (label == FULL_SCREEN)
    {
        return Asked{Asked::Kind::FullScreen};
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

void TitleScreen::leave()
{
    presser_.pointerGone();
}

void TitleScreen::cancelPress()
{
    pressedInDark_ = false;
    presser_.drop();
}

Asked TitleScreen::escape(const TitleInfo& info)
{
    // From Chapter 25, the same in the Dark as lit: a page can't start its
    // sound at Escape, so it never lights the lamp
    return info.device.canQuit ? Asked{Asked::Kind::Quit} : Asked{};
}

Asked TitleScreen::key(const TitleInfo& info)
{
    return waiting(info) ? lightLamp() : Asked{};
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
    all.push_back(Button{JOURNAL_AREA, words::FIELD_JOURNAL});
    if (!info.device.fullScreenKey)
    {
        all.push_back(Button{FULL_SCREEN_AREA, FULL_SCREEN});
    }
    return all;
}

void TitleScreen::draw(draw::Canvas& canvas, const TitleInfo& info) const
{
    // From Chapter 21, the title's painting fills the screen, lit as the
    // backdrop always was. Its middle is dark, where the words go, and the
    // volumes, over its lit rock, have a panel of their own. From Chapter
    // 23, while it waits for the first click or key, it's in the Dark, with
    // only its name and the words that say to light the lamp
    canvas.fillBox(draw::SCREEN, CAVE);
    canvas.drawPicture(std::string(TITLE_PICTURE), draw::SCREEN);
    if (waiting(info))
    {
        canvas.lightScreen(0);
        drawHeading(canvas, "Wickdown", 150, LIGHT);
        canvas.drawText(LIGHT_THE_LAMP,
                        draw::Box{0, LAMP_WORDS_TOP, draw::SCREEN_WIDTH,
                                  canvas.lineHeight(draw::TextSize::Medium)},
                        draw::TextSize::Medium, draw::Align::Center, TEXT,
                        draw::Weight::Light);
        return;
    }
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
    // From Chapter 22's review, a save that failed says so first, and from
    // Part 4's review, a keeping of the volumes that failed next, and last,
    // in dim words, that the music is on its way, while it is
    int top = NOTE_TOP;
    for (const std::string* text :
         {&info.problem, &info.volumesProblem, &info.note})
    {
        if (!text->empty())
        {
            top += drawWrapped(canvas, *text,
                               draw::Box{LINES_LEFT, top, LINES_WIDTH, 0},
                               draw::TextSize::Tiny, DAMAGE);
        }
    }
    if (info.musicComing)
    {
        drawWrapped(canvas, MUSIC_COMING,
                    draw::Box{LINES_LEFT, top, LINES_WIDTH, 0},
                    draw::TextSize::Tiny, DIM);
    }
}

bool TitleScreen::waiting(const TitleInfo& info) const
{
    return info.device.soundWaitsForClick && !lit_;
}

Asked TitleScreen::lightLamp()
{
    // Nothing begun in the Dark goes on once it's lit, and the sound starts
    // with what this asks, so it plays nothing
    lit_ = true;
    pressedInDark_ = false;
    presser_.drop();
    return Asked{Asked::Kind::LightLamp};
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

}
