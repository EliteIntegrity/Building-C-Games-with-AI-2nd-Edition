// Chapter 21's tests of a picture drawn at its own shape: fittedBox(), in
// Canvas.h, fits a picture inside a box, never stretched, in the middle
// across and on the bottom edge; and the recording canvas draws a picture
// it's given with its size there, as the real canvas does, and records the
// box it drew it in, so a test can see that it kept its shape. A missing
// picture is still drawn as a labeled box, in the whole of its box
#include <algorithm>     // std::max, for the most a side can round off
#include <ostream>       // std::ostream, so doctest can show a string_view
#include <string>        // std::string, for pictures' names
#include <utility>       // std::pair, for pictures' sizes
#include <vector>        // std::vector, for calls and boxes
#include "doctest/doctest.h"
#include "PictureFiles.h"
#include "RecordingCanvas.h"
#include "screen/Pictures.h"

using namespace screen::draw;

namespace
{

// Boxes of many shapes and places to draw pictures into: wide, tall,
// square, the screen, a card's picture's, an enemy's slot, and some odd
const std::vector<Box> BOXES = {
    {0, 0, 1280, 720},  {100, 50, 300, 150}, {100, 50, 150, 300},
    {64, 520, 144, 108}, {64, 520, 136, 54},  {900, 200, 200, 200},
    {7, 9, 33, 101},    {1, 2, 101, 33},     {500, 300, 1, 1},
    {0, 0, 1279, 719},  {12, 34, 257, 150},  {40, 60, 104, 200}};

// Checks that a box drawn for a picture of this size, into this box, keeps
// the picture's shape, as near as whole units can, fits inside the box,
// with one side the box's own, and stands in the middle across and on the
// bottom edge
void checkFitted(int width, int height, const Box& box, const Box& drawn)
{
    CAPTURE(width);
    CAPTURE(height);
    CAPTURE(box);
    CAPTURE(drawn);

    // Inside the box
    CHECK(drawn.x >= box.x);
    CHECK(drawn.x + drawn.width <= box.x + box.width);
    CHECK(drawn.y >= box.y);
    CHECK(drawn.y + drawn.height <= box.y + box.height);

    // One side is the box's, and the other its shape's, rounded down, so
    // the two sides' shape is the picture's to less than a unit
    CHECK((drawn.width == box.width || drawn.height == box.height));
    const long long across = static_cast<long long>(drawn.width) * height;
    const long long down = static_cast<long long>(drawn.height) * width;
    const long long off = across > down ? across - down : down - across;
    CHECK(off < std::max(width, height));

    // In the middle across, the odd unit on the right, and on the bottom
    const int left = drawn.x - box.x;
    const int right = box.x + box.width - (drawn.x + drawn.width);
    CHECK((right == left || right == left + 1));
    CHECK(drawn.y + drawn.height == box.y + box.height);
}

}

TEST_CASE("A picture is fitted inside its box at its own shape, on the "
          "bottom edge and in the middle across")
{
    // The examples Canvas.h gives
    CHECK(fittedBox(1024, 768, {0, 0, 144, 108}) == Box{0, 0, 144, 108});
    CHECK(fittedBox(1024, 1024, {100, 50, 300, 150}) ==
          Box{175, 50, 150, 150});
    CHECK(fittedBox(1024, 1024, {100, 50, 150, 300}) ==
          Box{100, 200, 150, 150});

    // A cave and the title fill the screen, which is their shape
    CHECK(fittedBox(1536, 864, SCREEN) == SCREEN);

    // The caver, 2:3, stands in a wide box at its full height
    CHECK(fittedBox(1024, 1536, {0, 100, 400, 240}) ==
          Box{120, 100, 160, 240});

    // Rounded down, the odd unit on the right
    CHECK(fittedBox(1024, 768, {0, 0, 136, 54}) == Box{32, 0, 72, 54});
    CHECK(fittedBox(1024, 768, {0, 0, 100, 100}) == Box{0, 25, 100, 75});
    CHECK(fittedBox(3, 1, {0, 0, 10, 10}) == Box{0, 7, 10, 3});
    CHECK(fittedBox(1, 3, {0, 0, 10, 10}) == Box{3, 0, 3, 10});

    // An empty box, or a picture with no size, covers nothing
    CHECK(fittedBox(1024, 768, {10, 20, 0, 50}) == Box{10, 20, 0, 0});
    CHECK(fittedBox(1024, 768, {10, 20, 50, -5}) == Box{10, 20, 0, 0});
    CHECK(fittedBox(0, 768, {10, 20, 50, 50}) == Box{10, 20, 0, 0});

    for (const Box& box : BOXES)
    {
        for (const auto& [width, height] :
             {std::pair{1024, 768}, std::pair{1024, 1024},
              std::pair{1024, 1536}, std::pair{1536, 864}, std::pair{1, 3},
              std::pair{7, 2}})
        {
            checkFitted(width, height, box, fittedBox(width, height, box));
        }
    }
}

