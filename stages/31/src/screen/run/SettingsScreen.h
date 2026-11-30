// The settings screen, from Chapter 30: the two volumes, the card table's
// pace and full screen, opened from the title, as docs/DESIGN.md says.
#pragma once
#include <string>    // std::string, for what went wrong with a keeping
#include <vector>    // std::vector, for the buttons
#include "ButtonScreen.h"
#include "Settings.h"
#include "screen/Audible.h"
#include "screen/Device.h"
#include "screen/Pressable.h"
#include "screen/draw/Canvas.h"

namespace screen::run
{

// The settings screen's buttons that aren't a volume's, by their labels:
// the two paces, and Back, to the title. Full screen's is FULL_SCREEN, as
// the title's is
constexpr const char* PACE_NORMAL = "Normal";
constexpr const char* PACE_FAST = "Fast";
constexpr const char* SETTINGS_BACK = "Back";

// From Chapter 30: what the settings screen shows: the settings, the device
// the game runs on, as the title's TitleInfo has it, and what went wrong
// with keeping the settings, if it did, until a keeping works, as the
// title says it too
struct SettingsInfo
{
    Settings settings;
    Device device;
    std::string problem;   // such as "Couldn't keep the settings: ..."
};

// From Chapter 30: the settings screen, which the title's SETTINGS button
// opens, as docs/DESIGN.md says. It shows a row for each setting, each with
// its name and how it's set now: "Effects" and "Music", each with how loud
// it is, as in "80%", and a button that turns it down a step, "-", and one
// that turns it up, "+", each of which can be clicked while it can go that
// way, by VOLUME_STEP, as the title's did until Chapter 30; "Pace", with
// PACE_NORMAL and PACE_FAST, the one it's set to marked as chosen, and the
// other clickable; and "Full screen", on every device, since Windows and a
// browser both have it, with "On" or "Off", as the settings say, and a
// FULL_SCREEN button, which asks FullScreen, so the game switches it as it
// handles the click, as a page in a browser must. Under them is
// SETTINGS_BACK, which asks Title, as Escape does, and under that what went
// wrong with keeping the settings, if anything did, in DAMAGE's red. It
// plays UiClick at each click on a button, and it's pointed at as every
// screen is, as Pointed says. Its public parts are what Chapter 30's tests
// hold it to
class SettingsScreen : public Audible, public Pressable
{
public:
    // Its buttons, in the order release() counts them: the effects' "-"
    // and "+", the music's "-" and "+", PACE_NORMAL, PACE_FAST,
    // FULL_SCREEN and SETTINGS_BACK
    static std::vector<Button> buttons(const SettingsInfo& info);

    // Opens with no press under way, as the title opens it
    void reset();

    // Begins a press at this point, in game units
    void press(draw::Point point, const SettingsInfo& info);

    // The pointer is at this point now, in game units, so the button it's
    // on is lit
    void point(draw::Point point);

    // Ends a press at this point, and returns what its click asks:
    // Settings, with the settings changed as the button says, the volume a
    // step down or up, or the pace the one clicked; FullScreen; Title, for
    // SETTINGS_BACK; or Nothing
    Asked release(draw::Point point, const SettingsInfo& info);

    // The pointer has left, as Pointed says
    void leave() override;

    // Calls off the press under way, as Pressable says
    void cancelPress() override;

    // What Escape asks: Title
    Asked escape();

    // Draws the settings, with its buttons
    void draw(draw::Canvas& canvas, const SettingsInfo& info) const;

private:
    Presser presser_;   // the press under way, and where the pointer is
};

}
