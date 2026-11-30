// Our own tests of the list of the data's problems, from Chapter 25: what
// its note says to do on each device, drawn on the recording canvas. On
// Windows, which can quit, it says where the data files are, to fix them
// and start the game again, and that Escape closes it; in a browser, which
// can't, where Escape closes nothing, to fix the data and reload the page.
#include <string>    // std::string, for the note and what's drawn
#include <vector>    // std::vector, for the problems and the lines drawn
#include "doctest/doctest.h"
#include "screen/Device.h"
#include "screen/debug/ProblemList.h"
#include "../contracts/RecordingCanvas.h"

using namespace screen;
using namespace screen::draw;

namespace
{

// Every line of text the list draws with this note, as one text, so the
// note's words are found however it wrapped them
std::string drawnWith(const std::string& note)
{
    RecordingCanvas canvas;
    const debug::ProblemList list(canvas, "The data files have 1 problem",
                                  note, {"tuning.json: a problem"});
    list.draw(canvas);
    std::string drawn;
    for (const std::string& text : canvas.texts())
    {
        drawn += text + " ";
    }
    return drawn;
}

// Whether this text holds these words
bool holds(const std::string& text, const std::string& words)
{
    return text.find(words) != std::string::npos;
}

}

TEST_CASE("On a device that can quit, the list of problems says where the "
          "data files are, to start the game again, and that Escape closes "
          "it")
{
    const std::string note = debug::problemNote("C:/game/data",
                                                WINDOWS_DEVICE);
    CHECK(note == "The data files are in C:/game/data. Fix the problems, "
                  "and start the game again. Escape closes it.");
    CHECK(holds(drawnWith(note), "Escape closes it"));
}

TEST_CASE("On a device that can't quit, as in a browser, the list of "
          "problems says to fix the data and reload the page, and nothing "
          "of Escape or starting the game again")
{
    for (const Device& device :
         {BROWSER_DEVICE, Device{.canQuit = false}})
    {
        const std::string note = debug::problemNote("/wickdown/data", device);
        CAPTURE(note);
        CHECK(holds(note, "reload the page"));
        CHECK(holds(note, "Fix the problems"));
        CHECK_FALSE(holds(note, "Escape"));
        CHECK_FALSE(holds(note, "start the game again"));

        const std::string drawn = drawnWith(note);
        CHECK(holds(drawn, "reload the page"));
        CHECK_FALSE(holds(drawn, "Escape"));
    }
}
