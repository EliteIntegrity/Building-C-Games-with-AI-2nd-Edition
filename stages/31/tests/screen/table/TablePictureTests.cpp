// Our own tests of the card table's pictures, from Chapter 21, drawn on the
// recording canvas given every picture in the list, so each is drawn at
// its own shape: the fight's cave behind everything, the caver at the left
// and the enemies standing on the floor, every card's picture in a box of
// its shape, and each blow crossing the table before its hit lands, from
// playtest 4 drawn as the kind of blow it is. From the look survey, each
// creature is drawn at its own size, in one row, the fliers above the floor
#include <algorithm>   // std::min, std::max and std::sort, for where lines
                       // reach and figures stand
#include <cstddef>     // std::size_t, for places among the events
#include <string>      // std::string, for pictures' names
#include <utility>     // std::pair, for where lines reach
#include <vector>      // std::vector, for calls and events
#include "doctest/doctest.h"
#include "rules/Fight.h"
#include "screen/Palette.h"
#include "screen/Pictures.h"
#include "screen/table/Blows.h"
#include "screen/table/CardTable.h"
#include "screen/table/Cards.h"
#include "screen/table/CreatureSizes.h"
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

// From playtest 4: the lines drawn in this color, whatever their alpha,
// which for the lamp's color are only the caver's blows, and for damage's,
// once the enemy has moved, only its blows
std::vector<Call> linesIn(const RecordingCanvas& canvas, Color color)
{
    std::vector<Call> found;
    for (const Call& call : canvas.callsOf(CallKind::Line))
    {
        if (call.color.r == color.r && call.color.g == color.g &&
            call.color.b == color.b)
        {
            found.push_back(call);
        }
    }
    return found;
}

// The left and right of every line among these, from their ends
std::pair<int, int> spanOf(const std::vector<Call>& lines)
{
    int left = SCREEN_WIDTH;
    int right = 0;
    for (const Call& line : lines)
    {
        left = std::min({left, line.from.x, line.to.x});
        right = std::max({right, line.from.x, line.to.x});
    }
    return {left, right};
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

    // Each enemy is square, as its picture is, and from the look survey at
    // its own size: the Crawler stands on the floor, and the bat, smaller,
    // flies above it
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
        CHECK(call.box.x > SCREEN_WIDTH / 3);
        CHECK(call.place < lights[0].place);
    }
    CHECK(crawler[0].box.y + crawler[0].box.height == table::FLOOR);
    CHECK(bat[0].box.y + bat[0].box.height ==
          table::FLOOR - table::FLIGHT);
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

TEST_CASE("From the look survey, up to five enemies stand in one row on the "
          "floor, each at its own size, and the fliers above it")
{
    // The Swarm Mother and four Drip Bats, the most a fight has
    const rules::Catalog& catalog = realData().catalog;
    const rules::Fight fight(
        catalog, setupWith(SWINGS, {"swarm_mother", "drip_bat", "drip_bat",
                                    "drip_bat", "drip_bat"}));
    CardTable on(catalog);
    const RecordingCanvas canvas = drawnWithPictures(on, fight);
    const std::vector<Call> mother =
        canvas.callsOfPicture("enemies/swarm_mother");
    const std::vector<Call> bats = canvas.callsOfPicture("enemies/drip_bat");
    REQUIRE(mother.size() == 1);
    REQUIRE(bats.size() == 4);
    const Box caver = canvas.callsOfPicture("caver")[0].box;

    // She stands on the floor, bigger than the caver, and each bat flies
    // above it, smaller than she is, in one row from left to right
    const Box& she = mother[0].box;
    CHECK(she.y + she.height == table::FLOOR);
    CHECK(she.height > caver.height);
    std::vector<Box> all = {she};
    for (const Call& bat : bats)
    {
        CAPTURE(bat);
        CHECK(bat.box.width == bat.box.height);
        CHECK(bat.box.width < she.width);
        CHECK(bat.box.y + bat.box.height == table::FLOOR - table::FLIGHT);
        CHECK(table::middleOf(bat.box).x > table::middleOf(all.back()).x);
        all.push_back(bat.box);
    }

    // and none hides another
    for (std::size_t one = 0; one < all.size(); ++one)
    {
        for (std::size_t other = one + 1; other < all.size(); ++other)
        {
            CHECK(all[one].x + all[one].width <= all[other].x);
        }
    }
}

TEST_CASE("From the look survey, when the row is crowded, every second "
          "creature steps back and shrinks a little, so none hides another")
{
    // Five Deep Wardens, each too big for a fifth of the row
    const rules::Catalog& catalog = realData().catalog;
    const rules::Fight fight(
        catalog, setupWith(SWINGS, std::vector<std::string>(
                                       5, "deep_warden")));
    CardTable on(catalog);
    const RecordingCanvas canvas = drawnWithPictures(on, fight);
    std::vector<Box> wardens;
    for (const Call& call : canvas.callsOfPicture("enemies/deep_warden"))
    {
        wardens.push_back(call.box);
    }
    REQUIRE(wardens.size() == 5);
    std::sort(wardens.begin(), wardens.end(),
              [](const Box& a, const Box& b) { return a.x < b.x; });

    // The first, third and fifth stand on the floor, and the others further
    // back, higher up and smaller
    for (std::size_t place = 0; place < wardens.size(); ++place)
    {
        CAPTURE(place);
        const Box& warden = wardens[place];
        const int feet = warden.y + warden.height;
        if (place % 2 == 0)
        {
            CHECK(feet == table::FLOOR);
            CHECK(warden.width == wardens[0].width);
        }
        else
        {
            CHECK(feet < table::FLOOR);
            CHECK(warden.width < wardens[0].width);
        }
        if (place > 0)
        {
            const Box& before = wardens[place - 1];
            CHECK(before.x + before.width <= warden.x);
        }
    }
}

