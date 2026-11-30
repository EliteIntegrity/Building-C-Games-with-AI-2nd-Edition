// Our own tests of the fanned hand on the card table, from Chapter 28, as
// it's pointed at: a press finding a card where it's drawn, turned, the card
// the pointer is on risen upright and whole, and the cards that fly into
// and out of the fan turning as they go
#include <cstddef>     // std::size_t, for places
#include <string>      // std::string, for ids
#include <vector>      // std::vector, for decks and calls
#include "doctest/doctest.h"
#include "rules/Fight.h"
#include "screen/table/CardTable.h"
#include "screen/table/Cards.h"
#include "screen/table/Playback.h"
#include "screen/table/TableLayout.h"
#include "FanHelpers.h"
#include "../../contracts/RecordingCanvas.h"
#include "../../contracts/TestHelpers.h"

using namespace screen::draw;
using screen::table::CardTable;
using Asked = CardTable::Asked;
namespace table = screen::table;

// A hand of two Pick Swings and three Braces, in that order
static const std::vector<std::string> SWINGS_AND_BRACES = {
    "pick_swing", "pick_swing", "brace", "brace", "brace"};

// A time for the tests to start at
constexpr table::Ms START = 1000;

// A tap at this point, as a finger makes one, which leaves as it lifts
static Asked tapAt(CardTable& on, Point at, const rules::Fight& fight,
                   table::Ms now)
{
    on.press(at, fight, now);
    const Asked asked = on.release(at, fight, now + 40);
    on.leave();
    return asked;
}

// A click at this point, as a mouse makes one, pointing there first
static Asked clickAt(CardTable& on, Point at, const rules::Fight& fight,
                     table::Ms now)
{
    on.point(at, fight, now);
    on.press(at, fight, now);
    return on.release(at, fight, now + 40);
}

// The table drawn at this time, on a recording canvas
static RecordingCanvas drawn(CardTable& on, const rules::Fight& fight,
                             table::Ms now = START)
{
    RecordingCanvas canvas;
    on.draw(canvas, fight, "", now);
    return canvas;
}

// The box a card's name is drawn in, when drawCard() draws it in this box,
// from its first line's top to its last's foot, or one with no width if it
// isn't there
static Box nameBox(const Box& box, const std::string& id)
{
    const rules::Catalog& catalog = realData().catalog;
    RecordingCanvas canvas;
    table::drawCard(canvas, box, rules::Card{id, 0}, catalog, true, false);
    const std::vector<Call> lines = nameLines(canvas, *catalog.findCard(id));
    if (lines.empty())
    {
        return Box{};
    }
    const Box& first = lines.front().box;
    const Box& last = lines.back().box;
    return Box{first.x, first.y, first.width,
               last.y + last.height - first.y};
}

TEST_CASE("A press finds a card where it's drawn, turned, by a finger or a "
          "mouse alike")
{
    const rules::Catalog& catalog = realData().catalog;
    const rules::Fight fight(catalog,
                             setupWith(SWINGS_AND_BRACES, {"pale_crawler"}));
    const Box crawler = table::enemyBoxes(1)[0];
    const Point enemy = {crawler.x + crawler.width / 2,
                         crawler.y + crawler.height / 2};

    // A point near the top left corner of the first Pick Swing, turned,
    // outside its upright box and under no other card
    const Box swing = table::cardBox(0, 5, false);
    const int swingTurn = table::cardTurn(0, 5);
    double x = 0;
    double y = 0;
    land(swing, swingTurn, -swing.width / 2.0 + 6, -swing.height / 2.0 + 6,
         x, y);
    const Point corner = {static_cast<int>(x), static_cast<int>(y)};
    REQUIRE_FALSE(swing.contains(corner));
    REQUIRE(covers(swing, swingTurn, corner.x + 0.5, corner.y + 0.5));
    REQUIRE_FALSE(othersCover(0, 5, corner.x + 0.5, corner.y + 0.5));
    for (const bool finger : {true, false})
    {
        CAPTURE(finger);
        CardTable on(catalog);
        on.reset();
        const Asked picked = finger ? tapAt(on, corner, fight, START)
                                    : clickAt(on, corner, fight, START);
        CHECK(picked == Asked{});
        CHECK(tapAt(on, enemy, fight, START + 200) ==
              Asked{Asked::Kind::Choose, rules::Choice::play(0, 0)});
    }

    // A point inside the second Pick Swing's upright box, but outside the
    // card as it's turned, and under no other card, below the hand's top,
    // picks up nothing, so the Crawler then asks nothing
    const Box second = table::cardBox(1, 5, false);
    const int secondTurn = table::cardTurn(1, 5);
    Point outside = {-1, -1};
    for (int down = second.y; down < second.y + second.height; ++down)
    {
        for (int across = second.x; across < second.x + second.width;
             ++across)
        {
            const double px = across + 0.5;
            const double py = down + 0.5;
            if (outside.x < 0 && down >= table::HAND_TOP &&
                !covers(second, secondTurn, px, py) &&
                !othersCover(1, 5, px, py) &&
                !table::enemyBoxes(1)[0].contains({across, down}))
            {
                outside = {across, down};
            }
        }
    }
    REQUIRE(outside.x >= 0);
    CAPTURE(outside);
    for (const bool finger : {true, false})
    {
        CAPTURE(finger);
        CardTable on(catalog);
        on.reset();
        if (finger)
        {
            tapAt(on, outside, fight, START);
        }
        else
        {
            clickAt(on, outside, fight, START);
        }
        CHECK(tapAt(on, enemy, fight, START + 200) == Asked{});
    }
}

