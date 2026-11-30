// Our own tests of the card table's lamp and the Dark, from the look
// survey's Job 4, drawn on the recording canvas: the lamp as one plate,
// with its flame, its pips grouped where the bands change, its Light and
// the bands' words; the caver and the creatures darkening with the Light;
// and the shade at the scene's top and bottom
#include <algorithm>   // std::sort, for the pips from left to right
#include <cstddef>     // std::size_t, for places among the pips
#include <string>      // std::string, for texts and ids
#include <vector>      // std::vector, for decks, calls and pips
#include "doctest/doctest.h"
#include "rules/Fight.h"
#include "rules/View.h"
#include "screen/Palette.h"
#include "screen/Pictures.h"
#include "screen/table/CardTable.h"
#include "screen/table/TableLamp.h"
#include "screen/table/TableLayout.h"
#include "screen/table/Timings.h"
#include "words/Words.h"
#include "../../contracts/PictureFiles.h"
#include "../../contracts/RecordingCanvas.h"
#include "../../contracts/TestHelpers.h"

using namespace screen::draw;
using screen::table::CardTable;
namespace table = screen::table;

namespace
{

// A time for the tests to start at
constexpr table::Ms START = 1000;

// A hand of Pick Swings and Braces
const std::vector<std::string> SWINGS = {"pick_swing", "pick_swing",
                                         "brace", "brace", "brace"};

// Where the bar along the top ends, which drawBar() fills
constexpr int BAR_FOOT = 52;

// A fight against these enemies, at this Light
rules::Fight fightAt(int light, const std::vector<std::string>& enemies =
                                    {"pale_crawler"})
{
    rules::FightSetup setup = setupWith(SWINGS, enemies);
    setup.light = light;
    return rules::Fight(realData().catalog, setup);
}

// The table drawn at this time, on a recording canvas, with every picture
// if it's given them
RecordingCanvas drawn(CardTable& on, const rules::Fight& fight,
                      table::Ms now = START, bool pictures = false)
{
    RecordingCanvas canvas;
    if (pictures)
    {
        giveEveryPicture(canvas);
    }
    on.draw(canvas, fight, "", now);
    return canvas;
}

// How bright a color is: its red, green and blue added together
int brightness(Color color)
{
    return color.r + color.g + color.b;
}

// The one text drawn that starts "Light ", which is the lamp's
Call lampWords(const RecordingCanvas& canvas)
{
    std::vector<Call> found;
    for (const Call& call : canvas.callsOf(CallKind::Text))
    {
        if (call.text.rfind("Light ", 0) == 0)
        {
            found.push_back(call);
        }
    }
    REQUIRE(found.size() == 1);
    return found[0];
}

// The lamp's pips, from left to right: the rounded boxes in the lamp's box
// to the right of its words
std::vector<Call> pipsOf(const RecordingCanvas& canvas)
{
    const Call words = lampWords(canvas);
    std::vector<Call> pips;
    for (const Call& call : canvas.callsOf(CallKind::RoundedBox))
    {
        const Box& box = call.box;
        if (box != table::LIGHT_AREA &&
            box.x >= words.box.x + words.box.width &&
            table::LIGHT_AREA.contains({box.x, box.y}) &&
            table::LIGHT_AREA.contains(
                {box.x + box.width - 1, box.y + box.height - 1}))
        {
            pips.push_back(call);
        }
    }
    std::sort(pips.begin(), pips.end(), [](const Call& a, const Call& b)
              { return a.box.x < b.box.x; });
    return pips;
}

// Whether a pip is lit: filled in a bright color, as an unlit one isn't
bool lit(const Call& pip)
{
    return brightness(pip.color) > 300;
}

// How many of the pips are lit
int litPips(const RecordingCanvas& canvas)
{
    int count = 0;
    for (const Call& pip : pipsOf(canvas))
    {
        count += lit(pip) ? 1 : 0;
    }
    return count;
}

// The middle across of a box
int middleX(const Box& box)
{
    return box.x + box.width / 2;
}

// The shade at the scene's top and bottom: the boxes filled across the
// whole screen in see-through black
std::vector<Call> shadeOf(const RecordingCanvas& canvas)
{
    std::vector<Call> shade;
    for (const Call& call : canvas.callsOf(CallKind::FillBox))
    {
        const Color color = call.color;
        if (call.box.x == 0 && call.box.width == SCREEN_WIDTH &&
            color.r == 0 && color.g == 0 && color.b == 0 && color.a > 0 &&
            color.a < 255)
        {
            shade.push_back(call);
        }
    }
    return shade;
}

// When the first LightChanged after these many events has its beat, if
// the table starts playing them out at START
table::Ms lightBeat(const rules::Fight& fight, std::size_t from)
{
    table::Ms at = START;
    const std::vector<rules::Event>& events = fight.events();
    for (std::size_t place = from; place < events.size(); ++place)
    {
        if (events[place].kind == rules::EventKind::LightChanged)
        {
            return at;
        }
        at += table::timingOf(events[place].kind).gap;
    }
    FAIL("no LightChanged");
    return at;
}

}

