// The real canvas's drawing, checked in its own harness: it draws on a
// surface with SDL's software renderer, with no window, and each test reads
// back what was drawn, unit by unit, as Canvas.h says each call draws
#include <cstddef>   // std::size_t, for places among the points
#include <iterator>  // std::size, for how many points there are
#include <string>    // std::string, for the pictures' folder
#include <vector>    // std::vector, for the lines text wraps into
#include "doctest/doctest.h"
#include "CanvasHelpers.h"
#include "../contracts/RecordingCanvas.h"

using namespace screen::draw;

// The colors these tests draw in
constexpr Color BLACK = {0, 0, 0};
constexpr Color WHITE = {255, 255, 255};
constexpr Color RED = {220, 40, 30};
constexpr Color GREEN = {30, 200, 40};

TEST_CASE("The real canvas fills a box, and nothing outside it")
{
    TestScreen screen;
    screen.canvas().fillBox({100, 50, 30, 20}, RED);
    CHECK(screen.allAre({100, 50, 30, 20}, RED));

    // A box's far edges are the next box's
    CHECK(screen.allAre({130, 50, 1, 20}, BLACK));
    CHECK(screen.allAre({100, 70, 30, 1}, BLACK));
    CHECK(screen.allAre({99, 50, 1, 20}, BLACK));
    CHECK(screen.allAre({100, 49, 30, 1}, BLACK));

    // and a box with no width or height covers nothing
    screen.canvas().fillBox({300, 300, 0, 20}, RED);
    screen.canvas().fillBox({300, 300, 20, -5}, RED);
    CHECK(screen.allAre({290, 290, 40, 40}, BLACK));
}

TEST_CASE("The real canvas blends a color that doesn't cover all of what's "
          "under it")
{
    TestScreen screen;
    screen.clear(WHITE);
    screen.canvas().fillBox({0, 0, 10, 10}, Color{0, 0, 0, 128});
    const Color blended = screen.pixel(5, 5);
    CHECK(blended.r >= 126);
    CHECK(blended.r <= 128);
    CHECK(screen.pixel(10, 5) == WHITE);
}

TEST_CASE("The real canvas outlines a box inside it")
{
    TestScreen screen;
    screen.canvas().outlineBox({200, 100, 40, 30}, WHITE, 3);
    CHECK(screen.allAre({200, 100, 40, 3}, WHITE));
    CHECK(screen.allAre({200, 127, 40, 3}, WHITE));
    CHECK(screen.allAre({200, 103, 3, 24}, WHITE));
    CHECK(screen.allAre({237, 103, 3, 24}, WHITE));
    CHECK(screen.allAre({203, 103, 34, 24}, BLACK));

    // Nothing is drawn outside it
    CHECK(screen.allAre({199, 99, 42, 1}, BLACK));
    CHECK(screen.allAre({199, 130, 42, 1}, BLACK));
    CHECK(screen.allAre({199, 100, 1, 30}, BLACK));
    CHECK(screen.allAre({240, 100, 1, 30}, BLACK));

    // Edges too thick to leave a middle fill the box, and none draw nothing
    screen.canvas().outlineBox({400, 400, 10, 10}, RED, 5);
    CHECK(screen.allAre({400, 400, 10, 10}, RED));
    screen.canvas().outlineBox({500, 500, 10, 10}, RED, 0);
    screen.canvas().outlineBox({500, 500, 10, 10}, RED, -2);
    CHECK(screen.allAre({500, 500, 10, 10}, BLACK));
}

TEST_CASE("The real canvas outlines a see-through box without drawing a "
          "corner twice")
{
    TestScreen screen;
    screen.clear(WHITE);
    screen.canvas().outlineBox({100, 100, 20, 20}, Color{0, 0, 0, 128}, 2);
    CHECK(screen.pixel(100, 100) == screen.pixel(110, 100));
    CHECK(screen.pixel(119, 119) == screen.pixel(100, 110));
}

