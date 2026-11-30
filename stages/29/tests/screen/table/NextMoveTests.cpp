// Our own tests of how the card table shows an enemy's next move, drawn on
// the recording canvas: from John's seventh playtest, it says its kind in
// words, captioned "Next move", and from the look survey's Job 3, in a
// rounded bubble with a tail down to its creature, with an icon beside the
// words, never in place of them, and "Now" while the enemy makes it.
#include <cstddef>     // std::size_t, for places among the events
#include <string>      // std::string, for texts
#include <vector>      // std::vector, for calls and rows
#include "doctest/doctest.h"
#include "rules/Fight.h"
#include "screen/Palette.h"
#include "screen/table/CardTable.h"
#include "screen/table/Icons.h"
#include "screen/table/TableBubble.h"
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

// The captions over an enemy's next move, and over the move it's making
const std::string NEXT_MOVE = "Next move";
const std::string NOW = "Now";

// How far an icon beside the words may be from them
constexpr int BESIDE = 16;

// The table drawn at this time, on a recording canvas with every picture
RecordingCanvas drawnAt(CardTable& on, const rules::Fight& fight,
                        table::Ms now = START)
{
    RecordingCanvas canvas;
    giveEveryPicture(canvas);
    on.draw(canvas, fight, "", now);
    return canvas;
}

// Whether one box holds another whole
bool holds(const Box& outer, const Box& inner)
{
    return inner.x >= outer.x && inner.y >= outer.y &&
           inner.x + inner.width <= outer.x + outer.width &&
           inner.y + inner.height <= outer.y + outer.height;
}

// Whether two boxes share any unit
bool overlap(const Box& one, const Box& other)
{
    return one.x < other.x + other.width && other.x < one.x + one.width &&
           one.y < other.y + other.height && other.y < one.y + one.height;
}

// Whether a color is this one, whatever its alpha
bool sameColor(Color color, Color as)
{
    return color.r == as.r && color.g == as.g && color.b == as.b;
}

// The first call drawn that's exactly this text, inside this area
Call textIn(const RecordingCanvas& canvas, const std::string& text,
                const Box& area)
{
    for (const Call& call : canvas.callsWithText(text))
    {
        if (holds(area, call.box))
        {
            return call;
        }
    }
    FAIL("\"" << text << "\" isn't drawn there");
    return {};
}

// The bubble a next move is drawn in: the smallest rounded box drawn
// inside this area that holds this, its caption
Call bubbleAround(const RecordingCanvas& canvas, const Box& caption,
                  const Box& area)
{
    Call bubble;
    for (const Call& call : canvas.callsOf(CallKind::RoundedBox))
    {
        if (holds(area, call.box) && holds(call.box, caption) &&
            (bubble.box.width == 0 || call.box.height < bubble.box.height))
        {
            bubble = call;
        }
    }
    REQUIRE(bubble.box.width > 0);
    return bubble;
}

// The shapes drawn in this color, whatever its alpha, beside these words,
// on their left, on their row: an icon's
std::vector<Box> iconBeside(const RecordingCanvas& canvas, const Box& words,
                            Color color)
{
    std::vector<Box> shapes;
    for (const Call& call : canvas.callsOf(CallKind::RoundedBox))
    {
        const Box& box = call.box;
        const bool colored = sameColor(call.color, color) ||
                             (call.thickness > 0 &&
                              sameColor(call.edge, color));
        if (colored && box.x + box.width <= words.x &&
            box.x >= words.x - BESIDE - words.height &&
            box.y >= words.y - 4 &&
            box.y + box.height <= words.y + words.height + 4)
        {
            shapes.push_back(box);
        }
    }
    return shapes;
}

// When the beat of the first event of this kind after these many events
// starts, if the table starts playing them out at START, or of the last
// such event, if asked
table::Ms beatOf(const rules::Fight& fight, std::size_t from,
                 rules::EventKind kind, bool last = false)
{
    table::Ms at = START;
    table::Ms found = -1;
    const std::vector<rules::Event>& events = fight.events();
    for (std::size_t place = from; place < events.size(); ++place)
    {
        if (events[place].kind == kind)
        {
            found = at;
            if (!last)
            {
                break;
            }
        }
        at += table::timingOf(events[place].kind).gap;
    }
    REQUIRE(found >= 0);
    return found;
}