TEST_CASE("From the look survey's Job 4, the lamp is one plate: a lamp, ten "
          "pips grouped where the bands change, and its Light over the "
          "bands' words")
{
    CardTable on(realData().catalog);
    const RecordingCanvas canvas = drawn(on, fightAt(6));

    // One plate, the lamp's box, drawn under all of it
    const Call words = lampWords(canvas);
    CHECK(words.text == "Light 6");
    bool plate = false;
    for (const Call& call : canvas.callsOf(CallKind::RoundedBox))
    {
        plate = plate || (call.box == table::LIGHT_AREA &&
                          call.place < words.place);
    }
    CHECK(plate);

    // Ten pips in a row, the gap where the Bright begins the widest, the
    // first six lit, the Dim's a darker gold than the Bright's
    const std::vector<Call> pips = pipsOf(canvas);
    REQUIRE(pips.size() == 10);
    const std::size_t dim = rules::BRIGHT_LIGHT - 1;
    const auto gapBefore = [&pips](std::size_t place)
    {
        const Box& before = pips[place - 1].box;
        return pips[place].box.x - before.x - before.width;
    };
    for (std::size_t place = 0; place < pips.size(); ++place)
    {
        CAPTURE(place);
        CHECK(pips[place].box.y == pips[0].box.y);
        CHECK(pips[place].box.width == pips[0].box.width);
        CHECK(pips[place].box.height == pips[0].box.height);
        CHECK(lit(pips[place]) == (place < 6));
        if (place > 0 && place != dim)
        {
            CHECK(gapBefore(place) > 0);
            CHECK(gapBefore(dim) > gapBefore(place));
        }
    }
    CHECK(brightness(pips[0].color) < brightness(pips[dim].color));
    CHECK(pips[0].color == pips[dim - 1].color);
    CHECK(pips[dim].color == pips[5].color);

    // Each band's words once, in the plate, under its own pips, the Dark's
    // before them all, under the Light's words
    const int pipsMiddle = pips[0].box.y + pips[0].box.height / 2;
    for (const rules::Visibility band :
         {rules::Visibility::Dark, rules::Visibility::Dim,
          rules::Visibility::Bright})
    {
        const std::string label = words::bandLabel(band);
        CAPTURE(label);
        const std::vector<Call> drawn = canvas.callsWithText(label);
        REQUIRE(drawn.size() == 1);
        const Box& box = drawn[0].box;
        CHECK(table::LIGHT_AREA.contains({box.x, box.y}));
        CHECK(box.y + box.height / 2 > pipsMiddle);
        const int x = middleX(box);
        if (band == rules::Visibility::Dark)
        {
            CHECK(x < pips[0].box.x);
            CHECK(box.x == words.box.x);
        }
        else if (band == rules::Visibility::Dim)
        {
            CHECK(x > pips[0].box.x);
            CHECK(x < pips[dim - 1].box.x + pips[dim - 1].box.width);
        }
        else
        {
            CHECK(x > pips[dim].box.x);
            CHECK(x < pips[9].box.x + pips[9].box.width);
        }
    }
}

