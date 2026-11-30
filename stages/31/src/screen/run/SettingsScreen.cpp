// How the settings screen draws itself and takes clicks, as
// SettingsScreen.h says.
#include "SettingsScreen.h"
#include <cstddef>   // std::size_t, for a button's place
#include "EndScreens.h"
#include "screen/Buttons.h"
#include "screen/Palette.h"

// From Chapter 30, the settings screen: a framed page over the title's
// painting, as the first build's was, with a row for each setting, at the
// book's text sizes, and Back under them

namespace screen::run
{

namespace
{

// Where each row's name goes, how wide it is, and where its controls start
constexpr int NAME_LEFT = 288;
constexpr int NAME_WIDTH = 270;
constexpr int CONTROLS_LEFT = 576;

// The top of each row, and of the lines under the heading and the pace
constexpr int NOTE_TOP = 116;
constexpr int EFFECTS_TOP = 168;
constexpr int MUSIC_TOP = 240;
constexpr int PACE_TOP = 328;
constexpr int PACE_NOTE_TOP = 400;
constexpr int FULL_SCREEN_TOP = 472;
constexpr int BACK_TOP = 568;
constexpr int PROBLEM_TOP = 636;

// The size of a row, a volume's button and its value, a pace's button, the
// full screen's button, and Back
constexpr int ROW_HEIGHT = 56;
constexpr int STEP_WIDTH = 56;
constexpr int VALUE_WIDTH = 120;
constexpr int PACE_WIDTH = 200;
constexpr int FULL_SCREEN_WIDTH = 240;
constexpr int BACK_WIDTH = 240;

// How wide the lines under the heading and the pace may be, before they
// wrap
constexpr int NOTE_WIDTH = 960;

// What the screen says under its heading and under the pace
constexpr const char* KEPT =
    "Each is kept for the next time the game starts.";
constexpr const char* PACE_NOTE =
    "Fast plays everything on the card table out in half the time. The "
    "fights are the same at either pace.";

// The places of the buttons, in the order buttons() gives them
constexpr int EFFECTS_DOWN = 0;
constexpr int MUSIC_DOWN = 2;
constexpr int NORMAL = 4;
constexpr int FAST = 5;
constexpr int FULL_SCREEN_BUTTON = 6;
constexpr int BACK = 7;

// A row's box that starts this far across, this wide, at this top
draw::Box rowBox(int left, int width, int top)
{
    return {left, top, width, ROW_HEIGHT};
}

// A volume's button that turns it down, or up, in its row
draw::Box stepBox(int top, bool up)
{
    return rowBox(CONTROLS_LEFT + (up ? STEP_WIDTH + VALUE_WIDTH : 0),
                  STEP_WIDTH, top);
}

// Draws a row's name, at the left of its row
void drawName(draw::Canvas& canvas, const std::string& name, int top)
{
    canvas.drawText(name, rowBox(NAME_LEFT, NAME_WIDTH, top),
                    draw::TextSize::Medium, draw::Align::Left, TEXT,
                    draw::Weight::Light);
}

// Draws how a row is set now, in the middle of this box
void drawValue(draw::Canvas& canvas, const std::string& value,
               const draw::Box& box)
{
    canvas.drawText(value, box, draw::TextSize::Medium, draw::Align::Center,
                    LIGHT, draw::Weight::SemiBold);
}

// Draws lines wrapped across the page, each in its middle, from this top,
// at this size, in this color, and returns the height they took
int drawCentred(draw::Canvas& canvas, const std::string& text, int top,
                draw::TextSize size, draw::Color color)
{
    const int step = canvas.lineHeight(size);
    int y = top;
    for (const std::string& line :
         canvas.wrapText(text, NOTE_WIDTH, size, draw::Weight::Light))
    {
        canvas.drawText(line,
                        draw::Box{PAGE_FRAME.x, y, PAGE_FRAME.width, step},
                        size, draw::Align::Center, color,
                        draw::Weight::Light);
        y += step;
    }
    return y - top;
}

}

std::vector<Button> SettingsScreen::buttons(const SettingsInfo& info)
{
    const Volumes& volumes = info.settings.volumes;
    std::vector<Button> all;
    for (const bool music : {false, true})
    {
        const int top = music ? MUSIC_TOP : EFFECTS_TOP;
        all.push_back(Button{stepBox(top, false), "-",
                             louder(volumes, music, -1) != volumes});
        all.push_back(Button{stepBox(top, true), "+",
                             louder(volumes, music, 1) != volumes});
    }
    const bool fast = info.settings.pace == Pace::Fast;
    all.push_back(Button{rowBox(CONTROLS_LEFT, PACE_WIDTH, PACE_TOP),
                         PACE_NORMAL, fast});
    all.push_back(
        Button{rowBox(CONTROLS_LEFT + PACE_WIDTH + 16, PACE_WIDTH, PACE_TOP),
               PACE_FAST, !fast});
    all.push_back(Button{rowBox(CONTROLS_LEFT + VALUE_WIDTH + 16,
                                FULL_SCREEN_WIDTH, FULL_SCREEN_TOP),
                         FULL_SCREEN});
    all.push_back(Button{rowBox(PAGE_FRAME.x +
                                    (PAGE_FRAME.width - BACK_WIDTH) / 2,
                                BACK_WIDTH, BACK_TOP),
                         SETTINGS_BACK});
    return all;
}

void SettingsScreen::reset()
{
    presser_.drop();
}

void SettingsScreen::press(draw::Point point, const SettingsInfo& info)
{
    presser_.press(buttons(info), point);
}

void SettingsScreen::point(draw::Point point)
{
    presser_.point(point);
}

Asked SettingsScreen::release(draw::Point point, const SettingsInfo& info)
{
    const int clicked = presser_.release(buttons(info), point);
    if (clicked < 0)
    {
        return Asked{};
    }
    sound().play(sound::Cue::UiClick);
    if (clicked == FULL_SCREEN_BUTTON)
    {
        return Asked{Asked::Kind::FullScreen};
    }
    if (clicked == BACK)
    {
        return Asked{Asked::Kind::Title};
    }

    // A volume a step down or up, the effects' first, or the pace clicked
    Asked asked{Asked::Kind::Settings};
    asked.settings = info.settings;
    if (clicked < NORMAL)
    {
        const bool music = clicked >= MUSIC_DOWN;
        const bool up = (clicked - EFFECTS_DOWN) % 2 == 1;
        asked.settings.volumes = louder(info.settings.volumes, music,
                                        up ? VOLUME_STEP : -VOLUME_STEP);
    }
    else
    {
        asked.settings.pace = clicked == FAST ? Pace::Fast : Pace::Normal;
    }
    return asked;
}

void SettingsScreen::leave()
{
    presser_.pointerGone();
}

void SettingsScreen::cancelPress()
{
    presser_.drop();
}

Asked SettingsScreen::escape()
{
    return Asked{Asked::Kind::Title};
}

void SettingsScreen::draw(draw::Canvas& canvas,
                          const SettingsInfo& info) const
{
    drawFramedPage(canvas, SETTINGS);
    drawCentred(canvas, KEPT, NOTE_TOP, draw::TextSize::Small, DIM);

    // The rows: each one's name, and how it's set now
    const Volumes& volumes = info.settings.volumes;
    drawName(canvas, "Effects", EFFECTS_TOP);
    drawName(canvas, "Music", MUSIC_TOP);
    for (const bool music : {false, true})
    {
        const int top = music ? MUSIC_TOP : EFFECTS_TOP;
        drawValue(canvas,
                  std::to_string(music ? volumes.music : volumes.effects) +
                      "%",
                  rowBox(CONTROLS_LEFT + STEP_WIDTH, VALUE_WIDTH, top));
    }
    drawName(canvas, "Pace", PACE_TOP);
    drawCentred(canvas, PACE_NOTE, PACE_NOTE_TOP, draw::TextSize::Small,
                DIM);
    drawName(canvas, "Full screen", FULL_SCREEN_TOP);
    drawValue(canvas, info.settings.fullScreen ? "On" : "Off",
              rowBox(CONTROLS_LEFT, VALUE_WIDTH, FULL_SCREEN_TOP));

    // Its buttons, and from Part 6's look check, the pace chosen lit, as
    // Chosen draws a button, so it reads as chosen, not as a button that
    // can't be clicked, which a flat plate means on every screen, and the
    // rest as every button is
    const std::vector<Button> all = buttons(info);
    const int chosen = info.settings.pace == Pace::Fast ? FAST : NORMAL;
    for (std::size_t place = 0; place < all.size(); ++place)
    {
        const Button& button = all[place];
        const int at = static_cast<int>(place);
        const bool pressed = presser_.pressed() == at;
        const bool pointed = presser_.pressed() < 0 &&
                             presser_.pointer().has_value() &&
                             button.area.contains(*presser_.pointer());
        drawButton(canvas, button.area, button.label, button.size,
                   at == chosen
                       ? ButtonState::Chosen
                       : buttonState(button.allowed, pressed, pointed));
    }
    // From Chapter 30's seams, what went wrong with keeping them is in Tiny
    // words, as the title's notes are, so the platform's words for a save
    // that failed, naming its file and why, fit in the frame under Back
    if (!info.problem.empty())
    {
        drawCentred(canvas, info.problem, PROBLEM_TOP, draw::TextSize::Tiny,
                    DAMAGE);
    }
}

}
