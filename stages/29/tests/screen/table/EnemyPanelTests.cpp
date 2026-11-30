// Our own tests of how the card table shows the enemies, from John's
// seventh playtest, drawn on the recording canvas: a move that isn't a blow
// never leans at the caver, health says "health" and a status its name,
// what's true of an enemy now stands apart from what it will do next, from
// the look survey under its feet and over its head, and the enemy a card
// is aimed at is lit. From the look survey's seams, the next move's own
// tests are in NextMoveTests.cpp
#include <algorithm>   // std::max, for the later of two beats
#include <cstddef>     // std::size_t, for places among the events
#include <cstdint>     // std::uint32_t, for a fight's seed
#include <string>      // std::string, for texts
#include <vector>      // std::vector, for calls and decks
#include "doctest/doctest.h"
#include "rules/Fight.h"
#include "screen/Palette.h"
#include "screen/table/CardTable.h"
#include "screen/table/TableLayout.h"
#include "screen/table/Timings.h"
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

// The caption over an enemy's next move
const std::string NEXT_MOVE = "Next move";

// The table drawn at this time, on a recording canvas with every picture
RecordingCanvas drawnAt(CardTable& on, const rules::Fight& fight,
                        table::Ms now = START)
{
    RecordingCanvas canvas;
    giveEveryPicture(canvas);
    on.draw(canvas, fight, "", now);
    return canvas;
}

// The middle of a box
Point middle(const Box& box)
{
    return {box.x + box.width / 2, box.y + box.height / 2};
}

// Whether one box holds another whole
bool holds(const Box& outer, const Box& inner)
{
    return inner.x >= outer.x && inner.y >= outer.y &&
           inner.x + inner.width <= outer.x + outer.width &&
           inner.y + inner.height <= outer.y + outer.height;
}

// The box of the first text drawn that's exactly this, inside this area
Box textIn(const RecordingCanvas& canvas, const std::string& text,
           const Box& area)
{
    for (const Call& call : canvas.callsWithText(text))
    {
        if (holds(area, call.box))
        {
            return call.box;
        }
    }
    FAIL("\"" << text << "\" isn't drawn there");
    return {};
}

// The outlines drawn in the lamp's color that hold this box whole
int litAround(const RecordingCanvas& canvas, const Box& box)
{
    int lit = 0;
    for (const Call& call : canvas.callsOf(CallKind::OutlineBox))
    {
        if (call.color.r == screen::LIGHT.r &&
            call.color.g == screen::LIGHT.g &&
            call.color.b == screen::LIGHT.b && call.thickness >= 3 &&
            holds(call.box, box))
        {
            ++lit;
        }
    }
    return lit;
}

// When the beat of the first event of this kind after these many events
// starts, if the table starts playing them out at START
table::Ms beatOf(const rules::Fight& fight, std::size_t from,
                 rules::EventKind kind)
{
    table::Ms at = START;
    const std::vector<rules::Event>& events = fight.events();
    for (std::size_t place = from; place < events.size(); ++place)
    {
        if (events[place].kind == kind)
        {
            return at;
        }
        at += table::timingOf(events[place].kind).gap;
    }
    FAIL("no such event");
    return at;
}

// The plate a next move is drawn on: the smallest box filled in this
// enemy's box's column that holds its caption, from the look survey's Job
// 3 a rounded one
Box plateAround(const RecordingCanvas& canvas, const Box& caption,
                const Box& enemy)
{
    const Box column = {enemy.x, 0, enemy.width, SCREEN_HEIGHT};
    Box plate;
    for (const Call& call : canvas.callsOf(CallKind::RoundedBox))
    {
        if (holds(column, call.box) && holds(call.box, caption) &&
            (plate.width == 0 || call.box.height < plate.height))
        {
            plate = call.box;
        }
    }
    REQUIRE(plate.width > 0);
    return plate;
}

}

TEST_CASE("An enemy's move that isn't a blow never leans at the caver, so "
          "only a blow looks like one")
{
    // The Rock Mimic settles first, a Guard move, and slams next
    const rules::Catalog& catalog = realData().catalog;
    rules::Fight fight(catalog, setupWith(copies("brace", 10),
                                          {"rock_mimic"}));
    REQUIRE(fight.view().enemies[0].intention.kind ==
            rules::MoveKind::Guard);
    CardTable on(catalog);
    const Box rest =
        drawnAt(on, fight).callsOfPicture("enemies/rock_mimic")[0].box;

    // Halfway through its move's beat, it has risen where it stands, and
    // gone no nearer the caver
    const std::size_t before = fight.events().size();
    choose(fight, rules::Choice::endTurn());
    on.update(fight, START);
    table::Ms beat = START;
    const std::vector<rules::Event>& events = fight.events();
    std::size_t place = before;
    for (; place < events.size() &&
           events[place].kind != rules::EventKind::EnemyMoved;
         ++place)
    {
        beat += table::timingOf(events[place].kind).gap;
    }
    REQUIRE(place < events.size());
    const table::Ms halfway =
        beat + table::timingOf(rules::EventKind::EnemyMoved).length / 2;
    const Box moving = drawnAt(on, fight, halfway)
                           .callsOfPicture("enemies/rock_mimic")[0]
                           .box;
    CHECK(moving.x == rest.x);
    CHECK(moving.y < rest.y);
}

