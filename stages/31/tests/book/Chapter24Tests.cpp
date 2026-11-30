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

// From Chapter 25, ours keeps the book's rule, as our docs/SAME.md says:
// where sound waits for a click, Escape isn't one of the keys that light
// the lamp, so the title stays in the Dark, and the click lights it. It was
// marked to fail twice, at its first two checks, while ours lit the title
// at Escape, as the first key, Escape among them
TEST_CASE("Where sound waits for a click, Escape isn't the first key, since "
          "a browser plays nothing for it")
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