// The box the bubble over the enemy at this place, in a row of these, is
// handed, as the layout makes it, with this next move, and as the table
// hands it on
table::BubbleBox bubbleBoxFor(const std::vector<std::string>& row,
                              std::size_t at, const table::NextMove& next)
{
    const table::EnemyParts parts = table::enemyParts(row, at, {{}, 0, next});
    return {parts.plate, parts.caption, parts.intention, parts.partsTop,
            parts.left, parts.width, parts.lines, parts.hits};
}

// Checks that everything drawn is inside this box
void checkAllInside(const RecordingCanvas& canvas, const Box& box)
{
    REQUIRE_FALSE(canvas.calls().empty());
    for (const Call& call : canvas.calls())
    {
        CAPTURE(call);
        CHECK((call.kind == CallKind::Line
                   ? box.contains(call.from) && box.contains(call.to)
                   : holds(box, call.box)));
    }
}

}

TEST_CASE("An enemy's next move says its kind in words, captioned \"Next "
          "move\", with an icon beside the words, never in place of them")
{
    const rules::Catalog& catalog = realData().catalog;
    const rules::Fight fight(catalog, setupWith(copies("brace", 10),
                                                {"pale_crawler"}));
    CardTable on(catalog);
    const RecordingCanvas canvas = drawnAt(on, fight);
    const Box enemy = table::enemyBoxes(1)[0];
    const Call words = textIn(canvas, "Attack 6", enemy);
    const Box caption = textIn(canvas, NEXT_MOVE, enemy).box;
    textIn(canvas, "Bite 6", enemy);
    CHECK(words.size == TextSize::Medium);
    CHECK(sameColor(words.color, screen::DAMAGE));

    // A blade, in damage's red, beside the words and clear of them
    const std::vector<Box> icon =
        iconBeside(canvas, words.box, screen::DAMAGE);
    CHECK(icon.size() >= 2);
    for (const Box& shape : icon)
    {
        CHECK_FALSE(overlap(shape, words.box));
        CHECK_FALSE(overlap(shape, caption));
    }

    // At rest, nothing is drawn in damage's red with lines, which are only
    // ever a blow's, as the claw marks of an attack once were
    for (const Call& call : canvas.callsOf(CallKind::Line))
    {
        CAPTURE(call);
        CHECK_FALSE(sameColor(call.color, screen::DAMAGE));
    }
}

TEST_CASE("The next move is in a rounded bubble, its tail down toward its "
          "creature's name, and pointing at any of it explains it")
{
    const rules::Catalog& catalog = realData().catalog;
    const rules::Fight fight(catalog, setupWith(copies("brace", 10),
                                                {"pale_crawler"}));
    CardTable on(catalog);
    const RecordingCanvas canvas = drawnAt(on, fight);
    const Box enemy = table::enemyBoxes(1)[0];
    const Box caption = textIn(canvas, NEXT_MOVE, enemy).box;
    const Box words = textIn(canvas, "Attack 6", enemy).box;
    const Box name = textIn(canvas, "Pale Crawler", enemy).box;
    const Call bubble = bubbleAround(canvas, caption, enemy);
    CHECK(bubble.radius > 0);
    CHECK(holds(bubble.box, words));
    const int foot = bubble.box.y + bubble.box.height;
    CHECK(foot < name.y);

    // Its tail: filled under the bubble's middle, narrowing as it goes
    // down, and ending just over the name
    int width = bubble.box.width;
    int lowest = foot;
    const int middleX = bubble.box.x + bubble.box.width / 2;
    for (const Call& call : canvas.callsOf(CallKind::FillBox))
    {
        const Box& row = call.box;
        if (row.y >= foot && row.y < name.y && row.x <= middleX &&
            row.x + row.width >= middleX && row.width < bubble.box.width)
        {
            CAPTURE(call);
            CHECK(row.width <= width);
            width = row.width;
            lowest = row.y + row.height;
        }
    }
    CHECK(lowest > foot + 4);
    CHECK(lowest <= name.y);

    // Pointing at its tail, or at its words, explains the next move, and
    // the box that explains holds all of it
    CardTable pointing(catalog);
    pointing.point({middleX, lowest - 1}, fight, START);
    table::Tip tip = pointing.tipShown(fight, START);
    CHECK(tip.kind == table::Tip::Kind::Intention);
    pointing.point(table::middleOf(words), fight, START);
    tip = pointing.tipShown(fight, START);
    REQUIRE(tip.kind == table::Tip::Kind::Intention);
    CHECK(holds(tip.box, bubble.box));
    CHECK(tip.box.y + tip.box.height == lowest);
}