TEST_CASE("From the look survey, every creature in the data has a size of "
          "its own, The Unlit the largest")
{
    const rules::Catalog& catalog = realData().catalog;
    int largest = 0;
    for (const auto& [id, def] : catalog.enemies)
    {
        CAPTURE(id);
        CHECK(table::hasOwnSize(id));
        CHECK(table::creatureHeight(id) > 0);
        CHECK(table::creatureHeight(id) <= 1000);
        largest = std::max(largest, table::creatureSide(id));
    }
    CHECK(table::creatureSide("unlit") == largest);
    CHECK(table::creatureSide("drip_bat") <
          table::creatureSide("swarm_mother"));
    CHECK(table::creatureFlies("drip_bat"));
    CHECK(table::creatureFlies("wick_moth"));
    CHECK_FALSE(table::creatureFlies("pale_crawler"));
    CHECK_FALSE(table::hasOwnSize("no_such_creature"));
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

    // From playtest 4: as a Pick Swing's hit comes, the pick swings at the
    // Crawler, in the lamp's color, and the caver lunges after it
    std::size_t before = fight.events().size();
    choose(fight, rules::Choice::play(0, 0));
    on.update(fight, START);
    table::Ms halfway = blowHalfway(fight, before, true);
    RecordingCanvas canvas = drawnWithPictures(on, fight, halfway);
    std::vector<Call> lines = linesIn(canvas, screen::LIGHT);
    REQUIRE_FALSE(lines.empty());
    const Box caver = canvas.callsOfPicture("caver")[0].box;
    const Box crawler = canvas.callsOfPicture("enemies/pale_crawler")[0].box;
    CHECK(caver.x > table::CAVER_BOX.x);
    CHECK(spanOf(lines).first > caver.x + caver.width);
    CHECK(spanOf(lines).first < crawler.x + crawler.width / 2);

    // It leaves its mark as it lands, and once that's gone, nothing
    canvas = drawnWithPictures(on, fight, halfway + table::BLOW / 2 + 10);
    CHECK_FALSE(linesIn(canvas, screen::LIGHT).empty());
    canvas = drawnWithPictures(on, fight,
                               halfway + table::BLOW / 2 + table::IMPACT);
    CHECK(linesIn(canvas, screen::LIGHT).empty());

    // The Crawler's Bite closes on the caver as the turn ends, in the color
    // of damage, and not on its way across
    canvas = drawnWithPictures(on, fight, START + 60000);
    before = fight.events().size();
    choose(fight, rules::Choice::endTurn());
    on.update(fight, START);
    halfway = blowHalfway(fight, before, false);
    canvas = drawnWithPictures(on, fight, halfway);
    lines = linesIn(canvas, screen::DAMAGE);
    REQUIRE_FALSE(lines.empty());
    const Box bitten = canvas.callsOfPicture("caver")[0].box;
    CHECK(spanOf(lines).first > bitten.x - 40);
    CHECK(spanOf(lines).second < bitten.x + bitten.width + 40);
}

TEST_CASE("From playtest 4, each attack strikes its own kind of blow, from "
          "its card or its move")
{
    using table::BlowKind;
    CHECK(table::cardBlow("pick_swing") == BlowKind::Swing);
    CHECK(table::cardBlow("heavy_hammer") == BlowKind::Hammer);
    CHECK(table::cardBlow("thrown_rock") == BlowKind::Thrown);
    CHECK(table::cardBlow("knife_in_the_dark") == BlowKind::Stab);
    CHECK(table::cardBlow("blasting_charge") == BlowKind::Blast);
    CHECK(table::moveBlow("pale_crawler", "bite") == BlowKind::Bite);
    CHECK(table::moveBlow("cave_shade", "claw") == BlowKind::Claw);
    CHECK(table::moveBlow("drip_bat", "swoop") == BlowKind::Swoop);
    CHECK(table::moveBlow("tunnel_worm", "crush") == BlowKind::Hammer);
    CHECK(table::moveBlow("pale_listener", "lash") == BlowKind::Lash);
    CHECK(table::moveBlow("pale_listener", "shriek") == BlowKind::Cry);

    // A mended card strikes as its card does, and the same move's id can
    // strike differently for an enemy named for it
    CHECK(table::cardBlow("heavy_hammer_mended") == BlowKind::Hammer);
    CHECK(table::moveBlow("blind_eel", "snap") == BlowKind::Bite);
    CHECK(table::moveBlow("silt_crab", "snap") == BlowKind::Claw);

    // Every kind draws something as it crosses, and as it lands, near the
    // two it's between, and the crossings differ from one another
    const table::BlowPath path = {{340, 330}, {840, 340}, screen::DAMAGE};
    std::vector<std::vector<Call>> drawn;
    for (int kind = 0; kind <= static_cast<int>(BlowKind::Cry); ++kind)
    {
        CAPTURE(kind);
        RecordingCanvas canvas;
        table::drawBlowShape(canvas, static_cast<BlowKind>(kind), path, 700);
        REQUIRE_FALSE(canvas.calls().empty());
        for (const Call& call : canvas.callsOf(CallKind::Line))
        {
            CHECK(std::min(call.from.x, call.to.x) > 140);
            CHECK(std::max(call.from.x, call.to.x) < 1040);
        }
        drawn.push_back(canvas.calls());
        RecordingCanvas mark;
        table::drawBlowMark(mark, static_cast<BlowKind>(kind), path, 300);
        CHECK_FALSE(mark.calls().empty());
    }
    for (std::size_t one = 0; one < drawn.size(); ++one)
    {
        for (std::size_t other = one + 1; other < drawn.size(); ++other)
        {
            CHECK(drawn[one] != drawn[other]);
        }
    }
}
