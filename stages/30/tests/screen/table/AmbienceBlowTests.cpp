// Our own tests of what the cave's life throws on the card table, from the
// look survey's Job 5, in screen/table/TableAmbience.h: grit where a blow
// lands, crumbs where a creature dies, the sparks a blow of steel strikes,
// drawn with its mark in BlowShapes.cpp, and how few calls a busy frame
// takes.
#include <algorithm>   // std::max, for the busiest frame
#include <cstddef>     // std::size_t, for sparks and specks
#include <vector>      // std::vector, for specks and calls
#include "doctest/doctest.h"
#include "rules/Fight.h"
#include "screen/table/Blows.h"
#include "screen/table/CardTable.h"
#include "screen/table/TableAmbience.h"
#include "screen/table/TableLayout.h"
#include "AmbienceHelpers.h"
#include "../../contracts/RecordingCanvas.h"
#include "../../contracts/TestHelpers.h"

using namespace screen::draw;
using namespace cave;

TEST_CASE("From the look survey's Job 5, a blow throws grit as it lands, "
          "and nothing before, which falls to the floor")
{
    Fight on({"pale_crawler"}, 6);
    Ambience life;
    live(life, on, START, START + 1000);

    // The caver's Pick Swing at the Crawler: nothing until it lands, and
    // then grit off the side it strikes, thrown back toward the caver
    on.choose(rules::Choice::play(0, 0), START + 1000);
    const Ms lands = on.beatOf(rules::EventKind::Damaged);
    live(life, on, START + 1000, lands - 4, 4,
         [](Ms, const std::vector<SpeckNow>& specks)
         { CHECK(countOf(specks, SpeckKind::Grit) == 0); });
    life.update(on.at(lands + 20));
    const std::vector<SpeckNow> thrown =
        ofKind(life.specksAt(lands + 20), SpeckKind::Grit);
    REQUIRE_FALSE(thrown.empty());
    const Box crawler = table::enemyBoxes(1)[0];
    for (const SpeckNow& grit : thrown)
    {
        CHECK(grit.at.x > crawler.x);
        CHECK(grit.at.x < crawler.x + crawler.width);
        CHECK(grit.at.y < table::FLOOR);
    }

    // It falls, to the floor and no further, and is gone in a while
    live(life, on, lands + 20, lands + 500);
    const std::vector<SpeckNow> falling =
        ofKind(life.specksAt(lands + 500), SpeckKind::Grit);
    REQUIRE_FALSE(falling.empty());
    CHECK(meanY(falling) > meanY(thrown));
    for (const SpeckNow& grit : falling)
    {
        CHECK(grit.at.y <= table::FLOOR + 10);
    }
    live(life, on, lands + 500, lands + 3000);
    CHECK(countOf(life.specksAt(lands + 3000), SpeckKind::Grit) == 0);

    // The Crawler's blow throws grit where it lands on the caver
    const Ms ends = START + 60000;
    live(life, on, lands + 3000, ends, 200);
    on.choose(rules::Choice::endTurn(), ends);
    const Ms bites = on.beatOf(rules::EventKind::Damaged);
    live(life, on, ends, bites + 20);
    const std::vector<SpeckNow> bitten =
        ofKind(life.specksAt(bites + 20), SpeckKind::Grit);
    REQUIRE_FALSE(bitten.empty());
    for (const SpeckNow& grit : bitten)
    {
        CHECK(grit.at.x > table::CAVER_BOX.x - 20);
        CHECK(grit.at.x < table::CAVER_BOX.x + table::CAVER_BOX.width + 20);
    }
}

TEST_CASE("From the look survey's Job 5, a creature that dies crumbles, "
          "and its crumbs settle and are gone")
{
    // Two Pick Swings fell a Drip Bat
    Fight on({"drip_bat"}, 6);
    Ambience life;
    live(life, on, START, START + 1000);
    on.choose(rules::Choice::play(0, 0), START + 1000);
    live(life, on, START + 1000, START + 6000);
    on.choose(rules::Choice::play(0, 0), START + 6000);
    const Ms dies = on.beatOf(rules::EventKind::Died);
    live(life, on, START + 6000, dies - 4, 4,
         [](Ms, const std::vector<SpeckNow>& specks)
         { CHECK(countOf(specks, SpeckKind::Crumb) == 0); });

    // Crumbs over the bat as it falls
    live(life, on, dies, dies + 120);
    const std::vector<SpeckNow> crumbs =
        ofKind(life.specksAt(dies + 120), SpeckKind::Crumb);
    REQUIRE(crumbs.size() >= 4);
    const Box bat = table::enemyBoxes(1)[0];
    for (const SpeckNow& crumb : crumbs)
    {
        CHECK(crumb.at.x > bat.x - 40);
        CHECK(crumb.at.x < bat.x + bat.width + 40);
        CHECK(crumb.at.y < table::FLOOR);
    }
    live(life, on, dies + 120, dies + 4000);
    CHECK(countOf(life.specksAt(dies + 4000), SpeckKind::Crumb) == 0);
}

