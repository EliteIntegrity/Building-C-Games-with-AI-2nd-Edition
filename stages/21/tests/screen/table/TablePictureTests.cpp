// Our own tests of the card table's pictures, from Chapter 21, drawn on the
// recording canvas given every picture in the list, so each is drawn at
// its own shape: the fight's cave behind everything, the caver at the left
// and the enemies standing on the floor, every card's picture in a box of
// its shape, and each blow crossing the table before its hit lands
#include <cstddef>     // std::size_t, for places among the events
#include <string>      // std::string, for pictures' names
#include <vector>      // std::vector, for calls and events
#include "doctest/doctest.h"
#include "rules/Fight.h"
#include "screen/Palette.h"
#include "screen/Pictures.h"
#include "screen/table/CardTable.h"
#include "screen/table/Cards.h"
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

// A hand of Pick Swings, which hit, and Braces, which don't
const std::vector<std::string> SWINGS = {"pick_swing", "pick_swing",
                                         "brace", "brace", "brace"};

// The table drawn at this time, on a recording canvas with every picture
RecordingCanvas drawnWithPictures(CardTable& on, const rules::Fight& fight,
                                  table::Ms now = START)
{
    RecordingCanvas canvas;
    giveEveryPicture(canvas);
    on.draw(canvas, fight, "", now);
    return canvas;
}

// When the first blow among the events from this one on, at or from the
// caver, crosses halfway, if they were played out from START
table::Ms blowHalfway(const rules::Fight& fight, std::size_t from,
                      bool byHero)
{
    table::Ms at = START;
    const std::vector<rules::Event>& events = fight.events();
    for (std::size_t place = from; place < events.size(); ++place)
    {
        const rules::Event& event = events[place];
        if (table::isBlow(event) &&
            (byHero ? event.by == rules::HERO : event.who == rules::HERO))
        {
            return at - table::BLOW / 2;
        }
        at += table::timingOf(event.kind).gap;
    }
    FAIL("no such blow");
    return at;
}

// The streaks drawn: the blows' widest lines, which nothing else draws
std::vector<Call> streaks(const RecordingCanvas& canvas)
{
    std::vector<Call> found;
    for (const Call& call : canvas.callsOf(CallKind::Line))
    {
        if (call.thickness == 14)
        {
            found.push_back(call);
        }
    }
    return found;
}

}

TEST_CASE("The card table paints its cave behind everything, the caver at "
          "the left and the enemies on the floor, as the lamp lights them")
{
    const rules::Catalog& catalog = realData().catalog;
    const rules::Fight fight(catalog,
                             setupWith(SWINGS, {"drip_bat", "pale_crawler"}));
    CardTable on(catalog);
    on.setCave(screen::cavePicture(rules::Zone::Deep, false));
    const RecordingCanvas canvas = drawnWithPictures(on, fight);
    const std::vector<Call> lights = canvas.callsOf(CallKind::Light);
    REQUIRE(lights.size() == 1);

    // The cave fills the screen, under everything the lamp lights
    const std::vector<Call> cave = canvas.callsOfPicture("caves/deep");
    REQUIRE(cave.size() == 1);
    CHECK(cave[0].drawn == SCREEN);
    CHECK(cave[0].place < lights[0].place);

    // The caver stands on the floor at the left, its box its own shape
    const std::vector<Call> caver = canvas.callsOfPicture("caver");
    REQUIRE(caver.size() == 1);
    CHECK(caver[0].drawn == caver[0].box);
    CHECK(caver[0].drawn == table::CAVER_BOX);
    CHECK(caver[0].drawn.y + caver[0].drawn.height == table::FLOOR);
    CHECK(caver[0].drawn.x + caver[0].drawn.width <
          SCREEN_WIDTH / 3);
    CHECK(caver[0].place > cave[0].place);
    CHECK(caver[0].place < lights[0].place);

    // Each enemy stands on the floor, square, as its picture is, and
    // bigger the more health it has
    const std::vector<Call> bat = canvas.callsOfPicture("enemies/drip_bat");
    const std::vector<Call> crawler =
        canvas.callsOfPicture("enemies/pale_crawler");
    REQUIRE(bat.size() == 1);
    REQUIRE(crawler.size() == 1);
    for (const Call& call : {bat[0], crawler[0]})
    {
        CAPTURE(call);
        CHECK(call.drawn == call.box);
        CHECK(call.box.width == call.box.height);
        CHECK(call.box.y + call.box.height == table::FLOOR);
        CHECK(call.box.x > SCREEN_WIDTH / 3);
        CHECK(call.place < lights[0].place);
    }
    CHECK(bat[0].box.width < crawler[0].box.width);

    // The numbers and words are drawn after the lamplight, so it never
    // darkens them
    for (const CallKind kind : {CallKind::Text, CallKind::Spans})
    {
        for (const Call& call : canvas.callsOf(kind))
        {
            CHECK(call.place > lights[0].place);
        }
    }
}

