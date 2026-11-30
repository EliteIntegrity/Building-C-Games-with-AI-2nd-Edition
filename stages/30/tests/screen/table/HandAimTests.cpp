// Our own tests of a card from the fanned hand aimed at an enemy, from
// Chapter 28, where the fan meets Part 5's review: a card picked up where
// it's drawn turned, by a click, a drag or a touch, lights and hits the
// enemy drawn where it's aimed, as the enemies stand and once one has
// fallen while a choice plays out, and a card flying into the fan is
// picked up only once it's there; and from Part 6's review, a wide figure
// over a narrow neighbor's slot
#include <algorithm>   // std::max, for the later of two beats
#include <cstddef>     // std::size_t, for places among the events
#include <string>      // std::string, for a picture's name
#include <utility>     // std::pair, for the points and whom they hit
#include <vector>      // std::vector, for the figures and the targets
#include "doctest/doctest.h"
#include "rules/Fight.h"
#include "screen/Palette.h"
#include "screen/table/CardTable.h"
#include "screen/table/TableLayout.h"
#include "screen/table/Timings.h"
#include "FanHelpers.h"
#include "../../contracts/PictureFiles.h"
#include "../../contracts/RecordingCanvas.h"
#include "../../contracts/TestHelpers.h"

using namespace screen::draw;
using screen::table::CardTable;
using Asked = CardTable::Asked;
namespace table = screen::table;