TEST_CASE("The recording canvas draws a picture it's given with its size at "
          "its own shape, and records where")
{
    RecordingCanvas canvas;
    canvas.addPicture("enemies/pale_crawler", 1024, 1024);
    canvas.addPicture("cards/pick_swing", 1024, 768);
    canvas.drawPicture("enemies/pale_crawler", {100, 50, 300, 150});
    canvas.drawPicture("cards/pick_swing", {64, 520, 144, 108});
    canvas.drawPicture("enemies/drip_bat", {400, 50, 300, 150});

    const std::vector<Call>& calls = canvas.calls();
    REQUIRE(calls.size() == 3);
    CHECK_FALSE(calls[0].missing);
    CHECK(calls[0].box == Box{100, 50, 300, 150});
    CHECK(calls[0].drawn == Box{175, 50, 150, 150});
    CHECK(callText(calls[0]) ==
          "#0 Picture enemies/pale_crawler in {100, 50, 300, 150} drawn in "
          "{175, 50, 150, 150}");

    // A picture of its box's shape fills it
    CHECK_FALSE(calls[1].missing);
    CHECK(calls[1].drawn == calls[1].box);

    // A missing one is a labeled box, in the whole of its box
    CHECK(calls[2].missing);
    CHECK(calls[2].drawn == Box{400, 50, 300, 150});
    CHECK(calls[2].text == "enemies/drip_bat");

    // What's drawn at a point is the picture as it was drawn, so beside a
    // fitted one is nothing of it
    CHECK(canvas.callsAt({200, 100}).size() == 1);
    CHECK(canvas.callsAt({120, 100}).empty());
    CHECK(canvas.callsAt({500, 60}).size() == 1);
    CHECK(canvas.callsInside({175, 50, 150, 150}).size() == 1);
}

TEST_CASE("A picture given by name alone fills its box, and one given again "
          "takes its new size")
{
    RecordingCanvas canvas({"enemies/pale_crawler"});
    canvas.drawPicture("enemies/pale_crawler", {100, 50, 300, 150});
    REQUIRE(canvas.calls().size() == 1);
    CHECK_FALSE(canvas.calls()[0].missing);
    CHECK(canvas.calls()[0].drawn == Box{100, 50, 300, 150});

    canvas.addPicture("enemies/pale_crawler", 1024, 1024);
    canvas.addPicture("enemies/pale_crawler", 2048, 1024);
    canvas.drawPicture("enemies/pale_crawler", {100, 50, 300, 300});
    REQUIRE(canvas.calls().size() == 2);
    CHECK(canvas.calls()[1].drawn == Box{100, 200, 300, 150});
}

TEST_CASE("Every picture in the list keeps its shape in any box")
{
    RecordingCanvas canvas;
    giveEveryPicture(canvas);
    for (const screen::Picture& picture : screen::PICTURES)
    {
        CAPTURE(picture.name);
        for (const Box& box : BOXES)
        {
            canvas.clear();
            canvas.drawPicture(std::string(picture.name), box);
            REQUIRE(canvas.calls().size() == 1);
            const Call& call = canvas.calls()[0];
            CHECK_FALSE(call.missing);
            CHECK(call.box == box);
            checkFitted(picture.width, picture.height, box, call.drawn);
        }
    }

    // A card's picture fills a box of its shape, as the cards are drawn,
    // and a cave and the title the whole screen
    canvas.clear();
    canvas.drawPicture("cards/brace", {200, 400, 144, 108});
    canvas.drawPicture("caves/upper", SCREEN);
    canvas.drawPicture(std::string(screen::TITLE_PICTURE), SCREEN);
    for (const Call& call : canvas.calls())
    {
        CAPTURE(call);
        CHECK(call.drawn == call.box);
    }
}