TEST_CASE("Everything a next move's bubble draws is inside the box it's "
          "handed, whatever it says, in a row of one or of five, and with "
          "no room beside nine characters of words, the icon goes beside "
          "the caption")
{
    const rules::Catalog& catalog = realData().catalog;
    const rules::Fight fight(catalog, setupWith(copies("brace", 10),
                                                {"pale_crawler"}));
    const std::vector<table::Beat> none;
    for (const std::size_t count : {std::size_t{1}, std::size_t{5}})
    {
        CAPTURE(count);
        const std::vector<std::string> row(count, "pale_crawler");
        for (int amount : {6, 12, -1, -2})
        {
            CAPTURE(amount);
            table::Shown shown = table::shownOf(fight.view(), {});
            rules::Intention& intention = shown.enemies[0].intention;
            if (amount == 12)
            {
                intention.amount = 12;
                intention.parts = {basePart(12)};
            }
            if (amount < 0)   // the Dark's, or that it won't act
            {
                intention = rules::Intention{.acts = amount == -1};
            }
            const table::Scene scene{shown, fight.view(), catalog, none};
            const table::BubbleBox box =
                bubbleBoxFor(row, 0, table::nextMoveOf(scene, 0));
            RecordingCanvas canvas;
            table::drawNextMove(canvas, scene, 0, box, 1000);
            const Box& plate = box.plate;
            checkAllInside(canvas, plate);
            CHECK(holds(table::enemyBoxes(count)[0], plate));
            if (amount == 12)
            {
                const Box words = textIn(canvas, "Attack 12", plate).box;
                const Box caption = textIn(canvas, NEXT_MOVE, plate).box;
                CHECK(iconBeside(canvas, words, screen::DAMAGE).empty() ==
                      (count == 5));
                CHECK(iconBeside(canvas, caption, screen::DAMAGE).empty() ==
                      (count == 1));
            }

            // The words keep the book's Medium, and the caption and parts
            // its Tiny, and none of it overlaps any other
            std::vector<Box> written;
            for (const Call& call : canvas.calls())
            {
                const bool parts = call.kind == CallKind::Spans;
                if ((call.kind == CallKind::Text || parts) &&
                    call.text != "?")
                {
                    CAPTURE(call);
                    CHECK(call.size == (parts || call.text == NEXT_MOVE
                                            ? TextSize::Tiny
                                            : TextSize::Medium));
                    written.push_back(call.box);
                }
            }
            for (const Call& call : canvas.callsOf(CallKind::RoundedBox))
            {
                for (const Box& text : written)
                {
                    if (!holds(call.box, text) && !holds(text, call.box))
                    {
                        CAPTURE(call);
                        CHECK_FALSE(overlap(call.box, text));
                    }
                }
            }
        }
    }
}

TEST_CASE("A Guard move's icon is a shield with a plus, never drawn as the "
          "Guard the enemy has now, and a Trick's is a star")
{
    // The Rock Mimic will settle for 10, and has no Guard yet
    const rules::Catalog& catalog = realData().catalog;
    const rules::Fight fight(catalog, setupWith(copies("brace", 10),
                                                {"rock_mimic"}));
    CardTable on(catalog);
    const RecordingCanvas canvas = drawnAt(on, fight);
    const Box enemy = table::enemyBoxes(1)[0];
    const Box words = textIn(canvas, "Guard 10", enemy).box;
    CHECK_FALSE(iconBeside(canvas, words, screen::GUARD).empty());

    // The Guard it has now is a shield of lines, and the one it will gain
    // is filled, with no line
    RecordingCanvas next;
    table::drawMoveIcon(next, table::MoveIcon::Guard, {100, 100, 24, 24},
                        screen::GUARD);
    REQUIRE_FALSE(next.calls().empty());
    for (const Call& call : next.calls())
    {
        CAPTURE(call);
        CHECK(call.kind != CallKind::Line);
    }

    // The Gas Pocket always swells first
    const rules::Fight trick(catalog, setupWith(copies("brace", 10),
                                                {"gas_pocket"}));
    const RecordingCanvas star = drawnAt(on, trick);
    const Box swell = textIn(star, "Trick", enemy).box;
    CHECK(iconBeside(star, swell, screen::TRICK).size() >= 2);
}