TEST_CASE("The real canvas draws lines across, down and slanting")
{
    TestScreen screen;
    SdlCanvas& canvas = screen.canvas();

    // Across, from its first end up to its last, one unit thick
    canvas.drawLine({0, 60}, {100, 60}, WHITE, 1);
    CHECK(screen.allAre({0, 60, 100, 1}, WHITE));
    CHECK(screen.pixel(100, 60) == BLACK);
    CHECK(screen.allAre({0, 59, 101, 1}, BLACK));
    CHECK(screen.allAre({0, 61, 101, 1}, BLACK));

    // Thicker, with the points along its middle, either way round
    canvas.drawLine({200, 160}, {100, 160}, WHITE, 3);
    CHECK(screen.allAre({100, 159, 100, 3}, WHITE));
    CHECK(screen.allAre({100, 158, 100, 1}, BLACK));
    CHECK(screen.allAre({100, 162, 100, 1}, BLACK));

    // Down
    canvas.drawLine({300, 10}, {300, 50}, WHITE, 2);
    CHECK(screen.allAre({299, 10, 2, 40}, WHITE));
    CHECK(screen.allAre({298, 10, 1, 40}, BLACK));
    CHECK(screen.allAre({301, 10, 1, 40}, BLACK));

    // Slanting, through the units between its ends
    canvas.drawLine({500, 500}, {600, 600}, WHITE, 4);
    CHECK(screen.pixel(550, 550) == WHITE);
    CHECK(screen.pixel(520, 520) == WHITE);
    CHECK(screen.pixel(550, 520) == BLACK);
    CHECK(screen.pixel(610, 610) == BLACK);

    // and a line with no thickness, or no length, draws nothing
    canvas.drawLine({700, 100}, {800, 100}, WHITE, 0);
    canvas.drawLine({700, 200}, {800, 300}, WHITE, -1);
    canvas.drawLine({750, 400}, {750, 400}, WHITE, 5);
    CHECK(screen.allAre({690, 90, 120, 320}, BLACK));
}

TEST_CASE("The real canvas draws a line of text in its box, down the middle")
{
    // "Pick Swing" is 10 characters, 120 units at Small, and a Small line is
    // as tall as lineHeight() says, in the middle of the box
    for (const Align align : {Align::Left, Align::Center, Align::Right})
    {
        TestScreen screen;
        SdlCanvas& canvas = screen.canvas();
        const Box box = {100, 100, 400, 100};
        canvas.drawText("Pick Swing", box, TextSize::Small, align, WHITE,
                        Weight::Light);
        const int width =
            canvas.lineWidth("Pick Swing", TextSize::Small, Weight::Light);
        const int height = canvas.lineHeight(TextSize::Small);
        int left = box.x;
        if (align == Align::Center)
        {
            left = box.x + (box.width - width) / 2;
        }
        else if (align == Align::Right)
        {
            left = box.x + box.width - width;
        }
        const Box line = {left, box.y + (box.height - height) / 2, width,
                          height};

        // Its letters are all inside its line, and fill most of it
        const Box drawn = screen.drawnIn(SCREEN, BLACK);
        CAPTURE(drawn);
        CHECK(drawn.width > width * 3 / 4);
        CHECK(drawn.height > height / 3);
        CHECK(drawn.x >= line.x);
        CHECK(drawn.y >= line.y);
        CHECK(drawn.x + drawn.width <= line.x + line.width);
        CHECK(drawn.y + drawn.height <= line.y + line.height);
    }
}

TEST_CASE("The real canvas draws each span after the one before it, in its "
          "own color")
{
    TestScreen screen;
    SdlCanvas& canvas = screen.canvas();
    canvas.drawSpans({{"AAAA", RED}, {"BBBB", GREEN, Weight::SemiBold}},
                     {100, 300, 400, 40}, TextSize::Small, Align::Left);

    // Each span is 4 characters, 48 units at Small
    const Box first = screen.drawnIn({100, 300, 48, 40}, BLACK);
    const Box second = screen.drawnIn({148, 300, 48, 40}, BLACK);
    REQUIRE(first.width > 0);
    REQUIRE(second.width > 0);
    CHECK(screen.drawnIn({196, 280, 400, 80}, BLACK).width == 0);
    const Color red = screen.pixel(first.x + first.width / 2,
                                   first.y + first.height / 2);
    const Color green = screen.pixel(second.x + 1, second.y + 1);
    CHECK(red.r >= red.g);
    CHECK(green.g >= green.r);
}

TEST_CASE("The real canvas draws a missing picture as a box labeled with its "
          "name")
{
    TestScreen screen;
    const Box box = {100, 100, 256, 160};
    screen.canvas().drawPicture("enemies/pale_crawler", box);

    // The box is filled and outlined, and nothing is drawn outside it
    const Color edge = screen.pixel(box.x, box.y);
    const Color face = screen.pixel(box.x + 5, box.y + 5);
    CHECK_FALSE(edge == BLACK);
    CHECK_FALSE(face == BLACK);
    CHECK_FALSE(face == edge);
    CHECK(screen.pixel(box.x + box.width - 1, box.y + box.height - 1) ==
          edge);
    CHECK(screen.drawnIn({0, 0, 1280, 100}, BLACK).width == 0);
    CHECK(screen.drawnIn({0, 260, 1280, 460}, BLACK).width == 0);
    CHECK(screen.drawnIn({0, 100, 100, 160}, BLACK).width == 0);
    CHECK(screen.drawnIn({356, 100, 924, 160}, BLACK).width == 0);

    // and its label is in its middle, with room to spare at either side
    const Box label = screen.drawnIn({box.x + 1, box.y + 1, box.width - 2,
                                      box.height - 2},
                                     face);
    CAPTURE(label);
    CHECK(label.width > 100);
    CHECK(label.x > box.x + 20);
    CHECK(label.x + label.width < box.x + box.width - 20);
    CHECK(label.y > box.y + 60);
    CHECK(label.y + label.height < box.y + 100);
}