TEST_CASE("An enemy's health says health, as the caver's does, and each of "
          "its statuses says its name")
{
    const rules::Catalog& catalog = realData().catalog;
    rules::Fight fight(catalog, setupWith({"point_chisel", "brace", "brace",
                                           "brace", "brace"},
                                          {"pale_crawler"}));
    choose(fight, rules::Choice::play(0, 0));
    const rules::EnemyView crawler = fight.view().enemies[0];
    REQUIRE(crawler.statuses[rules::Status::Bleed] == 2);
    CardTable on(catalog);
    const RecordingCanvas canvas = drawnAt(on, fight);
    const Box enemy = table::enemyBoxes(1)[0];
    textIn(canvas, std::to_string(crawler.health) + " / 24 health", enemy);
    textIn(canvas, "Bleed 2", enemy);
    for (const std::string& text : canvas.textsInside(enemy))
    {
        CHECK(text != "B");
    }
}

TEST_CASE("What's true of an enemy now stands apart from what it will do "
          "next: from the look survey, under its feet, and its next move "
          "over its head")
{
    // The Rock Mimic has no Guard yet, and will settle for 10
    const rules::Catalog& catalog = realData().catalog;
    rules::Fight fight(catalog, setupWith(copies("brace", 10),
                                          {"rock_mimic"}));
    CardTable on(catalog);
    const Box enemy = table::enemyBoxes(1)[0];
    RecordingCanvas canvas = drawnAt(on, fight);
    const Box figure =
        canvas.callsOfPicture("enemies/rock_mimic")[0].box;
    const int feet = figure.y + figure.height;
    Box health = textIn(canvas, "20 / 20 health", enemy);
    Box now = textIn(canvas, "Guard 0", enemy);
    Box caption = textIn(canvas, NEXT_MOVE, enemy);
    Box next = textIn(canvas, "Guard 10", enemy);
    const Box name = textIn(canvas, "Rock Mimic", enemy);
    CHECK(caption.y + caption.height <= next.y);
    CHECK(next.y + next.height <= name.y);
    CHECK(name.y + name.height <= figure.y + figure.height / 2);
    CHECK(feet <= health.y);
    CHECK(health.y + health.height <= now.y);

    // Once it's settled, it has 10 Guard now, under its feet, and slams
    // next, over its head
    choose(fight, rules::Choice::endTurn());
    on.reset();
    canvas = drawnAt(on, fight);
    now = textIn(canvas, "Guard 10", enemy);
    caption = textIn(canvas, NEXT_MOVE, enemy);
    next = textIn(canvas, "Attack 8", enemy);
    CHECK(caption.y + caption.height <= next.y);
    CHECK(next.y + next.height <= figure.y + figure.height / 2);
    CHECK(feet <= now.y);

    // and the next move's plate holds the caption and the move, and none
    // of what's true now
    bool plate = false;
    for (const CallKind kind : {CallKind::FillBox, CallKind::OutlineBox,
                                CallKind::RoundedBox})
    {
        for (const Call& call : canvas.callsOf(kind))
        {
            if (holds(call.box, caption) && holds(call.box, next) &&
                holds(enemy, call.box))
            {
                plate = true;
                CHECK_FALSE(holds(call.box, now));
            }
        }
    }
    CHECK(plate);
}