TEST_CASE("The lamp's flame brightens with the Light, glowing more, and "
          "goes out in the Dark")
{
    // Brighter at each higher Light
    for (int light = 1; light <= rules::MAX_LIGHT; ++light)
    {
        CAPTURE(light);
        CHECK(brightness(table::flameColor(light)) >
              brightness(table::flameColor(light - 1)));
    }
    CHECK(table::flameColor(-1) == table::flameColor(0));
    CHECK(table::flameColor(11) == table::flameColor(10));

    // and drawn so, in the lamp's box, before its words, glowing more at
    // each higher Light, and not at all at 0
    int glowBefore = 0;
    for (int light = 0; light <= rules::MAX_LIGHT; ++light)
    {
        CAPTURE(light);
        CardTable on(realData().catalog);
        const RecordingCanvas canvas = drawn(on, fightAt(light));
        const Call words = lampWords(canvas);
        bool flame = false;
        for (const Call& call : canvas.callsOf(CallKind::RoundedBox))
        {
            flame = flame || (call.color == table::flameColor(light) &&
                              table::LIGHT_AREA.contains(
                                  {call.box.x, call.box.y}) &&
                              call.box.x < words.box.x);
        }
        CHECK(flame);
        int glow = 0;
        for (const Call& call : canvas.callsOf(CallKind::Glow))
        {
            if (table::LIGHT_AREA.contains(call.middle) &&
                call.middle.x < words.box.x)
            {
                glow = call.radius * call.color.a;
            }
        }
        CHECK((light == 0 ? glow == 0 : glow > glowBefore));
        glowBefore = glow;
    }
}

TEST_CASE("The lamp's flame and pips flicker as the Light changes, as the "
          "lamplight does, while its words say the Light shown")
{
    const rules::Catalog& catalog = realData().catalog;
    rules::Fight fight = fightAt(6);
    CardTable on(catalog);
    on.update(fight, 0);
    const std::size_t before = fight.events().size();
    choose(fight, rules::Choice::endTurn());
    on.update(fight, START);
    const table::Ms change = lightBeat(fight, before);

    // Whether the lamp's flame is drawn as it is at this Light
    const auto flameAt = [](const RecordingCanvas& canvas, int light)
    {
        bool flame = false;
        for (const Call& call : canvas.callsOf(CallKind::RoundedBox))
        {
            flame = flame || call.color == table::flameColor(light);
        }
        return flame;
    };
    RecordingCanvas canvas = drawn(on, fight, change);
    CHECK(lampWords(canvas).text == "Light 5");
    CHECK(litPips(canvas) == 5);
    CHECK(flameAt(canvas, 5));

    // a flicker back to the old Light: the pips and flame, but not the words
    canvas = drawn(on, fight, change + table::FLICKER);
    CHECK(lampWords(canvas).text == "Light 5");
    CHECK(litPips(canvas) == 6);
    CHECK(flameAt(canvas, 6));
    CHECK_FALSE(flameAt(canvas, 5));
}

TEST_CASE("The caver and every creature darken with the Light, to a "
          "silhouette in the Dark")
{
    // Gray, never lighter at a lower Light, white at the most, gently
    // darker in the Bright, a step darker where the Dim begins, and nearly
    // black in the Dark
    for (int light = 0; light <= rules::MAX_LIGHT; ++light)
    {
        CAPTURE(light);
        const Color tint = table::figureTint(light);
        CHECK(tint.r == tint.g);
        CHECK(tint.g == tint.b);
        CHECK(tint.a == 255);
        if (light > 0)
        {
            CHECK(tint.r > table::figureTint(light - 1).r);
        }
    }
    const auto shade = [](int light) { return table::figureTint(light).r; };
    CHECK(table::figureTint(rules::MAX_LIGHT) == Color{255, 255, 255, 255});
    CHECK(shade(rules::BRIGHT_LIGHT) >= 200);
    CHECK(shade(rules::BRIGHT_LIGHT) - shade(rules::BRIGHT_LIGHT - 1) >= 50);
    CHECK(shade(1) - shade(0) >= 50);
    CHECK(shade(0) <= 48);
    CHECK(table::figureTint(-3) == table::figureTint(0));
    CHECK(table::figureTint(14) == table::figureTint(10));

    // and each figure is drawn in it, but not the cave, which the
    // lamplight darkens
    for (const int light : {10, 6, 2, 0})
    {
        CAPTURE(light);
        CardTable on(realData().catalog);
        const RecordingCanvas canvas =
            drawn(on, fightAt(light, {"drip_bat", "pale_crawler"}), START,
                  true);
        const Color tint = table::figureTint(light);
        for (const std::string& name :
             {std::string(screen::CAVER_PICTURE),
              screen::enemyPicture("drip_bat"),
              screen::enemyPicture("pale_crawler")})
        {
            CAPTURE(name);
            const std::vector<Call> drawnAs = canvas.callsOfPicture(name);
            REQUIRE(drawnAs.size() == 1);
            CHECK(drawnAs[0].tint == tint);
        }
        for (const Call& call : canvas.callsOf(CallKind::Picture))
        {
            if (call.text.rfind("caves/", 0) == 0)
            {
                CHECK(call.tint == Color{255, 255, 255, 255});
            }
        }
    }
}

