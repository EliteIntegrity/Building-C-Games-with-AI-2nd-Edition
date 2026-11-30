// Our own tests of the look survey's seams, where its four jobs' work on
// the card table meets, in what's written and drawn over the scene: Undo's
// reason and the help lines lined up, the draw pile's name clear of its
// back's diamond, the aim line clear of every bubble, the bubbles over the
// darkened figures, and the lost dialog over the cave's life.
#include <algorithm> // std::max, for the last figure drawn
#include <cstddef>   // std::size_t, for places among the calls
#include <string>    // std::string, for texts and ids
#include <vector>    // std::vector, for fights, calls and boxes
#include "doctest/doctest.h"
#include "rules/Fight.h"
#include "screen/table/TableLayout.h"
#include "SeamHelpers.h"
#include "../../contracts/PictureFiles.h"

using namespace seams;

namespace
{

// The bodies of the bubbles drawn: each rounded box that holds a "Next
// move" or "Now" caption, from its top down to its name's row, which its
// tail reaches
std::vector<Box> bubblesIn(const RecordingCanvas& canvas)
{
    std::vector<Box> bubbles;
    for (const char* caption : {"Next move", "Now"})
    {
        for (const Call& said : canvas.callsWithText(caption))
        {
            const Point at = middle(inkOf(canvas, said));
            for (const Call& box : canvas.callsOf(CallKind::RoundedBox))
            {
                if (box.box.contains(at) && box.place < said.place &&
                    box.box.height < 200)
                {
                    bubbles.push_back(box.box);
                }
            }
        }
    }
    return bubbles;
}

}

TEST_CASE("From the look survey's seams, Undo's reason and the first turn's "
          "help lines are centred alike, so they line up")
{
    const rules::Fight fight = fightOf({"pale_crawler"});
    CardTable on(realData().catalog);
    const RecordingCanvas canvas = drawn(on, fight);
    const std::vector<Call> reason =
        canvas.callsWithText(fight.takeBackRefusal().text);
    REQUIRE(reason.size() == 1);
    const int across = middle(inkOf(canvas, reason[0])).x;
    for (const std::string& help : {PLAY_HELP, NEXT_HELP})
    {
        CAPTURE(help);
        const std::vector<Call> line = canvas.callsWithText(help);
        REQUIRE(line.size() == 1);
        CHECK(std::abs(middle(inkOf(canvas, line[0])).x - across) <= 1);
    }
}

TEST_CASE("From the look survey's seams, the draw pile's name is clear of "
          "its card back's diamond")
{
    const rules::Fight fight(realData().catalog,
                             setupWith(mixedDeck(), {"pale_crawler"}));
    REQUIRE_FALSE(fight.view().drawPile.empty());
    CardTable on(realData().catalog);
    const RecordingCanvas canvas = drawn(on, fight);
    int named = 0;
    for (const Call& name : canvas.callsInside(table::DRAW_PILE))
    {
        if (name.kind != CallKind::Text || name.text != "Draw")
        {
            continue;
        }
        ++named;
        const Box ink = inkOf(canvas, name);
        int lines = 0;
        for (const Call& line : canvas.callsInside(table::DRAW_PILE))
        {
            if (line.kind == CallKind::Line)
            {
                ++lines;
                CHECK(line.from.y >= ink.y + ink.height);
                CHECK(line.to.y >= ink.y + ink.height);
            }
        }
        CHECK(lines >= 4);
    }
    CHECK(named == 1);
}

TEST_CASE("From the look survey's seams, the line beside an aimed card's "
          "target covers no enemy's next move or name, nor Undo's reason")
{
    const std::vector<std::vector<std::string>> fights = {
        {"pale_crawler"},
        {"unlit"},
        {"swarm_mother", "drip_bat", "drip_bat"},
        {"unlit", "wick_moth"},
        {"swarm_mother", "drip_bat", "drip_bat", "drip_bat", "drip_bat"}};
    for (const std::vector<std::string>& foes : fights)
    {
        for (const bool practice : {true, false})
        {
            for (std::size_t aimed = 0; aimed < foes.size(); ++aimed)
            {
                CAPTURE(foes.front());
                CAPTURE(foes.size());
                CAPTURE(practice);
                CAPTURE(aimed);
                const rules::Fight fight = fightOf(foes, 6, practice);
                CardTable on(realData().catalog,
                             practice ? "New Fight" : "Continue");
                on.update(fight, START);
                const Point card = middle(table::cardBox(0, 5, false));
                on.press(card, fight, START);
                on.release(card, fight, START);
                const table::EnemyParts parts =
                    table::enemyParts(foes, aimed);
                on.point(middle(parts.figure), fight, START + 10);
                const RecordingCanvas canvas = drawn(on, fight, START + 20);

                // The line, whichever enemy it names
                std::vector<Call> said;
                for (const Call& call : canvas.callsOf(CallKind::Text))
                {
                    if (call.text.rfind("Pick Swing at ", 0) == 0)
                    {
                        said.push_back(call);
                    }
                }
                REQUIRE_FALSE(said.empty());
                const std::vector<Box> bubbles = bubblesIn(canvas);
                CHECK(bubbles.size() == foes.size());
                for (const Call& line : said)
                {
                    const Box ink = inkOf(canvas, line);
                    CAPTURE(ink);
                    CHECK(ink.y >= BAR_FOOT);
                    for (const Box& bubble : bubbles)
                    {
                        CAPTURE(bubble);
                        CHECK_FALSE(overlap(ink, bubble));
                    }
                    for (std::size_t place = 0; place < foes.size();
                         ++place)
                    {
                        CHECK_FALSE(overlap(
                            ink, table::enemyParts(foes, place).name));
                    }
                    for (const Call& reason : canvas.callsWithText(
                             fight.takeBackRefusal().text))
                    {
                        CHECK_FALSE(overlap(ink, inkOf(canvas, reason)));
                    }
                }
            }
        }
    }
}