TEST_CASE("The real canvas draws a picture from its PNG file, filling its "
          "box")
{
    // A picture of nothing but green, saved where a canvas finds it. From
    // Chapter 21, a picture is drawn at its own shape, so this one is the
    // shape of the box it fills, 2 by 1
    const std::string folder = std::string(WORK_DIR) + "/pictures";
    REQUIRE(madeFolder(folder + "/test"));
    SDL_Surface* art = SDL_CreateSurface(16, 8, SDL_PIXELFORMAT_RGBA32);
    REQUIRE(art != nullptr);
    SDL_FillSurfaceRect(art, nullptr,
                        SDL_MapSurfaceRGBA(art, GREEN.r, GREEN.g, GREEN.b,
                                           255));
    REQUIRE(SDL_SavePNG(art, (folder + "/test/green.png").c_str()));
    SDL_DestroySurface(art);

    TestScreen screen(folder);
    screen.canvas().drawPicture("test/green", {300, 300, 64, 32});
    CHECK(screen.allAre({300, 300, 64, 32}, GREEN));
    CHECK(screen.drawnIn({0, 0, 1280, 300}, BLACK).width == 0);
    CHECK(screen.drawnIn({364, 300, 916, 32}, BLACK).width == 0);

    // and a name is matched whole, so this one is missing
    screen.canvas().drawPicture("test/green.png", {500, 300, 64, 32});
    CHECK_FALSE(screen.pixel(520, 310) == GREEN);
}

TEST_CASE("From Chapter 21, the real canvas draws a picture at its own "
          "shape, fitted inside its box, as the recording canvas does")
{
    // A square of green, saved where a canvas finds it
    const std::string folder = std::string(WORK_DIR) + "/pictures";
    REQUIRE(madeFolder(folder + "/test"));
    SDL_Surface* art = SDL_CreateSurface(16, 16, SDL_PIXELFORMAT_RGBA32);
    REQUIRE(art != nullptr);
    SDL_FillSurfaceRect(art, nullptr,
                        SDL_MapSurfaceRGBA(art, GREEN.r, GREEN.g, GREEN.b,
                                           255));
    REQUIRE(SDL_SavePNG(art, (folder + "/test/square.png").c_str()));
    SDL_DestroySurface(art);

    // In a wide box and a tall one, and in a box whose odd unit goes right,
    // it covers just what fittedBox() says, as the recording canvas records
    for (const Box& box : {Box{100, 50, 300, 150}, Box{500, 50, 150, 300},
                           Box{800, 400, 101, 40}})
    {
        CAPTURE(box);
        TestScreen screen(folder);
        screen.canvas().drawPicture("test/square", box);
        RecordingCanvas recording;
        recording.addPicture("test/square", 16, 16);
        recording.drawPicture("test/square", box);
        const Box fitted = fittedBox(16, 16, box);
        REQUIRE(recording.calls().size() == 1);
        CHECK(recording.calls()[0].drawn == fitted);
        CHECK(screen.allAre(fitted, GREEN));
        CHECK(screen.drawnIn(SCREEN, BLACK) == fitted);
    }

    // A real painting, an enemy cut out of its background, stands on its
    // box's floor, in the middle across, and nothing of it is outside that
    TestScreen screen(PICTURES_DIR);
    const Box box = {100, 100, 400, 200};
    screen.canvas().drawPicture("enemies/pale_crawler", box);
    const Box drawn = screen.drawnIn(SCREEN, BLACK);
    const Box fitted = fittedBox(1024, 1024, box);
    CAPTURE(drawn);
    CHECK(drawn.width > 0);
    CHECK(drawn.x >= fitted.x);
    CHECK(drawn.x + drawn.width <= fitted.x + fitted.width);
    CHECK(drawn.y >= fitted.y);
    CHECK(drawn.y + drawn.height == fitted.y + fitted.height);
}

