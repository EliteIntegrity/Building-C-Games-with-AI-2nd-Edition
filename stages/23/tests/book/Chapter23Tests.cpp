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
#include "ScreenHelpers.h"
#include "../contracts/RecordingCanvas.h"
#include "../contracts/RecordingSound.h"
#include "rules/Fight.h"
#include "screen/Device.h"

using namespace rules;
using screen::Device;
using screen::draw::RecordingCanvas;
using sound::RecordingSound;

// Ours says these in other words, so the book's fronts of its title and
// its card table are made from ours, in ScreenHelpers.h, which says how:
// TitleFront for its TitleScreen, and TableFront for its FightScreen,
// which holds a fight on its own, our Fight, where the book's holds a
// LoneFight through a FightInPlay. The book's RecordingCanvas::shows() and
// middleOf(), and its RecordingSound::lights, are the helpers shows(),
// middleOf() and lightsTold(), since ours, a contract's, has none of them,
// and the book's Art isn't handed in, since ours draws its pictures through
// the canvas. Our game units are whole numbers, where the book's are floats

namespace
{

// What the Pale Crawler's next move's tip begins with: ours names its move,
// where the book's says when it comes
const std::string TIP = "The Pale Crawler's Bite will";

// A fight against the Pale Crawler on the card table, in the Bright, with
// the table settled and drawn, and where its next move, an attack, shows
struct Table
{
    Catalog catalog = tableCatalog();
    Fight fight{catalog, setupWith(copies("brace", 10), {"pale_crawler"})};
    RecordingSound sound;
    TableFront table{catalog, fight, sound};
    RecordingCanvas canvas;
    screen::draw::Point attack;

    Table()
    {
        settle(table);
        redraw(table, canvas);
        attack = middleOf(canvas, "Attack 6");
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
    TitleFront title;
    RecordingCanvas canvas;

    explicit Title(const Device& device)
        : title(false, "", settings, sound, device)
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

// A different rule, so this fails once, at its first check: the book's
// title has a Quit button on Windows, and ours has none, there or anywhere,
// since Escape on the title is how the game quits, as it always was
TEST_CASE("On Windows, the title is as it was" *
          doctest::expected_failures(1))
{
    Title on{Device{}};
    CHECK(shows(on.canvas, "Quit"));
    CHECK_FALSE(shows(on.canvas, "Full Screen"));
    CHECK_FALSE(shows(on.canvas, "Click to light the lamp"));
    on.title.update(60000);
    CHECK(on.title.light() > 0);
}

TEST_CASE("Where the game can't quit, the title has no Quit, and Escape "
          "does nothing")
{
    Device device;
    device.canQuit = false;
    Title on{device};
    CHECK_FALSE(shows(on.canvas, "Quit"));
    on.title.key(keyPress(Key::Escape));
    CHECK_FALSE(on.title.finished());
}

// A different rule, so this fails once, at its second REQUIRE, which ends
// it: the book's game starts filling the screen, and ours starts in its
// window, as a page in a browser does, which may go full screen only at a
// click. Our title's button switches full screen at each click, as the
// rest checks
TEST_CASE("Where there's no full-screen key, a button on the title switches "
          "full screen" * doctest::expected_failures(1))
{
    // As in a browser, where there's no Quit either
    Device device;
    device.canQuit = false;
    device.fullScreenKey = false;
    Title on{device};
    REQUIRE(shows(on.canvas, "Full Screen"));
    REQUIRE(on.settings.filling);

    click(on.title, middleOf(on.canvas, "Full Screen"));
    CHECK_FALSE(on.settings.filling);
    CHECK_FALSE(on.title.finished());

    on.redraw();
    click(on.title, middleOf(on.canvas, "Full Screen"));
    CHECK(on.settings.filling);
}

// A different rule, so this fails twice, at its check of the Lights the
// sound was told, once for each subcase: the book's title tells its sound
// it's in the Dark, at 0, as it opens, and ours tells its sound nothing
// before the first click or key, after which the game starts the sound and
// sets the title's mood, as it sets every mood
TEST_CASE("Where sound waits for a click, the title waits in the Dark for "
          "the first click or key, which does nothing more" *
          doctest::expected_failures(2))
{
    Device device;
    device.soundWaitsForClick = true;
    Title on{device};
    CHECK(shows(on.canvas, "Click to light the lamp"));
    CHECK_FALSE(shows(on.canvas, "New Expedition"));
    on.title.update(60000);
    CHECK(on.title.light() == 0);
    CHECK(lightsTold(on.sound) == std::vector<int>{0});

    // Ours is Practice Fights, for the book's Try a Fight, at 640, 608
    SUBCASE("A click, where Try a Fight is once it shows")
    {
        click(on.title, screen::draw::Point{640, 608});
    }
    SUBCASE("A key")
    {
        KeyPress press = keyPress(Key::Character);
        press.character = 'a';
        on.title.key(press);
    }
    CHECK_FALSE(on.title.finished());

    on.title.update(60000);
    CHECK(on.title.light() > 0);
    on.redraw();
    CHECK(shows(on.canvas, "New Expedition"));
    CHECK_FALSE(shows(on.canvas, "Click to light the lamp"));
}