TEST_CASE("The card the pointer is on rises upright and whole, stays up "
          "while the pointer is in its place, and falls back once it leaves")
{
    const rules::Catalog& catalog = realData().catalog;
    const rules::Fight fight(catalog,
                             setupWith(SWINGS_AND_BRACES, {"pale_crawler"}));
    CardTable on(catalog);
    on.reset();

    // Where the last Brace's name is drawn at rest, and risen
    const Box rest = table::cardBox(3, 5, false);
    const Box risen = table::cardBox(3, 5, true);
    const Box restName = nameBox(rest, "brace");
    const Box risenName = nameBox(risen, "brace");
    REQUIRE(restName != risenName);
    CHECK(risen.x >= 0);
    CHECK(risen.y >= 0);
    CHECK(risen.x + risen.width <= SCREEN_WIDTH);
    CHECK(risen.y + risen.height <= SCREEN_HEIGHT);
    CHECK(risen.y < table::HAND_TOP);
    const auto namedAt = [](const RecordingCanvas& canvas, const Box& box)
    {
        bool found = false;
        for (const Call& call : canvas.callsWithText("Brace"))
        {
            found = found || call.box == box;
        }
        return found;
    };
    CHECK(namedAt(drawn(on, fight), restName));
    CHECK_FALSE(namedAt(drawn(on, fight), risenName));

    // Pointed at, it's drawn risen, with every word of it inside its box
    const Point middle = {rest.x + rest.width / 2, rest.y + rest.height / 2};
    on.point(middle, fight, START);
    RecordingCanvas canvas = drawn(on, fight);
    CHECK(namedAt(canvas, risenName));
    CHECK_FALSE(namedAt(canvas, restName));

    // The pointer in its place, below the risen card, keeps it risen, and a
    // click there picks it up, so a click above the hand plays it
    const Point below = {middle.x, risen.y + risen.height + 8};
    REQUIRE(below.y < rest.y + rest.height);
    on.point(below, fight, START + 20);
    on.point(below, fight, START + 40);
    CHECK(namedAt(drawn(on, fight), risenName));
    CHECK(clickAt(on, below, fight, START + 60) == Asked{});
    CHECK(clickAt(on, {700, 460}, fight, START + 200) ==
          Asked{Asked::Kind::Choose,
                rules::Choice::play(3, rules::NO_TARGET)});

    // Once the pointer is on an enemy, or leaves, the cards are at rest
    on.point(middle, fight, START + 300);
    on.point({700, 300}, fight, START + 320);
    CHECK(namedAt(drawn(on, fight), restName));
    on.point(middle, fight, START + 340);
    on.leave();
    CHECK(namedAt(drawn(on, fight), restName));
}