TEST_CASE("The lamplight leaves the screen as it was at 10, and darkens it "
          "more at each lower Light, most at the edges")
{
    constexpr Point points[] = {{640, 360}, {320, 180}, {960, 540},
                                {640, 2},   {2, 360},   {1277, 360},
                                {2, 2},     {1277, 717}};
    int before[std::size(points)] = {};
    for (int light = 10; light >= -1; --light)
    {
        TestScreen screen;
        screen.clear(WHITE);
        screen.canvas().lightScreen(light);
        for (std::size_t place = 0; place < std::size(points); ++place)
        {
            const int now = brightness(
                screen.pixel(points[place].x, points[place].y));
            CAPTURE(light);
            CAPTURE(points[place]);
            if (light == 10)
            {
                CHECK(now == brightness(WHITE));
            }
            else
            {
                CHECK(now <= before[place]);
            }
            before[place] = now;
        }

        // In the Dark, the middle still shows, dimly, and the corners
        // hardly
        if (light <= 0)
        {
            CHECK(before[0] > brightness(WHITE) / 5);
            CHECK(before[6] < brightness(WHITE) / 8);
            CHECK(before[7] < brightness(WHITE) / 8);
        }
    }
}

TEST_CASE("From the look survey's Job 4, the Dim and the Dark read at a "
          "glance: the lamplight darkens the screen a step where each begins")
{
    // How bright white is left at the middle, and three quarters of the
    // way out to the right edge, where the enemies stand, at each Light
    int middle[11] = {};
    int out[11] = {};
    for (int light = 0; light <= 10; ++light)
    {
        TestScreen screen;
        screen.clear(WHITE);
        screen.canvas().lightScreen(light);
        middle[light] = brightness(screen.pixel(640, 360));
        out[light] = brightness(screen.pixel(1120, 360));
    }
    const int white = brightness(WHITE);

    // The Bright keeps the middle bright, darkening gently as it falls
    CHECK(middle[6] >= white * 8 / 10);
    CHECK(middle[4] >= white * 3 / 4);
    CHECK(middle[5] - middle[4] <= white / 20);

    // Where the Dim begins, the whole screen is a step darker, more than
    // any step in the Bright
    CAPTURE(middle[4]);
    CAPTURE(middle[3]);
    CHECK(middle[4] - middle[3] >= white / 10);
    CHECK(middle[4] - middle[3] >= 2 * (middle[5] - middle[4]));
    CHECK(out[4] - out[3] >= white / 10);

    // In the Dim, the middle is near the first build's, with about 40% of
    // its light left at 2
    CAPTURE(middle[2]);
    CHECK(middle[2] >= white * 35 / 100);
    CHECK(middle[2] <= white * 45 / 100);

    // and the Dark is darker again, with a quarter to under a third left in
    // the middle, which still shows, and less at the enemies' place
    CAPTURE(middle[1]);
    CAPTURE(middle[0]);
    CAPTURE(out[0]);
    CHECK(middle[1] - middle[0] >= white / 40);
    CHECK(middle[0] >= white / 4);
    CHECK(middle[0] <= white * 3 / 10);
    CHECK(out[0] <= white * 3 / 10);
}

TEST_CASE("The lamplight lights what was drawn before it, and not what's "
          "drawn after")
{
    TestScreen screen;
    screen.clear(WHITE);
    screen.canvas().lightScreen(0);
    screen.canvas().fillBox({0, 0, 40, 40}, WHITE);
    CHECK(screen.allAre({0, 0, 40, 40}, WHITE));
    CHECK(brightness(screen.pixel(60, 60)) < brightness(WHITE) / 4);

    // and Lights beyond either end light the screen as the ends do
    TestScreen below;
    below.clear(WHITE);
    below.canvas().lightScreen(-5);
    TestScreen dark;
    dark.clear(WHITE);
    dark.canvas().lightScreen(0);
    TestScreen above;
    above.clear(WHITE);
    above.canvas().lightScreen(15);
    for (const Point point : {Point{640, 360}, Point{100, 600}})
    {
        CHECK(below.pixel(point.x, point.y) == dark.pixel(point.x, point.y));
        CHECK(above.pixel(point.x, point.y) == WHITE);
    }
}

TEST_CASE("The real canvas draws nothing, and measures still, before it has "
          "a renderer")
{
    SdlCanvas canvas(openFonts(), "");
    canvas.startFrame();
    canvas.fillBox({0, 0, 100, 100}, RED);
    canvas.outlineBox({0, 0, 100, 100}, RED, 2);
    canvas.drawLine({0, 0}, {10, 10}, RED, 2);
    canvas.drawText("Pick Swing", {0, 0, 100, 30}, TextSize::Small,
                    Align::Left, RED, Weight::Light);
    canvas.drawPicture("enemies/pale_crawler", {0, 0, 100, 100});
    canvas.lightScreen(3);
    CHECK(canvas.lineWidth("Pick Swing", TextSize::Small, Weight::Light) ==
          120);
    CHECK(canvas.wrapText("Deal 5 damage", 84, TextSize::Small,
                          Weight::Light) ==
          std::vector<std::string>{"Deal 5", "damage"});
}