namespace
{

// A time for the tests to start at
constexpr table::Ms START = 1000;

// The picture every Drip Bat's figure is drawn with
const std::string BAT = "enemies/drip_bat";

// The ways a card is aimed: a mouse's click on the card and another on the
// enemy; a drag from the card to the enemy; and a finger's tap on each, as
// SDL makes one of a finger, the pointer moving there first, and as the
// game tells the table that the pointer left once the finger lifts
enum class Aim
{
    Click,
    Drag,
    Touch,
};

// The name of a way of aiming, for a failed check
const char* nameOf(Aim aim)
{
    switch (aim)
    {
    case Aim::Click:
        return "a click";
    case Aim::Drag:
        return "a drag";
    case Aim::Touch:
        return "a touch";
    }
    return "";
}

// A point near the top left corner of the first card of a hand of five,
// where it's drawn turned in the fan: outside its upright box, under no
// other card, and below the hand's top
Point turnedCorner()
{
    const Box first = table::cardBox(0, 5, false);
    const int turn = table::cardTurn(0, 5);
    double x = 0;
    double y = 0;
    land(first, turn, -first.width / 2.0 + 6, -first.height / 2.0 + 6, x,
         y);
    const Point corner = {static_cast<int>(x), static_cast<int>(y)};
    REQUIRE(turn != 0);
    REQUIRE_FALSE(first.contains(corner));
    REQUIRE(covers(first, turn, corner.x + 0.5, corner.y + 0.5));
    REQUIRE_FALSE(othersCover(0, 5, corner.x + 0.5, corner.y + 0.5));
    REQUIRE(corner.y >= table::HAND_TOP);
    return corner;
}

// The table drawn at this time, on a recording canvas with every picture
RecordingCanvas drawnAt(CardTable& on, const rules::Fight& fight,
                        table::Ms now)
{
    RecordingCanvas canvas;
    giveEveryPicture(canvas);
    on.draw(canvas, fight, "", now);
    return canvas;
}

// The boxes the Drip Bats' figures are drawn in, from the left
std::vector<Box> batsDrawn(const RecordingCanvas& canvas)
{
    std::vector<Box> figures;
    for (const Call& call : canvas.callsOfPicture(BAT))
    {
        figures.push_back(call.drawn);
    }
    return figures;
}

// Whether one box holds another whole
bool holds(const Box& outer, const Box& inner)
{
    return inner.x >= outer.x && inner.y >= outer.y &&
           inner.x + inner.width <= outer.x + outer.width &&
           inner.y + inner.height <= outer.y + outer.height;
}

// The outlines drawn in the lamp's color, at least 3 units thick, that
// hold this box whole, as the enemy a card is aimed at is lit all round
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

// Picks up the card at this point, one way, and brings the pointer to the
// enemy at that point, from this time on: a click on the card, then the
// mouse moved there; a press on the card dragged there; or a tap on the
// card, then the next finger coming down there, which SDL moves the
// pointer to first
void pickAndPoint(CardTable& on, const rules::Fight& fight, Aim aim,
                  Point card, Point enemy, table::Ms now)
{
    on.point(card, fight, now);
    on.press(card, fight, now);
    if (aim == Aim::Drag)
    {
        on.point({card.x, card.y - 40}, fight, now + 10);
    }
    else
    {
        CHECK(on.release(card, fight, now + 10) == Asked{});
        if (aim == Aim::Touch)
        {
            on.leave();
        }
    }
    on.point(enemy, fight, now + 20);
}

// Lets the card picked up go at the enemy at this point, as the way it was
// aimed does, at this time, and what that asks: a click there, the drag
// let go there, or a tap there, which leaves as the finger lifts
Asked letGo(CardTable& on, const rules::Fight& fight, Aim aim, Point enemy,
            table::Ms now)
{
    if (aim == Aim::Drag)
    {
        return on.release(enemy, fight, now);
    }
    on.press(enemy, fight, now);
    const Asked asked = on.release(enemy, fight, now + 10);
    if (aim == Aim::Touch)
    {
        on.leave();
    }
    return asked;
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

// Three Drip Bats, the left one at 1 health, against a hand of Pick
// Swings, with a Tally Stick, whose draw as an enemy dies comes after its
// fall, as Part 5's review set the fallen enemy's case up
rules::Fight threeBats()
{
    rules::FightSetup setup = setupWith(
        copies("pick_swing", 10), {"drip_bat", "drip_bat", "drip_bat"});
    setup.finds = {"tally_stick"};
    rules::Fight fight(realData().catalog, setup);
    choose(fight, rules::Choice::setHealth(1, 0));
    return fight;
}

}

TEST_CASE("A card picked up where the fan turns it, by a click, a drag or "
          "a touch, lights and hits the enemy drawn where it's aimed")
{
    const Point corner = turnedCorner();
    for (const Aim aim : {Aim::Click, Aim::Drag, Aim::Touch})
    {
        for (std::size_t target = 0; target < 3; ++target)
        {
            CAPTURE(nameOf(aim));
            CAPTURE(target);
            const rules::Fight fight = threeBats();
            CardTable on(realData().catalog);
            on.update(fight, START);
            const std::vector<Box> bats = batsDrawn(drawnAt(on, fight, START));
            REQUIRE(bats.size() == 3);

            // Aimed at the left of the bat's figure, as it's drawn
            const Box& bat = bats[target];
            const Point at = {bat.x + 10, bat.y + bat.height / 2};
            pickAndPoint(on, fight, aim, corner, at, START + 100);
            const RecordingCanvas canvas = drawnAt(on, fight, START + 120);
            for (std::size_t other = 0; other < 3; ++other)
            {
                CAPTURE(other);
                CHECK((litAround(canvas, bats[other]) > 0) ==
                      (other == target));
            }
            CHECK(letGo(on, fight, aim, at, START + 140) ==
                  Asked{Asked::Kind::Choose,
                        rules::Choice::play(0, static_cast<int>(target))});
        }
    }
}

TEST_CASE("Once an enemy has fallen while a choice plays out, a card picked "
          "up where the fan turns it, by a click, a drag or a touch, lights "
          "and hits the enemy drawn where it's aimed, where another stood")
{
    const Point corner = turnedCorner();
    for (const Aim aim : {Aim::Click, Aim::Drag, Aim::Touch})
    {
        for (std::size_t target = 0; target < 2; ++target)
        {
            CAPTURE(nameOf(aim));
            CAPTURE(target);

            // The left bat killed, and the playing out run on until its
            // fall is over and the Tally Stick's draw has begun
            rules::Fight fight = threeBats();
            CardTable on(realData().catalog);
            on.update(fight, 0);
            const std::size_t before = fight.events().size();
            choose(fight, rules::Choice::play(0, 0));
            on.update(fight, START);
            const table::Ms fallen =
                beatOf(fight, before, rules::EventKind::Died) +
                table::timingOf(rules::EventKind::Died).length;
            const table::Ms drew =
                beatOf(fight, before, rules::EventKind::Drew);
            const table::Ms after = std::max(fallen, drew) + 1;

            // The two left have the row to themselves, while the playing
            // out runs on, each drawn where the fallen bat's place or the
            // middle one's was
            const std::vector<Box> bats = batsDrawn(drawnAt(on, fight, after));
            REQUIRE(on.playing());
            REQUIRE(bats.size() == 2);
            const std::vector<Box> three = table::enemyBoxes(3);
            const Box& bat = bats[target];
            const Point at = {bat.x + 10, bat.y + bat.height / 2};
            REQUIRE(three[target].contains(at));

            // The card the fan turns at its corner, aimed there, lights the
            // bat drawn there, and no other, and hits it
            pickAndPoint(on, fight, aim, corner, at, after);
            const RecordingCanvas canvas = drawnAt(on, fight, after + 20);
            REQUIRE(on.playing());
            for (std::size_t other = 0; other < 2; ++other)
            {
                CAPTURE(other);
                CHECK((litAround(canvas, bats[other]) > 0) ==
                      (other == target));
            }
            CHECK(letGo(on, fight, aim, at, after + 30) ==
                  Asked{Asked::Kind::Choose,
                        rules::Choice::play(
                            0, static_cast<int>(target) + 1)});
            CHECK(on.playing());
        }
    }
}

TEST_CASE("A card flying into the fan can't be picked up from the gap it's "
          "flying to, but only once it's arrived and is drawn there")
{
    for (const bool arrived : {false, true})
    {
        CAPTURE(arrived);

        // The left bat killed, and the Tally Stick's card, the last of
        // five, flying to its place, or there
        rules::Fight fight = threeBats();
        CardTable on(realData().catalog);
        on.update(fight, 0);
        const std::size_t before = fight.events().size();
        choose(fight, rules::Choice::play(0, 0));
        on.update(fight, START);
        const table::Ms drew = beatOf(fight, before, rules::EventKind::Drew);
        const table::Ms now =
            arrived ? drew + table::timingOf(rules::EventKind::Drew).length
                    : drew + 1;
        const Box place = table::cardBox(4, 5, false);
        const Point middle = table::middleOf(place);
        REQUIRE_FALSE(othersCover(4, 5, middle.x + 0.5, middle.y + 0.5));
        const RecordingCanvas canvas = drawnAt(on, fight, now);
        bool drawnThere = false;
        for (const Call& call : canvas.callsOf(CallKind::FillBox))
        {
            drawnThere = drawnThere || call.box == place;
        }
        REQUIRE(drawnThere == arrived);
        const std::vector<Box> bats = batsDrawn(canvas);
        REQUIRE(bats.size() == 2);

        // A tap there picks it up only once it's drawn there, so a tap on
        // a bat then plays it, and before that asks nothing
        const Point bat = table::middleOf(bats[0]);
        pickAndPoint(on, fight, Aim::Touch, middle, bat, now);
        const Asked asked = letGo(on, fight, Aim::Touch, bat, now + 30);
        if (arrived)
        {
            CHECK(asked == Asked{Asked::Kind::Choose,
                                 rules::Choice::play(4, 1)});
        }
        else
        {
            CHECK(asked == Asked{});
        }
    }
}

TEST_CASE("From Part 6's review, a click on a wide figure where it reaches "
          "over its narrow neighbor's empty slot hits the wide one, and one "
          "in the gaps hits the slot's own")
{
    // The Unlit and four Drip Bats, a full row, the Unlit's painting wider
    // than its slot, reaching over the first bat's
    const std::vector<std::string> row = {"unlit", "drip_bat", "drip_bat",
                                          "drip_bat", "drip_bat"};
    std::vector<table::EnemyParts> parts;
    for (std::size_t at = 0; at < row.size(); ++at)
    {
        parts.push_back(table::enemyParts(row, at, {}));
    }

    // The points of the first bat's slot outside its own figure: those in
    // the Unlit's figure, and those in no other's figure or slot
    const auto others = [&parts](Point point, bool figures)
    {
        for (std::size_t at = 0; at < parts.size(); ++at)
        {
            if (at != 1 && (figures ? parts[at].figure : parts[at].box)
                               .contains(point))
            {
                return true;
            }
        }
        return false;
    };
    const table::EnemyParts& bat = parts[1];
    std::vector<Point> over;
    std::vector<Point> gap;
    for (int x = bat.box.x; x < bat.box.x + bat.box.width; ++x)
    {
        for (int y = bat.box.y; y < bat.box.y + bat.box.height; y += 7)
        {
            const Point point = {x, y};
            if (bat.figure.contains(point))
            {
                continue;
            }
            if (parts[0].figure.contains(point))
            {
                over.push_back(point);
            }
            else if (!others(point, true) && !others(point, false))
            {
                gap.push_back(point);
            }
        }
    }
    REQUIRE_FALSE(over.empty());
    REQUIRE_FALSE(gap.empty());

    rules::FightSetup setup =
        setupWith(copies("pick_swing", 10),
                  {"unlit", "drip_bat", "drip_bat", "drip_bat", "drip_bat"});
    const rules::Fight fight(realData().catalog, setup);
    REQUIRE(fight.view().enemies.size() == 5);
    const Point card = turnedCorner();
    for (const auto& [points, target] :
         {std::pair{over, 0}, std::pair{gap, 1}})
    {
        for (const Point& at :
             {points.front(), points[points.size() / 2], points.back()})
        {
            CAPTURE(at.x);
            CAPTURE(at.y);
            CardTable on(realData().catalog);
            on.update(fight, START);
            pickAndPoint(on, fight, Aim::Click, card, at, START + 100);
            CHECK(letGo(on, fight, Aim::Click, at, START + 140) ==
                  Asked{Asked::Kind::Choose,
                        rules::Choice::play(0, target)});
        }
    }
}