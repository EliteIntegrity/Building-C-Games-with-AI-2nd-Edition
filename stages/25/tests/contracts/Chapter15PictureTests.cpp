// Chapter 15's tests of the recording canvas's pictures and its lamplight:
// a picture it has no file for, as none has before the art arrives, is
// drawn as a box labeled with its name, as docs/ARCHITECTURE.md says, and
// the screen is lit by the Light it's given
#include <string>    // std::string, for pictures' names
#include <vector>    // std::vector, for calls
#include "doctest/doctest.h"
#include "RecordingCanvas.h"

using namespace screen::draw;

// The colors these tests draw in
constexpr Color PANEL = {36, 38, 50};
constexpr Color TEXT = {230, 220, 200};

TEST_CASE("A missing picture is drawn as a box labeled with its name")
{
    // A canvas given no pictures has none, as before the art arrives
    RecordingCanvas canvas;
    const Box box = {700, 88, 256, 160};
    canvas.drawPicture("enemies/pale_crawler", box);

    const std::vector<Call> pictures =
        canvas.callsOfPicture("enemies/pale_crawler");
    REQUIRE(pictures.size() == 1);
    CHECK(pictures[0].kind == CallKind::Picture);
    CHECK(pictures[0].missing);
    CHECK(pictures[0].box == box);

    // Its label is its whole name, just as it was given
    CHECK(pictures[0].text == "enemies/pale_crawler");
}

TEST_CASE("A picture the canvas has is drawn as itself, and only that one")
{
    RecordingCanvas canvas({"enemies/pale_crawler", "cards/pick_swing"});
    canvas.drawPicture("enemies/pale_crawler", {700, 88, 256, 160});
    canvas.drawPicture("enemies/drip_bat", {400, 88, 256, 160});
    canvas.drawPicture("cards/pick_swing", {64, 520, 200, 168});

    const std::vector<Call>& calls = canvas.calls();
    REQUIRE(calls.size() == 3);
    CHECK_FALSE(calls[0].missing);
    CHECK(calls[1].missing);
    CHECK(calls[1].text == "enemies/drip_bat");
    CHECK_FALSE(calls[2].missing);

    // A name is matched whole and exactly, so these are missing too
    canvas.drawPicture("enemies/Pale_Crawler", {});
    canvas.drawPicture("pale_crawler", {});
    canvas.drawPicture("enemies/pale_crawler.png", {});
    for (const Call& call : canvas.callsOf(CallKind::Picture))
    {
        CAPTURE(call.text);
        CHECK(call.missing == (call.text != "enemies/pale_crawler" &&
                               call.text != "cards/pick_swing"));
    }
}

TEST_CASE("Every picture is missing on a canvas given none")
{
    RecordingCanvas canvas;
    for (const std::string name :
         {"enemies/pale_crawler", "cards/pick_swing", "finds/glowstone",
          "backdrops/upper_caves", "frames/card", ""})
    {
        canvas.drawPicture(name, {0, 0, 100, 100});
    }
    const std::vector<Call> pictures = canvas.callsOf(CallKind::Picture);
    REQUIRE(pictures.size() == 6);
    for (const Call& picture : pictures)
    {
        CAPTURE(picture.text);
        CHECK(picture.missing);
    }
}

TEST_CASE("A missing picture is recorded where it was drawn, in its order")
{
    RecordingCanvas canvas;
    canvas.fillBox({0, 0, 1280, 720}, PANEL);
    canvas.drawPicture("backdrops/upper_caves", {0, 0, 1280, 720});
    canvas.drawPicture("enemies/pale_crawler", {960, 88, 256, 160});
    canvas.drawText("Pale Crawler", {960, 256, 256, 30}, TextSize::Medium,
                    Align::Center, TEXT, Weight::SemiBold);

    // A missing picture is drawn where its box is, over what was drawn
    // before it, and under what's drawn after
    const std::vector<Call> under = canvas.callsAt({1000, 100});
    REQUIRE(under.size() == 3);
    CHECK(under[0].kind == CallKind::FillBox);
    CHECK(under[1].text == "backdrops/upper_caves");
    CHECK(under[2].text == "enemies/pale_crawler");
    CHECK(under[2].missing);
    CHECK(canvas.callsAt({1000, 260}).back().kind == CallKind::Text);

    // and the boxes it's drawn as hold no text that the screen drew
    CHECK(linesText(canvas.texts()) == "[Pale Crawler]");
    CHECK(canvas.textsInside({960, 88, 256, 160}).empty());
}

TEST_CASE("The screen is lit by the Light it's given, once a frame")
{
    RecordingCanvas canvas;
    for (int light = 0; light <= 10; ++light)
    {
        canvas.clear();
        canvas.drawPicture("backdrops/upper_caves", {0, 0, 1280, 720});
        canvas.lightScreen(light);
        canvas.drawText("End Turn", {992, 412, 224, 64}, TextSize::Medium,
                        Align::Center, TEXT, Weight::SemiBold);

        const std::vector<Call> lights = canvas.callsOf(CallKind::Light);
        REQUIRE(lights.size() == 1);
        CHECK(lights[0].light == light);
        CHECK(lights[0].place == 1);

        // A Light is lit over the whole screen, so it's at no point, and
        // inside no area
        CHECK(canvas.callsAt({640, 360}).size() == 1);
        CHECK(canvas.callsInside(SCREEN).size() == 2);
    }
}
