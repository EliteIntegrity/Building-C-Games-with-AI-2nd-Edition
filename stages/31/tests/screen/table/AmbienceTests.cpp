// Our own tests of the cave's life on the card table, from the look
// survey's Job 5, in screen/table/TableAmbience.h: dust in the lamplight,
// drips, grit trickling down and embers from the cap lamp, with dice of its
// own, whatever the clock does, drawn under the lamplight. What blows and
// deaths throw is in AmbienceBlowTests.cpp.
#include <algorithm>   // std::max and std::min_element, for specks
#include <vector>      // std::vector, for specks and calls
#include "doctest/doctest.h"
#include "rules/Fight.h"
#include "screen/table/CardTable.h"
#include "screen/table/TableAmbience.h"
#include "screen/table/TableLayout.h"
#include "AmbienceHelpers.h"
#include "../../contracts/RecordingCanvas.h"
#include "../../contracts/TestHelpers.h"

using namespace screen::draw;
using namespace cave;

TEST_CASE("From the look survey's Job 5, dust drifts in the lamplight, more "
          "of it the brighter the Light, and none in the Dark")
{
    int lastMean = -1;
    for (const int light : {0, 2, 6, 10})
    {
        CAPTURE(light);
        Fight on({"pale_crawler"}, light);
        Ambience life;
        int most = 0;
        int frames = 0;
        long long total = 0;
        live(life, on, START, START + 20000, 40,
             [&](Ms now, const std::vector<SpeckNow>& specks)
             {
                 const std::vector<SpeckNow> motes =
                     ofKind(specks, SpeckKind::Mote);
                 most = std::max(most, static_cast<int>(motes.size()));
                 if (now >= START + 4000)
                 {
                     ++frames;
                     total += static_cast<long long>(motes.size());
                 }
                 for (const SpeckNow& mote : motes)
                 {
                     CHECK(mote.at.x > 100);
                     CHECK(mote.at.x < SCREEN_WIDTH - 20);
                     CHECK(mote.at.y > table::FLOOR - 330);
                     CHECK(mote.at.y < table::FLOOR);
                 }
             });

        // About three specks for each point of Light, never more
        CHECK(most <= 3 * light);
        const int mean = static_cast<int>(total / frames);
        if (light == 0)
        {
            CHECK(most == 0);
        }
        else
        {
            CHECK(mean * 2 >= 3 * light);
            CHECK(mean > lastMean);
        }
        lastMean = mean;
    }
}

TEST_CASE("From the look survey's Job 5, drops fall from the roof now and "
          "then, in the Dark too, and splash on the floor")
{
    for (const int light : {6, 0})
    {
        CAPTURE(light);
        Fight on({"pale_crawler"}, light);
        Ambience life;
        int splashes = 0;
        bool splashing = false;
        bool nearRoof = false;
        std::vector<SpeckNow> drops;
        live(life, on, START, START + 12000, FRAME,
             [&](Ms, const std::vector<SpeckNow>& specks)
             {
                 // A drop falls: lower each frame, until it lands
                 const std::vector<SpeckNow> now =
                     ofKind(specks, SpeckKind::Drop);
                 if (now.size() == 1 && drops.size() == 1 &&
                     now[0].at.x == drops[0].at.x)
                 {
                     CHECK(now[0].at.y > drops[0].at.y);
                 }
                 for (const SpeckNow& drop : now)
                 {
                     nearRoof = nearRoof || drop.at.y < table::FLOOR - 250;
                     CHECK(drop.at.y <= table::FLOOR + 40);
                 }
                 drops = now;

                 // and splashes where it lands
                 const std::vector<SpeckNow> spray =
                     ofKind(specks, SpeckKind::Splash);
                 if (!spray.empty() && !splashing)
                 {
                     ++splashes;
                 }
                 splashing = !spray.empty();
                 for (const SpeckNow& speck : spray)
                 {
                     CHECK(speck.at.y > table::FLOOR - 50);
                     CHECK(speck.at.y <= table::FLOOR + 40);
                 }
             });

        // One every 0.9 to 2.2 seconds
        CHECK(nearRoof);
        CHECK(splashes >= 4);
        CHECK(splashes <= 14);
    }
}

TEST_CASE("From the look survey's Job 5, grit trickles down from the roof "
          "now and then, a pebble with some of it")
{
    Fight on({"pale_crawler"}, 6);
    Ambience life;
    int trickles = 0;
    int pebbles = 0;
    std::vector<SpeckNow> before;
    live(life, on, START, START + 60000, FRAME,
         [&](Ms, const std::vector<SpeckNow>& specks)
         {
             const std::vector<SpeckNow> now =
                 ofKind(specks, SpeckKind::Trickle);
             if (!now.empty() && before.empty())
             {
                 // It starts at the roof
                 ++trickles;
                 CHECK(meanY(now) < table::FLOOR - 250);
             }
             for (const SpeckNow& speck : now)
             {
                 CHECK(speck.at.y < table::FLOOR);
             }
             before = now;
             pebbles += countOf(specks, SpeckKind::Pebble) > 0 ? 1 : 0;
         });

    // Every 2.5 to 6 seconds
    CHECK(trickles >= 10);
    CHECK(trickles <= 24);
    CHECK(pebbles > 0);
}