TEST_CASE("A card flies into the fan turning to its place, and out of it "
          "from its place, turned")
{
    const rules::Catalog& catalog = realData().catalog;
    rules::Fight fight(catalog,
                       setupWith(SWINGS_AND_BRACES, {"pale_crawler"}));
    const std::vector<rules::Card> hand = fight.view().hand;
    const table::Shown shown = table::shownOf(fight.view(), fight.events());
    const std::size_t first = fight.events().size();
    choose(fight, rules::Choice::endTurn());
    table::Playback playback;
    playback.start(shown, fight.events(), first, fight.view(), START);
    table::Ms now = START;
    std::size_t drawnSoFar = 0;
    bool discarded = false;
    while (playback.playing() && now < START + 600000)
    {
        now += 10;
        playback.advance(now);
    }
    for (const table::Beat& beat : playback.beats())
    {
        if (beat.event.kind == rules::EventKind::Discarded && !discarded)
        {
            // The first card discarded at the turn's end leaves from its
            // place in the hand of five
            discarded = true;
            std::size_t place = 0;
            while (place < hand.size() &&
                   hand[place].number != beat.event.card.number)
            {
                ++place;
            }
            REQUIRE(place < hand.size());
            CHECK(beat.turnFrom == table::cardTurn(place, hand.size()));
            CHECK(beat.turnTo == 0);
        }
        if (beat.event.kind == rules::EventKind::Drew && beat.flies)
        {
            // and each card drawn turns to its place, as the last in a hand
            // one card bigger
            CHECK(beat.turnFrom == 0);
            CHECK(beat.turnTo ==
                  table::cardTurn(drawnSoFar, drawnSoFar + 1));
            ++drawnSoFar;
        }
    }
    CHECK(discarded);
    CHECK(drawnSoFar == 5);
}

TEST_CASE("From the look survey's Job 2, no card in the fan, at rest or "
          "risen, reaches End Turn or Undo, in their corner right of the "
          "hand, and a click on a card picked up there puts it back")
{
    // In a hand of any size, no card, risen upright or at rest, turned,
    // reaches either button, so what's drawn over the hand never hides one
    for (const Box& button : {table::END_TURN_BUTTON, table::UNDO_BUTTON})
    {
        CAPTURE(button);
        for (std::size_t count = 1; count <= 10; ++count)
        {
            for (std::size_t place = 0; place < count; ++place)
            {
                CAPTURE(count);
                CAPTURE(place);
                const Box risen = table::cardBox(place, count, true);
                CHECK((risen.x + risen.width <= button.x ||
                       button.x + button.width <= risen.x ||
                       risen.y + risen.height <= button.y ||
                       button.y + button.height <= risen.y));
                const Box rest = table::cardBox(place, count, false);
                const int turn = table::cardTurn(place, count);
                for (int down = button.y; down < button.y + button.height;
                     down += 2)
                {
                    for (int across = button.x;
                         across < button.x + button.width; across += 2)
                    {
                        CHECK_FALSE(
                            table::onCard({across, down}, rest, turn));
                    }
                }
            }
        }
    }

    // A Brace played, so Undo can take it back, leaves four cards, and the
    // last of them, picked up, then clicked, goes back, and takes nothing
    // back, so the Crawler then asks nothing; and Undo takes the Brace back
    const rules::Catalog& catalog = realData().catalog;
    rules::Fight fight(catalog,
                       setupWith(SWINGS_AND_BRACES, {"pale_crawler"}));
    choose(fight, rules::Choice::play(2, rules::NO_TARGET));
    REQUIRE(fight.canTakeBack());
    REQUIRE(fight.view().hand.size() == 4);
    CardTable on(catalog);
    on.reset();
    on.update(fight, START);
    const Box lifted = table::cardBox(3, 4, true);
    const Box undo = table::UNDO_BUTTON;
    const Box rest = table::cardBox(3, 4, false);
    CHECK(clickAt(on, table::middleOf(rest), fight, START + 100) ==
          Asked{});
    CHECK(clickAt(on, table::middleOf(lifted), fight, START + 300) ==
          Asked{});
    const Box crawler = table::enemyBoxes(1)[0];
    CHECK(clickAt(on, table::middleOf(crawler), fight, START + 400) ==
          Asked{});
    CHECK(clickAt(on, {undo.x + undo.width - 10, undo.y + 10}, fight,
                  START + 500) == Asked{Asked::Kind::TakeBack});
}