TEST_CASE("From the look survey's Job 5, the blows of steel and the "
          "charge's strike sparks as they land, flung away from the striker")
{
    // From the look survey's seams, the caver's: its tools alone strike them
    using table::BlowKind;
    const table::BlowPath path = {{340, 330}, {840, 340}, Color{}, true};
    for (const BlowKind kind : {BlowKind::Swing, BlowKind::Hammer,
                                BlowKind::Stab, BlowKind::Blast})
    {
        CAPTURE(static_cast<int>(kind));
        RecordingCanvas soon;
        table::drawBlowMark(soon, kind, path, 150);
        RecordingCanvas later;
        table::drawBlowMark(later, kind, path, 600);
        const std::vector<Call> sparks = soon.callsOf(CallKind::Glow);
        const std::vector<Call> flown = later.callsOf(CallKind::Glow);
        REQUIRE(sparks.size() >= 4);
        REQUIRE(flown.size() == sparks.size());
        int out = 0;
        int further = 0;
        for (std::size_t at = 0; at < sparks.size(); ++at)
        {
            out += sparks[at].middle.x > path.to.x ? 1 : 0;
            further += flown[at].middle.x > sparks[at].middle.x ? 1 : 0;
            CHECK(sparks[at].color.a > flown[at].color.a);
        }
        CHECK(out * 4 >= static_cast<int>(sparks.size()) * 3);
        CHECK(further * 4 >= static_cast<int>(sparks.size()) * 3);

        // and they're gone once the mark is
        RecordingCanvas gone;
        table::drawBlowMark(gone, kind, path, 1000);
        CHECK(gone.callsOf(CallKind::Glow).empty());
    }

    // Jaws, claws, a wing, a lash, a cry and a stone strike none
    for (const BlowKind kind : {BlowKind::Bite, BlowKind::Claw,
                                BlowKind::Swoop, BlowKind::Lash,
                                BlowKind::Cry, BlowKind::Thrown})
    {
        CAPTURE(static_cast<int>(kind));
        RecordingCanvas canvas;
        table::drawBlowMark(canvas, kind, path, 150);
        CHECK(canvas.callsOf(CallKind::Glow).empty());
    }
}

TEST_CASE("From the look survey's Job 5, the cave's life draws each speck "
          "in one call, few even in a busy frame")
{
    // The Bright at its brightest, and a Blasting Charge at the Swarm
    // Mother and four Drip Bats, which fells the bats
    Fight on({"swarm_mother", "drip_bat", "drip_bat", "drip_bat",
              "drip_bat"},
             10, {"blasting_charge", "pick_swing", "pick_swing",
                  "pick_swing", "pick_swing"});
    Ambience life;
    live(life, on, START, START + 3000);
    on.choose(rules::Choice::play(0, rules::NO_TARGET), START + 3000);
    std::size_t most = 0;
    live(life, on, START + 3000, START + 9000, FRAME,
         [&](Ms now, const std::vector<SpeckNow>& specks)
         {
             RecordingCanvas canvas;
             life.draw(canvas, on.at(now));
             CHECK(canvas.calls().size() == specks.size());
             most = std::max(most, specks.size());
         });
    MESSAGE("the busiest frame drew ", most, " specks");
    CHECK(most > 40);
    CHECK(most <= 130);
    CHECK(most <= Ambience::MOST_SPECKS);
}

TEST_CASE("From the look survey's Job 5, on the table, a blow's grit is "
          "drawn under the lamplight, and its sparks over everything")
{
    const rules::Catalog& catalog = realData().catalog;
    rules::Fight fight(catalog, setupWith(SWINGS, {"pale_crawler"}));
    table::CardTable on(catalog);
    on.update(fight, START);
    const std::size_t before = fight.events().size();
    ::choose(fight, rules::Choice::play(0, 0));
    on.update(fight, START + 1000);

    // When the Pick Swing lands, as the table plays its events out
    Ms lands = START + 1000;
    for (std::size_t place = before; place < fight.events().size(); ++place)
    {
        if (table::isBlow(fight.events()[place]))
        {
            break;
        }
        lands += table::timingOf(fight.events()[place].kind).gap;
    }
    for (Ms now = START + 1000; now < lands; now += FRAME)
    {
        RecordingCanvas canvas;
        on.draw(canvas, fight, "", now);
    }
    RecordingCanvas canvas;
    on.draw(canvas, fight, "", lands + 40);
    const std::vector<Call> lights = canvas.callsOf(CallKind::Light);
    REQUIRE(lights.size() == 1);
    int sparks = 0;
    for (const Call& glow : canvas.callsOf(CallKind::Glow))
    {
        sparks += glow.place > lights[0].place ? 1 : 0;
    }
    int grit = 0;
    for (const Call& box : canvas.callsOf(CallKind::FillBox))
    {
        grit += box.place < lights[0].place && box.box.width <= 5 ? 1 : 0;
    }
    CHECK(sparks >= 4);
    CHECK(grit >= 4);
}
