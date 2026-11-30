// Chapter 23's tests: the screens' side of the platform layer, as
// docs/PLATFORM.md says. When the pointer leaves, as a finger lifts,
// nothing stays explained, though a long press still explains. And the
// title does what the device allows: no Quit where the game can't quit, a
// Full Screen button where there's no Alt+Enter, and a wait in the Dark for
// the first click where sound needs one
#include <string>    // std::string, for the words looked for
#include <vector>    // std::vector, for the Lights told
#include "doctest/doctest.h"
#include "TestHelpers.h"
#include "../screen/RecordingArt.h"
#include "../screen/RecordingCanvas.h"
#include "../screen/run/RunScreenHelpers.h"
#include "../screen/table/TableHelpers.h"
#include "../sound/RecordingSound.h"
#include "screen/Device.h"
#include "screen/FightHolder.h"
#include "screen/FightInPlay.h"
#include "screen/Screen.h"
#include "screen/run/TitleScreen.h"
#include "screen/table/FightScreen.h"
#include "screen/table/Timings.h"

using namespace rules;
using screen::Device;
using screen::FightInPlay;
using screen::LoneFight;
using screen::run::TitleScreen;
using screen::table::FightScreen;
namespace timing = screen::table::timing;

namespace
{

// What the Pale Crawler's next move's tip begins with
const std::string TIP = "When you end your turn, the Pale Crawler will";

// A fight against the Pale Crawler on the card table, in the Bright, with
// the table settled and drawn, and where its next move, an attack, shows
struct Table
{
    Catalog catalog = tableCatalog();
    LoneFight fight{catalog,
                    setupWith(copies("brace", 10), {"pale_crawler"})};
    FightInPlay play{fight};
    RecordingSound sound;
    RecordingArt art;
    FightScreen table{catalog, play, sound, art};
    RecordingCanvas canvas;
    screen::Point attack;

    Table()
    {
        settle(table);
        redraw(table, canvas);
        attack = canvas.middleOf("Attack 6");
    }

    // Lets this much time pass, and draws the table again
    void wait(int milliseconds)
    {
        table.update(milliseconds);
        redraw(table, canvas);
    }
};

// The title on a device that allows this, with nothing saved, and drawn
struct Title
{
    MemorySettings settings;
    RecordingSound sound;
    RecordingArt art;
    TitleScreen title;
    RecordingCanvas canvas;

    explicit Title(const Device& device)
        : title(false, "", settings, sound, art, device)
    {
        title.draw(canvas);
    }

    // Draws the title again
    void redraw()
    {
        canvas.clear();
        title.draw(canvas);
    }
};

}

TEST_CASE("Pointing explains, and the pointer leaving puts it away")
{
    Table on;
    on.table.move(on.attack);
    on.wait(timing::POINTING);
    REQUIRE(says(on.canvas, TIP));

    on.table.leave();
    on.wait(timing::POINTING);
    CHECK_FALSE(says(on.canvas, TIP));
}

TEST_CASE("A finger's tap leaves nothing explained once the finger lifts")
{
    // A finger moves the pointer to where it touches, taps, and lifts
    Table on;
    on.table.move(on.attack);
    click(on.table, on.attack);
    on.table.leave();
    on.wait(timing::POINTING);
    CHECK_FALSE(says(on.canvas, TIP));
}

TEST_CASE("A long press explains, and lifting the finger puts it away")
{
    Table on;
    on.table.move(on.attack);
    on.table.press(on.attack);
    on.wait(timing::LONG_PRESS);
    REQUIRE(says(on.canvas, TIP));

    on.table.release(on.attack);
    on.table.leave();
    on.wait(timing::POINTING);
    CHECK_FALSE(says(on.canvas, TIP));
}

TEST_CASE("On Windows, the title is as it was")
{
    Title on{Device{}};
    CHECK(on.canvas.shows("Quit"));
    CHECK_FALSE(on.canvas.shows("Full Screen"));
    CHECK_FALSE(on.canvas.shows("Click to light the lamp"));
    on.title.update(60000);
    CHECK(on.title.light() > 0);
}

TEST_CASE("Where the game can't quit, the title has no Quit, and Escape "
          "does nothing")
{
    Device device;
    device.canQuit = false;
    Title on{device};
    CHECK_FALSE(on.canvas.shows("Quit"));
    on.title.key(keyPress(screen::Key::Escape));
    CHECK_FALSE(on.title.finished());
}

TEST_CASE("Where there's no full-screen key, a button on the title switches "
          "full screen")
{
    // As in a browser, where there's no Quit either
    Device device;
    device.canQuit = false;
    device.fullScreenKey = false;
    Title on{device};
    REQUIRE(on.canvas.shows("Full Screen"));
    REQUIRE(on.settings.filling);

    click(on.title, on.canvas.middleOf("Full Screen"));
    CHECK_FALSE(on.settings.filling);
    CHECK_FALSE(on.title.finished());

    on.redraw();
    click(on.title, on.canvas.middleOf("Full Screen"));
    CHECK(on.settings.filling);
}

TEST_CASE("Where sound waits for a click, the title waits in the Dark for "
          "the first click or key, which does nothing more")
{
    Device device;
    device.soundWaitsForClick = true;
    Title on{device};
    CHECK(on.canvas.shows("Click to light the lamp"));
    CHECK_FALSE(on.canvas.shows("New Expedition"));
    on.title.update(60000);
    CHECK(on.title.light() == 0);
    CHECK(on.sound.lights == std::vector<int>{0});

    SUBCASE("A click, where Try a Fight is once it shows")
    {
        click(on.title, screen::Point{640.0f, 409.0f});
    }
    SUBCASE("A key")
    {
        screen::KeyPress press = keyPress(screen::Key::Character);
        press.character = 'a';
        on.title.key(press);
    }
    CHECK_FALSE(on.title.finished());

    on.title.update(60000);
    CHECK(on.title.light() > 0);
    on.redraw();
    CHECK(on.canvas.shows("New Expedition"));
    CHECK_FALSE(on.canvas.shows("Click to light the lamp"));
}