TEST_CASE("The figures flicker with the lamplight as the Light changes")
{
    rules::Fight fight = fightAt(6);
    CardTable on(realData().catalog);
    on.update(fight, 0);
    const std::size_t before = fight.events().size();
    choose(fight, rules::Choice::endTurn());
    on.update(fight, START);
    const table::Ms change = lightBeat(fight, before);
    for (const table::Ms now : {change, change + table::FLICKER})
    {
        const RecordingCanvas canvas = drawn(on, fight, now, true);
        const std::vector<Call> lights = canvas.callsOf(CallKind::Light);
        REQUIRE(lights.size() == 1);
        const std::vector<Call> caver =
            canvas.callsOfPicture(std::string(screen::CAVER_PICTURE));
        REQUIRE(caver.size() == 1);
        CHECK(caver[0].tint == table::figureTint(lights[0].light));
    }
}

TEST_CASE("The scene's top and bottom are shaded, over the figures and "
          "under every word but the bar's, the same at every Light")
{
    std::vector<Call> first;
    for (const int light : {10, 6, 0})
    {
        CAPTURE(light);
        CardTable on(realData().catalog);
        const RecordingCanvas canvas = drawn(on, fightAt(light), START, true);
        const std::vector<Call> shade = shadeOf(canvas);
        REQUIRE_FALSE(shade.empty());
        const std::vector<Call> lights = canvas.callsOf(CallKind::Light);
        REQUIRE(lights.size() == 1);

        // Under the bar at the top, darker toward it, and from the floor to
        // the bottom edge, darker toward it, and none over the creatures
        int topAlpha = 256;
        int bottomAlpha = 0;
        bool underBar = false;
        bool toEdge = false;
        for (const Call& call : shade)
        {
            CAPTURE(call.box);
            const Box& box = call.box;
            CHECK(call.place > lights[0].place);
            CHECK(box.y >= BAR_FOOT);
            const bool top = box.y + box.height <= 160;
            CHECK((top || box.y >= table::FLOOR));
            if (top)
            {
                CHECK(call.color.a <= topAlpha);
                topAlpha = call.color.a;
                underBar = underBar || box.y == BAR_FOOT;
            }
            else
            {
                CHECK(call.color.a >= bottomAlpha);
                bottomAlpha = call.color.a;
                toEdge = toEdge || box.y + box.height == SCREEN_HEIGHT;
            }
        }
        CHECK(underBar);
        CHECK(toEdge);
        CHECK(bottomAlpha >= 150);

        // Every word below the bar is written over it
        for (const CallKind kind : {CallKind::Text, CallKind::Spans})
        {
            for (const Call& call : canvas.callsOf(kind))
            {
                if (call.box.y >= BAR_FOOT)
                {
                    CAPTURE(call.text);
                    CHECK(call.place > shade.back().place);
                }
            }
        }

        // and it's the same at every Light
        std::vector<Call> boxes = shade;
        for (Call& call : boxes)
        {
            call.place = 0;
        }
        if (first.empty())
        {
            first = boxes;
        }
        CHECK(boxes == first);
    }
}