TEST_CASE("While a card that needs a target is aimed, the enemy it will "
          "hit is lit, and no other")
{
    const rules::Catalog& catalog = realData().catalog;
    const rules::Fight fight(catalog,
                             setupWith({"pick_swing", "pick_swing", "brace",
                                        "brace", "brace"},
                                       {"drip_bat", "drip_bat"}));
    const std::vector<Box> enemies = table::enemyBoxes(2);
    CardTable on(catalog);

    // Pointing at an enemy with no card picked up lights nothing
    on.point(middle(enemies[1]), fight, START);
    RecordingCanvas canvas = drawnAt(on, fight);
    CHECK(litAround(canvas, enemies[0]) == 0);
    CHECK(litAround(canvas, enemies[1]) == 0);

    // A Pick Swing picked up and pointed at the right bat lights it alone,
    // and then the left one, as the pointer moves
    const Box swing = table::cardBox(0, 5, false);
    on.point(middle(swing), fight, START);
    on.press(middle(swing), fight, START);
    on.release(middle(swing), fight, START + 50);
    on.point(middle(enemies[1]), fight, START + 100);
    canvas = drawnAt(on, fight, START + 100);
    CHECK(litAround(canvas, enemies[1]) >= 1);
    CHECK(litAround(canvas, enemies[0]) == 0);
    on.point(middle(enemies[0]), fight, START + 200);
    canvas = drawnAt(on, fight, START + 200);
    CHECK(litAround(canvas, enemies[0]) >= 1);
    CHECK(litAround(canvas, enemies[1]) == 0);

    // and once the pointer leaves, neither
    on.leave();
    canvas = drawnAt(on, fight, START + 300);
    CHECK(litAround(canvas, enemies[0]) == 0);
    CHECK(litAround(canvas, enemies[1]) == 0);

    // A card dragged over an enemy lights it too
    CardTable dragged(catalog);
    const Point from = middle(table::cardBox(1, 5, false));
    dragged.press(from, fight, START);
    dragged.point({from.x, from.y - 40}, fight, START + 50);
    dragged.point(middle(enemies[1]), fight, START + 100);
    canvas = drawnAt(dragged, fight, START + 100);
    CHECK(litAround(canvas, enemies[1]) >= 1);
    CHECK(litAround(canvas, enemies[0]) == 0);
}

TEST_CASE("From Part 5's review, once an enemy has fallen while a choice "
          "plays out, a card is aimed, clicked and dragged at the enemy "
          "drawn where it's pointed")
{
    // Three Drip Bats, the left one at 1 health, and a Tally Stick, whose
    // draw as the left one dies comes after its fall
    const rules::Catalog& catalog = realData().catalog;
    rules::FightSetup setup =
        setupWith(copies("pick_swing", 10),
                  {"drip_bat", "drip_bat", "drip_bat"});
    setup.finds = {"tally_stick"};
    rules::Fight fight(catalog, setup);
    choose(fight, rules::Choice::setHealth(1, 0));
    CardTable on(catalog);
    on.update(fight, 0);
    const std::size_t before = fight.events().size();
    choose(fight, rules::Choice::play(0, 0));
    on.update(fight, START);
    const table::Ms fallen =
        beatOf(fight, before, rules::EventKind::Died) +
        table::timingOf(rules::EventKind::Died).length;
    const table::Ms drew = beatOf(fight, before, rules::EventKind::Drew);
    const table::Ms after = std::max(fallen, drew) + 1;

    // By then the two left have the row to themselves, while the playing
    // out runs on
    const std::vector<Box> two = table::enemyBoxes(2);
    RecordingCanvas canvas = drawnAt(on, fight, after);
    REQUIRE(on.playing());
    REQUIRE(canvas.callsOfPicture("enemies/drip_bat").size() == 2);

    // A Pick Swing picked up and pointed at the right one's left side,
    // where the middle one stood, lights the right one, and no other
    const Point swing = middle(table::cardBox(0, 5, false));
    on.point(swing, fight, after);
    on.press(swing, fight, after);
    CHECK(on.release(swing, fight, after + 10) == CardTable::Asked{});
    const Point right = {two[1].x + 20, two[1].y + two[1].height / 2};
    on.point(right, fight, after + 20);
    canvas = drawnAt(on, fight, after + 20);
    CHECK(litAround(canvas, two[1]) >= 1);
    CHECK(litAround(canvas, two[0]) == 0);

    // and a click there plays it at the right one
    on.press(right, fight, after + 30);
    CHECK(on.release(right, fight, after + 40) ==
          CardTable::Asked{CardTable::Asked::Kind::Choose,
                           rules::Choice::play(0, 2)});

    // One dragged to the left one's left side, where the fallen one stood,
    // is played at the left one
    const Point left = {two[0].x + 20, two[0].y + two[0].height / 2};
    on.press(swing, fight, after + 50);
    on.point({swing.x, swing.y - 40}, fight, after + 60);
    on.point(left, fight, after + 70);
    CHECK(on.release(left, fight, after + 80) ==
          CardTable::Asked{CardTable::Asked::Kind::Choose,
                           rules::Choice::play(0, 1)});
    CHECK(on.playing());
}

