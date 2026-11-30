// Chapter 24's tests: what the browser build showed the screens must do, as
// docs/PLATFORM.md says. Where sound waits for a click, Escape doesn't
// count as the first key, since a browser plays nothing for it
#include "doctest/doctest.h"
#include "TestHelpers.h"
#include "../screen/RecordingArt.h"
#include "../screen/RecordingCanvas.h"
#include "../screen/run/RunScreenHelpers.h"
#include "../sound/RecordingSound.h"
#include "screen/Device.h"
#include "screen/Screen.h"
#include "screen/run/TitleScreen.h"

using screen::Device;
using screen::run::TitleScreen;

TEST_CASE("Where sound waits for a click, Escape isn't the first key, since "
          "a browser plays nothing for it")
{
    Device device;
    device.soundWaitsForClick = true;
    MemorySettings settings;
    RecordingSound sound;
    RecordingArt art;
    TitleScreen title(false, "", settings, sound, art, device);

    title.key(keyPress(screen::Key::Escape));
    title.update(60000);
    CHECK(title.light() == 0);
    RecordingCanvas canvas;
    title.draw(canvas);
    CHECK(canvas.shows("Click to light the lamp"));

    click(title, screen::Point{640.0f, 360.0f});
    title.update(60000);
    CHECK(title.light() > 0);
}
