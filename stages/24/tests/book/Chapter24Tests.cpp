// Chapter 24's tests: what the browser build showed the screens must do, as
// docs/PLATFORM.md says. Where sound waits for a click, Escape doesn't
// count as the first key, since a browser plays nothing for it
#include "doctest/doctest.h"
#include "TestHelpers.h"
#include "ScreenHelpers.h"
#include "../contracts/RecordingCanvas.h"
#include "../contracts/RecordingSound.h"
#include "screen/Device.h"

using screen::Device;
using screen::draw::RecordingCanvas;
using sound::RecordingSound;

// Ours says these in other words, so the book's title is made from ours, in
// ScreenHelpers.h, which says how: TitleFront for its TitleScreen, and Key
// for its screen::Key. The book's RecordingCanvas::shows() is the helper
// shows(), since ours, a contract's, has none, and the book's Art isn't
// handed in, since ours draws its pictures through the canvas. Our game
// units are whole numbers, where the book's are floats

// A different rule, so this fails twice, at its first two checks: the
// book's title, where sound waits for a click, stays in the Dark at
// Escape, and ours is lit by it, as the first key, Escape among them, in
// our docs/PLATFORM.md, with no words to light the lamp. The click is where
// our title has no button, so it does nothing, and the title stays lit, as
// the last check asks
TEST_CASE("Where sound waits for a click, Escape isn't the first key, since "
          "a browser plays nothing for it" * doctest::expected_failures(2))
{
    Device device;
    device.soundWaitsForClick = true;
    MemorySettings settings;
    RecordingSound sound;
    TitleFront title(false, "", settings, sound, device);

    title.key(keyPress(Key::Escape));
    title.update(60000);
    CHECK(title.light() == 0);
    RecordingCanvas canvas;
    title.draw(canvas);
    CHECK(shows(canvas, "Click to light the lamp"));

    click(title, screen::draw::Point{640, 360});
    title.update(60000);
    CHECK(title.light() > 0);
}