TEST_CASE("From the look survey, in one row of five, each enemy's next move "
          "is over its head and what's true now under its feet, inside its "
          "place, with three statuses and a move that hits four times, and "
          "its next move is pointed at where it's drawn")
{
    // Five Glowworm Swarms, each Exposed, Shaken and Bleeding from a Flare,
    // a Take Cover and a Splinter, at the first seed where one in the
    // upper row will nibble four times
    const rules::Catalog& catalog = realData().catalog;
    rules::FightSetup setup = setupWith(
        {"flare", "take_cover", "splinter", "brace", "brace"},
        std::vector<std::string>(5, "glowworm_swarm"));
    std::size_t nibbler = 5;
    for (std::uint32_t seed = 1; seed < 100 && nibbler == 5; ++seed)
    {
        setup.seed = seed;
        const rules::FightView trial =
            rules::Fight(catalog, setup).view();
        for (std::size_t place = 0; place < 3; ++place)
        {
            const rules::Intention& next = trial.enemies[place].intention;
            if (nibbler == 5 && next.hits.has_value() && *next.hits == 4)
            {
                nibbler = place;
            }
        }
    }
    REQUIRE(nibbler < 3);
    rules::Fight fight(catalog, setup);
    for (int card = 0; card < 3; ++card)
    {
        choose(fight, rules::Choice::play(0, rules::NO_TARGET));
    }
    const rules::EnemyView swarm = fight.view().enemies[nibbler];
    REQUIRE(swarm.statuses[rules::Status::Bleed] > 0);
    REQUIRE(swarm.statuses[rules::Status::Shaken] > 0);
    REQUIRE(swarm.statuses[rules::Status::Exposed] > 0);

    // All five stand on the floor, in one row, each in its own place
    CardTable on(catalog);
    const RecordingCanvas canvas = drawnAt(on, fight);
    const std::vector<Box> boxes = table::enemyBoxes(5);
    const std::vector<Call> figures =
        canvas.callsOfPicture("enemies/glowworm_swarm");
    REQUIRE(figures.size() == boxes.size());
    CardTable pointing(catalog);
    for (std::size_t place = 0; place < boxes.size(); ++place)
    {
        CAPTURE(place);
        const Box& box = boxes[place];
        const int foot = box.y + box.height;
        const Box& figure = figures[place].box;
        CHECK(figure.y + figure.height == table::FLOOR);
        CHECK(box.contains(table::middleOf(figure)));

        // Its health is under its feet, inside its place
        const Box health = textIn(
            canvas,
            std::to_string(fight.view().enemies[place].health) +
                " / 28 health",
            box);
        CHECK(health.y >= table::FLOOR);

        // Everything written in its box ends inside it, and so does its
        // next move's plate, over neither the row below nor the buttons
        for (const Call& call : canvas.calls())
        {
            const bool words = call.kind == CallKind::Text ||
                               call.kind == CallKind::Spans;
            if (words && call.box.x >= box.x &&
                call.box.x < box.x + box.width && call.box.y >= box.y &&
                call.box.y < foot)
            {
                CAPTURE(call);
                CHECK(call.box.y + call.box.height <= foot);
            }
        }
        const Box plate =
            plateAround(canvas, textIn(canvas, NEXT_MOVE, box), box);
        CHECK(plate.y + plate.height <= foot);
        CHECK(plate.y + plate.height < figure.y);
        CHECK(plate.y >= box.y);

        // and pointing at its plate's foot, as it's drawn, explains its
        // next move
        pointing.point({plate.x + plate.width / 2,
                        plate.y + plate.height - 2},
                       fight, START);
        const table::Tip tip = pointing.tipShown(fight, START);
        CHECK(tip.kind == table::Tip::Kind::Intention);
        CHECK(tip.place == static_cast<int>(place));
    }

    // The nibbler says how many times it hits, and pointing at its panel
    // explains each of its statuses
    textIn(canvas, "hits 4 times", boxes[nibbler]);
    std::string explained;
    const Box& box = boxes[nibbler];
    for (int y = box.y; y < box.y + box.height; y += 4)
    {
        for (int x = box.x; x < box.x + box.width; x += 4)
        {
            pointing.point({x, y}, fight, START);
            const table::Tip tip = pointing.tipShown(fight, START);
            if (tip.kind != table::Tip::Kind::None &&
                tip.kind != table::Tip::Kind::Intention &&
                tip.place == static_cast<int>(nibbler))
            {
                explained += table::tipText(tip, fight.view(), catalog);
            }
        }
    }
    for (const char* status : {"Bleed", "Shaken", "Exposed"})
    {
        CAPTURE(status);
        CHECK(explained.find(status) != std::string::npos);
    }
}