TEST_CASE("From the look survey's Job 5, embers rise from the cap lamp, as "
          "many as the Light says, none in the Dark, nor once the caver has "
          "fallen")
{
    int lastSeen = -1;
    for (const int light : {0, 3, 10})
    {
        CAPTURE(light);
        Fight on({"pale_crawler"}, light);
        Ambience life;
        int seen = 0;
        live(life, on, START, START + 10000, FRAME,
             [&](Ms, const std::vector<SpeckNow>& specks)
             {
                 for (const SpeckNow& ember :
                      ofKind(specks, SpeckKind::Ember))
                 {
                     ++seen;
                     CHECK(ember.at.x > LAMP.x - 40);
                     CHECK(ember.at.x < LAMP.x + 40);
                     CHECK(ember.at.y <= LAMP.y + 4);
                     CHECK(ember.at.y > LAMP.y - 120);
                 }
             });
        if (light == 0)
        {
            CHECK(seen == 0);
        }
        else
        {
            CHECK(seen > lastSeen);
        }
        lastSeen = seen;
    }

    // They rise: an ember a moment later is higher than at its start
    Fight on({"pale_crawler"}, 10);
    Ambience life;
    std::vector<int> highest;
    live(life, on, START, START + 4000, FRAME,
         [&](Ms, const std::vector<SpeckNow>& specks)
         {
             for (const SpeckNow& ember : ofKind(specks, SpeckKind::Ember))
             {
                 highest.push_back(ember.at.y);
             }
         });
    REQUIRE_FALSE(highest.empty());
    CHECK(*std::min_element(highest.begin(), highest.end()) < LAMP.y - 20);

    // and none once the caver has fallen
    Fight fallen({"pale_crawler"}, 10);
    fallen.shown.health = 0;
    Ambience dark;
    live(dark, fallen, START, START + 5000, FRAME,
         [](Ms, const std::vector<SpeckNow>& specks)
         { CHECK(countOf(specks, SpeckKind::Ember) == 0); });
}

TEST_CASE("From the look survey's Job 5, the cave's life rolls dice of its "
          "own: one seed lives the same however often it moves on, another "
          "differently, and no fight changes")
{
    Fight on({"drip_bat", "pale_crawler"}, 7);
    Ambience everyFrame;
    Ambience everyFourth;
    Ambience other(Ambience::SEED + 1);
    const Ms end = START + 8000;
    live(everyFrame, on, START, end, FRAME);
    live(everyFourth, on, START, end, FRAME * 4);
    live(other, on, START, end, FRAME);
    const std::vector<SpeckNow> specks = everyFrame.specksAt(end);
    REQUIRE_FALSE(specks.empty());
    CHECK(everyFourth.specksAt(end) == specks);
    CHECK(other.specksAt(end) != specks);

    // A fight played on a table drawn every frame makes the same events as
    // one never drawn
    Fight drawn({"drip_bat", "pale_crawler"}, 7);
    Fight unseen({"drip_bat", "pale_crawler"}, 7);
    table::CardTable shownOn(realData().catalog);
    Ms now = START;
    for (const rules::Choice& choice :
         {rules::Choice::play(0, 0), rules::Choice::play(0, 1),
          rules::Choice::endTurn(), rules::Choice::play(0, 1)})
    {
        ::choose(drawn.fight, choice);
        ::choose(unseen.fight, choice);
        for (const Ms stop = now + 5000; now < stop; now += FRAME)
        {
            RecordingCanvas canvas;
            shownOn.draw(canvas, drawn.fight, "", now);
        }
    }
    CHECK(kindsOf(drawn.fight.events()) == kindsOf(unseen.fight.events()));
    CHECK(amountsOf(drawn.fight.events(), rules::EventKind::Damaged) ==
          amountsOf(unseen.fight.events(), rules::EventKind::Damaged));
}

TEST_CASE("From the look survey's Job 5, the cave's life holds up when the "
          "clock comes again, jumps or goes back")
{
    Fight on({"pale_crawler"}, 10);
    Ambience life;
    life.update(on.at(START));
    const std::vector<SpeckNow> first = life.specksAt(START);
    CHECK_FALSE(first.empty());

    // The same time again changes nothing
    life.update(on.at(START));
    CHECK(life.specksAt(START) == first);

    // An hour on, the cave is as busy as ever, and no busier
    const Ms hour = START + 3600000;
    life.update(on.at(hour));
    const std::vector<SpeckNow> later = life.specksAt(hour);
    CHECK(countOf(later, SpeckKind::Mote) > 0);
    CHECK(later.size() <= Ambience::MOST_SPECKS);

    // Back again, nothing is drawn that was made after it, and it goes on
    life.update(on.at(START + 500));
    CHECK(life.specksAt(START + 500).size() <= Ambience::MOST_SPECKS);
    int drops = 0;
    int motes = 0;
    live(life, on, START + 500, START + 10500, FRAME,
         [&](Ms, const std::vector<SpeckNow>& specks)
         {
             drops += countOf(specks, SpeckKind::Drop);
             motes = std::max(motes, countOf(specks, SpeckKind::Mote));
         });
    CHECK(drops > 0);
    CHECK(motes > 10);
}

TEST_CASE("From the look survey's Job 5, the table draws the cave's life "
          "over the figures and under the lamplight")
{
    const rules::Fight fight(realData().catalog,
                             Fight::lit(setupWith(SWINGS, {"pale_crawler"}),
                                        8));
    table::CardTable on(realData().catalog);
    RecordingCanvas canvas;
    on.draw(canvas, fight, "", START);
    const std::vector<Call> lights = canvas.callsOf(CallKind::Light);
    REQUIRE(lights.size() == 1);
    const std::vector<Call> crawler =
        canvas.callsOfPicture("enemies/pale_crawler");
    REQUIRE(crawler.size() == 1);
    int under = 0;
    for (const Call& glow : canvas.callsOf(CallKind::Glow))
    {
        if (glow.place > crawler[0].place && glow.place < lights[0].place)
        {
            ++under;
        }
    }
    CHECK(under >= 12);
}
