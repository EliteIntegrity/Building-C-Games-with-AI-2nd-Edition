// Our own tests of the look survey's seams, where its four jobs' work on
// the card table meets, in the cave's life and the lamp: the cap lamp's
// embers and the caver's sparks adding their light, sparks from the
// caver's tools alone, blows landing on what's painted of a creature, and
// the scene's shade drawn between the lamplight and the words. The rest of
// the seams are in SeamLayoutTests.cpp.
#include <cstddef>   // std::size_t, for places among the calls
#include <cstdlib>   // std::abs, for how near a point is
#include <vector>    // std::vector, for calls and specks
#include "doctest/doctest.h"
#include "rules/Fight.h"
#include "screen/Palette.h"
#include "screen/table/Blows.h"
#include "screen/table/TableAmbience.h"
#include "screen/table/TableDraw.h"
#include "screen/table/Timings.h"
#include "AmbienceHelpers.h"
#include "SeamHelpers.h"

using namespace seams;
using cave::live;

namespace
{

// When the first blow struck by this one, among the fight's events from
// this place on, lands, if the table starts playing them out at this time
table::Ms blowLands(const rules::Fight& fight, std::size_t from,
                    table::Ms start, int by)
{
    table::Ms at = start;
    for (std::size_t place = from; place < fight.events().size(); ++place)
    {
        const rules::Event& event = fight.events()[place];
        if (table::isBlow(event) && event.by == by)
        {
            return at;
        }
        at += table::timingOf(event.kind).gap;
    }
    FAIL("no such blow");
    return at;
}

// The glows drawn after the lamplight, under the bar: the sparks of blows
std::vector<Call> sparksIn(const RecordingCanvas& canvas)
{
    const std::vector<Call> lights = canvas.callsOf(CallKind::Light);
    REQUIRE(lights.size() == 1);
    std::vector<Call> sparks;
    for (const Call& glow : canvas.callsOf(CallKind::Glow))
    {
        if (glow.place > lights[0].place && glow.middle.y > BAR_FOOT + 8)
        {
            sparks.push_back(glow);
        }
    }
    return sparks;
}

}

TEST_CASE("From the look survey's seams, the cap lamp's embers and the "
          "sparks of the caver's tools add their light, and the rest of the "
          "cave's life blends")
{
    // The embers, among the specks, add, as nothing else does
    cave::Fight on({"pale_crawler"}, 10);
    table::Ambience life;
    int embers = 0;
    int others = 0;
    live(life, on, START, START + 6000, 100,
         [&](table::Ms now, const std::vector<table::SpeckNow>& specks)
         {
             RecordingCanvas canvas;
             life.draw(canvas, on.at(now));
             REQUIRE(canvas.calls().size() == specks.size());
             for (std::size_t at = 0; at < specks.size(); ++at)
             {
                 const Call& call = canvas.calls()[at];
                 if (call.kind != CallKind::Glow)
                 {
                     continue;
                 }
                 const bool ember =
                     specks[at].kind == table::SpeckKind::Ember;
                 embers += ember ? 1 : 0;
                 others += ember ? 0 : 1;
                 CHECK(call.adds == ember);
             }
         });
    CHECK(embers > 0);
    CHECK(others > 0);

    // and so does every spark the caver's tools strike
    using table::BlowKind;
    const table::BlowPath path = {{340, 330}, {840, 340}, screen::LIGHT,
                                  true};
    for (const BlowKind kind : {BlowKind::Swing, BlowKind::Hammer,
                                BlowKind::Stab, BlowKind::Blast})
    {
        CAPTURE(static_cast<int>(kind));
        RecordingCanvas canvas;
        table::drawBlowMark(canvas, kind, path, 150);
        const std::vector<Call> sparks = canvas.callsOf(CallKind::Glow);
        REQUIRE(sparks.size() >= 4);
        for (const Call& spark : sparks)
        {
            CHECK(spark.adds);
        }
    }
}

TEST_CASE("From the look survey's seams, sparks fly only from the caver's "
          "tools: an enemy's blow of the same kind strikes none")
{
    using table::BlowKind;
    const table::BlowPath enemy = {{840, 340}, {300, 330}, screen::DAMAGE,
                                   false};
    for (const BlowKind kind : {BlowKind::Swing, BlowKind::Hammer,
                                BlowKind::Stab, BlowKind::Blast})
    {
        CAPTURE(static_cast<int>(kind));
        RecordingCanvas canvas;
        table::drawBlowMark(canvas, kind, enemy, 150);
        CHECK(canvas.callsOf(CallKind::Glow).empty());
    }

    // On the table, the Swarm Mother's sting at the caver strikes none
    rules::Fight fight = fightOf({"swarm_mother"});
    CardTable on(realData().catalog);
    on.update(fight, START);
    const std::size_t before = fight.events().size();
    choose(fight, rules::Choice::endTurn());
    on.update(fight, START + 1000);
    const table::Ms stings =
        blowLands(fight, before, START + 1000, 0);
    CHECK(sparksIn(drawn(on, fight, stings)).empty());
    CHECK(sparksIn(drawn(on, fight, stings + 40)).empty());
}

TEST_CASE("From the look survey's seams, a blow lands on the middle of "
          "what's painted of a creature, so a flat one's lands on its body")
{
    // The caver's Pick Swing at the Pale Crawler, flat on the floor: its
    // sparks start where it lands, the Crawler shaking as it's hit
    rules::Fight fight = fightOf({"pale_crawler"});
    CardTable on(realData().catalog);
    on.update(fight, START);
    const std::size_t before = fight.events().size();
    choose(fight, rules::Choice::play(0, 0));
    on.update(fight, START + 1000);
    const table::Ms lands =
        blowLands(fight, before, START + 1000, rules::HERO);
    const std::vector<Call> sparks = sparksIn(drawn(on, fight, lands));
    REQUIRE_FALSE(sparks.empty());
    const table::EnemyParts crawler =
        table::enemyParts({"pale_crawler"}, 0);
    const Point body = middle(crawler.figure);
    for (const Call& spark : sparks)
    {
        CAPTURE(spark.middle);
        CHECK(crawler.figure.contains(spark.middle));
        CHECK(std::abs(spark.middle.y - body.y) <= 2);
        CHECK(std::abs(spark.middle.x - body.x) <= table::SHAKE_DISTANCE);
    }
}

TEST_CASE("From the look survey's seams, the scene's shade is drawn by the "
          "table between the lamplight and everything on the bar")
{
    const rules::Fight fight = fightOf({"pale_crawler"});
    CardTable on(realData().catalog);
    const RecordingCanvas canvas = drawn(on, fight);
    const std::vector<Call> lights = canvas.callsOf(CallKind::Light);
    REQUIRE(lights.size() == 1);
    std::size_t bar = 0;
    std::vector<Call> shade;
    for (const Call& call : canvas.callsOf(CallKind::FillBox))
    {
        if (call.box == Box{0, 0, SCREEN_WIDTH, BAR_FOOT})
        {
            bar = call.place;
        }
        if (call.box.x == 0 && call.box.width == SCREEN_WIDTH &&
            call.color.r == 0 && call.color.g == 0 && call.color.b == 0 &&
            call.color.a > 0 && call.color.a < 255)
        {
            shade.push_back(call);
        }
    }
    REQUIRE(bar > 0);
    REQUIRE_FALSE(shade.empty());
    CHECK(shade.front().place == lights[0].place + 1);
    CHECK(shade.back().place < bar);
}