TEST_CASE("From the look survey's seams, the bubbles are drawn over the "
          "darkened figures, untouched by the lamp, at every Light")
{
    const std::vector<std::string> foes = {"swarm_mother", "drip_bat"};
    std::vector<Color> fills;
    std::vector<Color> captions;
    for (const int light : {6, 2, 0})
    {
        CAPTURE(light);
        const rules::Fight fight = fightOf(foes, light);
        CardTable on(realData().catalog);
        RecordingCanvas canvas;
        giveEveryPicture(canvas);
        on.draw(canvas, fight, "", START);
        const std::vector<Call> lights = canvas.callsOf(CallKind::Light);
        REQUIRE(lights.size() == 1);

        // Every figure is drawn darkened, under the lamplight, and every
        // bubble after it, its fill the same at every Light
        std::size_t lastFigure = 0;
        for (const Call& figure : canvas.callsOf(CallKind::Picture))
        {
            if (figure.text.rfind("enemies/", 0) == 0)
            {
                CHECK(figure.place < lights[0].place);
                lastFigure = std::max(lastFigure, figure.place);
            }
        }
        REQUIRE(lastFigure > 0);
        int bubbles = 0;
        for (const Call& said : canvas.callsWithText("Next move"))
        {
            ++bubbles;
            CHECK(said.place > lights[0].place);
            captions.push_back(said.color);
            const Point at = middle(inkOf(canvas, said));
            for (const Call& box : canvas.callsOf(CallKind::RoundedBox))
            {
                if (box.box.contains(at) && box.place < said.place &&
                    box.box.height < 200)
                {
                    CHECK(box.place > lastFigure);
                    fills.push_back(box.color);
                }
            }
        }
        CHECK(bubbles == 2);
    }
    REQUIRE_FALSE(fills.empty());
    for (const Color& fill : fills)
    {
        CHECK(fill == fills.front());
    }
    for (const Color& caption : captions)
    {
        CHECK(caption == captions.front());
    }
}

TEST_CASE("From the look survey's seams, a lost fight's dialog is over the "
          "cave's life, which goes on dimmed under it, its embers gone")
{
    const rules::Catalog& catalog = realData().catalog;
    rules::FightSetup setup = setupWith(SWINGS_AND_BRACES, {"pale_crawler"});
    setup.light = 10;
    rules::Fight fight(catalog, setup);
    choose(fight, rules::Choice::setHealth(1, rules::NO_TARGET));
    CardTable on(catalog, "New Fight");
    on.update(fight, START);
    choose(fight, rules::Choice::endTurn());
    REQUIRE(fight.view().over);
    REQUIRE_FALSE(fight.view().won);
    on.update(fight, START + 1000);

    // From the loss on, the dust still drifts, under the veil and the
    // dialog, and nothing of the life, nor a spark, is drawn over them
    for (table::Ms now = START + 1000; now <= START + 20000; now += 250)
    {
        const RecordingCanvas canvas = drawn(on, fight, now);
        if (canvas.callsWithText("You lost").empty())
        {
            continue;
        }
        std::size_t veil = 0;
        for (const Call& call : canvas.callsOf(CallKind::FillBox))
        {
            veil = call.box == SCREEN ? call.place : veil;
        }
        REQUIRE(veil > 0);
        for (const Call& glow : canvas.callsOf(CallKind::Glow))
        {
            if (glow.middle.y > BAR_FOOT + 8)
            {
                CAPTURE(now);
                CHECK(glow.place < veil);
            }
        }
    }
    const RecordingCanvas last = drawn(on, fight, START + 20000);
    REQUIRE(last.callsWithText("You lost").size() == 1);
    // and long after, the dust drifts on, and the embers that were rising
    // as the caver fell are gone, with none after them
    int dust = 0;
    for (const Call& glow : last.callsOf(CallKind::Glow))
    {
        dust += glow.middle.y > BAR_FOOT + 8 ? 1 : 0;
        CHECK_FALSE((glow.adds && glow.middle.y > BAR_FOOT + 8));
    }
    CHECK(dust > 0);
}