TEST_CASE("Every card in the hand shows its picture in a box of its shape, "
          "a mended card its card's")
{
    const rules::Catalog& catalog = realData().catalog;
    const Box box = table::cardBox(0, 5, false);
    for (const auto& [id, def] : catalog.cards)
    {
        CAPTURE(id);
        RecordingCanvas canvas;
        giveEveryPicture(canvas);
        table::drawCard(canvas, box, rules::Card{id, 0}, catalog, true,
                        false);
        const std::vector<Call> pictures = canvas.callsOf(CallKind::Picture);
        REQUIRE(pictures.size() == 1);
        const Call& picture = pictures[0];
        CHECK(picture.text == screen::cardPicture(catalog, id));
        CHECK_FALSE(picture.missing);

        // Of its shape, so it fills it, and as wide as the card allows
        CHECK(picture.drawn == picture.box);
        CHECK(picture.box.width * 3 == picture.box.height * 4);
        CHECK(picture.box.width >= box.width - 10);
        CHECK(picture.box.x >= box.x);
        CHECK(picture.box.x + picture.box.width <= box.x + box.width);
        CHECK(picture.box.y >= box.y);
    }
}

TEST_CASE("The caver's blow crosses the table to the enemy before it lands, "
          "and the enemy's crosses back")
{
    const rules::Catalog& catalog = realData().catalog;
    rules::Fight fight(catalog, setupWith(SWINGS, {"pale_crawler"}));
    CardTable on(catalog);
    on.update(fight, 0);

    // As a Pick Swing's hit comes, a streak crosses from the caver toward
    // the Crawler, and the caver lunges after it
    std::size_t before = fight.events().size();
    choose(fight, rules::Choice::play(0, 0));
    on.update(fight, START);
    table::Ms halfway = blowHalfway(fight, before, true);
    RecordingCanvas canvas = drawnWithPictures(on, fight, halfway);
    std::vector<Call> lines = streaks(canvas);
    REQUIRE(lines.size() == 1);
    const Box caver = canvas.callsOfPicture("caver")[0].box;
    const Box crawler = canvas.callsOfPicture("enemies/pale_crawler")[0].box;
    CHECK(caver.x > table::CAVER_BOX.x);
    CHECK(lines[0].from.x < lines[0].to.x);
    CHECK(lines[0].to.x > caver.x + caver.width);
    CHECK(lines[0].to.x < crawler.x + crawler.width / 2);

    // Once it's landed, there's no streak
    canvas = drawnWithPictures(on, fight, halfway + table::BLOW);
    CHECK(streaks(canvas).empty());

    // The Crawler's Bite crosses the other way as the turn ends
    canvas = drawnWithPictures(on, fight, START + 60000);
    before = fight.events().size();
    choose(fight, rules::Choice::endTurn());
    on.update(fight, START);
    halfway = blowHalfway(fight, before, false);
    canvas = drawnWithPictures(on, fight, halfway);
    lines = streaks(canvas);
    REQUIRE(lines.size() == 1);
    CHECK(lines[0].from.x > lines[0].to.x);
    CHECK(lines[0].color.r == screen::DAMAGE.r);
}