TEST_CASE("In the Dark, the bubble says \"Hidden\", with a ring and a "
          "question mark beside it, and nothing of the move")
{
    const rules::Catalog& catalog = realData().catalog;
    rules::FightSetup setup = setupWith(copies("brace", 10),
                                        {"pale_crawler"});
    setup.light = 0;
    const rules::Fight fight(catalog, setup);
    CardTable on(catalog);
    const RecordingCanvas canvas = drawnAt(on, fight);
    const Box enemy = table::enemyBoxes(1)[0];
    const Box words = textIn(canvas, "Hidden", enemy).box;
    const std::vector<Box> ring =
        iconBeside(canvas, words, screen::HIDDEN);
    REQUIRE(ring.size() == 1);
    const Box mark = textIn(canvas, "?", ring[0]).box;
    CHECK(mark.x >= ring[0].x);
    for (const std::string& text : canvas.textsInside(enemy))
    {
        CAPTURE(text);
        CHECK(text.find("Attack") == std::string::npos);
        CHECK(text.find("Bite") == std::string::npos);
    }
}

TEST_CASE("While an enemy makes its move, its bubble says \"Now\", edged "
          "whole in the move's color, and once it's made, \"Done\"")
{
    const rules::Catalog& catalog = realData().catalog;
    rules::Fight fight(catalog, setupWith(copies("brace", 10),
                                          {"pale_crawler"}));
    CardTable on(catalog);
    on.update(fight, 0);
    const std::size_t before = fight.events().size();
    choose(fight, rules::Choice::endTurn());
    on.update(fight, START);
    const Box enemy = table::enemyBoxes(1)[0];

    // As its Bite comes, it says "Now", over the move as the lamp showed it
    const table::Ms moved =
        beatOf(fight, before, rules::EventKind::EnemyMoved) + 10;
    RecordingCanvas canvas = drawnAt(on, fight, moved);
    REQUIRE(on.playing());
    const Box caption = textIn(canvas, NOW, enemy).box;
    const Box words = textIn(canvas, "Attack 6", enemy).box;
    CHECK(caption.y + caption.height <= words.y);
    CHECK(canvas.callsWithText(NEXT_MOVE).empty());
    const Call bubble = bubbleAround(canvas, caption, enemy);
    CHECK(bubble.thickness > 0);
    CHECK(sameColor(bubble.edge, screen::DAMAGE));
    CHECK_FALSE(iconBeside(canvas, words, screen::DAMAGE).empty());

    // and while its blow lands too
    const table::Ms hit =
        beatOf(fight, before, rules::EventKind::Damaged) + 10;
    canvas = drawnAt(on, fight, hit);
    textIn(canvas, NOW, enemy);

    // Once the caver's turn starts, it's done, with no bubble
    const table::Ms turn =
        beatOf(fight, before, rules::EventKind::TurnStarted) + 10;
    canvas = drawnAt(on, fight, turn);
    REQUIRE(on.playing());
    const Box done = textIn(canvas, "Done", enemy).box;
    CHECK(canvas.callsWithText(NOW).empty());
    for (const Call& call : canvas.callsOf(CallKind::RoundedBox))
    {
        CAPTURE(call);
        CHECK_FALSE(holds(call.box, done));
    }

    // and once it's all played out, its next move is next again
    canvas = drawnAt(on, fight, START + 60000);
    REQUIRE_FALSE(on.playing());
    textIn(canvas, NEXT_MOVE, enemy);
    textIn(canvas, "Attack 6", enemy);
}

TEST_CASE("Enemies called in while the enemies move say they won't act, "
          "with a pause beside the words")
{
    // The Swarm Mother calls two Drip Bats on her third turn
    const rules::Catalog& catalog = realData().catalog;
    rules::Fight fight(catalog, setupWith(copies("brace", 10),
                                          {"swarm_mother"}));
    choose(fight, rules::Choice::endTurn());
    choose(fight, rules::Choice::endTurn());
    CardTable on(catalog);
    on.update(fight, 0);
    const std::size_t before = fight.events().size();
    choose(fight, rules::Choice::endTurn());
    on.update(fight, START);
    const std::vector<Box> boxes = table::enemyBoxes(3);

    // As the second lands, the Swarm Mother, who called them, is still
    // making her move
    const table::Ms called =
        beatOf(fight, before, rules::EventKind::Arrived, true) + 10;
    RecordingCanvas canvas = drawnAt(on, fight, called);
    REQUIRE(on.playing());
    textIn(canvas, NOW, boxes[0]);

    // and once they've landed, each says it won't act
    const table::Ms landed =
        called + table::timingOf(rules::EventKind::Arrived).length;
    canvas = drawnAt(on, fight, landed);
    REQUIRE(on.playing());
    for (const std::size_t place : {std::size_t{1}, std::size_t{2}})
    {
        CAPTURE(place);
        const Box words = textIn(canvas, "Won't act", boxes[place]).box;
        CHECK(iconBeside(canvas, words, screen::HIDDEN).size() == 2);
    }
}
