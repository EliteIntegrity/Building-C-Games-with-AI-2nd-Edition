// Our own tests of the fanned hand on the card table, from Chapter 28: each
// card turned as the fan's arc turns where it rests, lower toward the ends,
// closer together as the hand grows, so a full hand fits, every card's
// name showing, and on the recording canvas, each card drawn turned at
// rest and upright once it's risen or picked up
#include <cstddef>     // std::size_t, for counts and places
#include <string>      // std::string, for a name's words
#include <vector>      // std::vector, for the names and the turns
#include "doctest/doctest.h"
#include "rules/Fight.h"
#include "screen/table/CardTable.h"
#include "screen/table/Cards.h"
#include "screen/table/TableLayout.h"
#include "FanHelpers.h"
#include "../../contracts/RecordingCanvas.h"
#include "../../contracts/TestHelpers.h"

using namespace screen::draw;
namespace table = screen::table;

// The most cards a hand holds in these tests, more than the bot's hands
// held in its first 40 runs, 8 at most; the most whose names all show
// their start; and the most whose names all show whole
constexpr std::size_t FULL_HAND = 12;
constexpr std::size_t NAMES_START = 10;
constexpr std::size_t NAMES_WHOLE = 6;

// A line of a card's name, as drawCard() draws it in a box at the hand's
// card size with its top left corner at 0, 0: its words, its box, how wide
// its words are, and how wide their first three characters
struct NameLine
{
    std::string text;
    Box box;
    int wide = 0;
    int start = 0;
};

// The lines of every card's name in the catalog, each card's in order
static std::vector<std::vector<NameLine>> everyName()
{
    const rules::Catalog& catalog = realData().catalog;
    std::vector<std::vector<NameLine>> names;
    for (const auto& [id, def] : catalog.cards)
    {
        RecordingCanvas canvas;
        table::drawCard(canvas, {0, 0, table::CARD_WIDTH, table::CARD_HEIGHT},
                        rules::Card{id, 0}, catalog, true, false);
        std::vector<NameLine> lines;
        for (const Call& call : nameLines(canvas, def))
        {
            lines.push_back(
                {call.text, call.box,
                 canvas.lineWidth(call.text, call.size, call.weight),
                 canvas.lineWidth(call.text.substr(0, 3), call.size,
                                  call.weight)});
        }
        REQUIRE_FALSE(lines.empty());
        names.push_back(lines);
    }
    return names;
}

TEST_CASE("The hand is a fan: the middle card upright, each card turned as "
          "the arc turns where it rests, and lower toward the ends")
{
    for (std::size_t count = 1; count <= FULL_HAND; ++count)
    {
        CAPTURE(count);
        for (std::size_t place = 0; place < count; ++place)
        {
            CAPTURE(place);
            const int turn = table::cardTurn(place, count);
            const Box box = table::cardBox(place, count, false);
            CHECK(turn == -table::cardTurn(count - 1 - place, count));
            CHECK(box.y >= table::HAND_TOP);
            if (place == 0)
            {
                continue;
            }

            // Each turns clockwise from the one before, and the ones right
            // of the middle are lower than the one before them, and those
            // left of it higher
            const Box before = table::cardBox(place - 1, count, false);
            CHECK(turn > table::cardTurn(place - 1, count));
            CHECK(box.x > before.x);
            if (2 * place > count - 1)
            {
                CHECK(box.y >= before.y);
            }
            else
            {
                CHECK(box.y <= before.y);
            }
        }
        if (count % 2 == 1)
        {
            CHECK(table::cardTurn(count / 2, count) == 0);
            CHECK(table::cardBox(count / 2, count, false).y ==
                  table::HAND_TOP);
        }
        if (count >= 3)
        {
            CHECK(table::cardBox(0, count, false).y > table::HAND_TOP);
        }
    }
}

TEST_CASE("The fan closes up as the hand grows, so a full hand fits "
          "between the piles, its names above the screen's edge")
{
    // The middles come closer, or stay as close, with each card more
    int step = SCREEN_WIDTH;
    for (std::size_t count = 2; count <= FULL_HAND; ++count)
    {
        const int now = table::cardBox(1, count, false).x -
                        table::cardBox(0, count, false).x;
        CHECK(now <= step);
        step = now;
    }

    // Every corner of every card, turned, is between the piles, and every
    // card's name, the lowest a card's painting leaves it, is on the screen
    const std::vector<std::vector<NameLine>> names = everyName();
    for (std::size_t count = 1; count <= FULL_HAND; ++count)
    {
        CAPTURE(count);
        for (std::size_t place = 0; place < count; ++place)
        {
            CAPTURE(place);
            const Box box = table::cardBox(place, count, false);
            const int turn = table::cardTurn(place, count);
            for (const int side : {-1, 1})
            {
                for (const int end : {-1, 1})
                {
                    double x = 0;
                    double y = 0;
                    land(box, turn, side * box.width / 2.0,
                         end * box.height / 2.0, x, y);
                    CHECK(x >= table::DRAW_PILE.x + table::DRAW_PILE.width);
                    CHECK(x <= table::DISCARD_PILE.x);
                }
            }
            for (const std::vector<NameLine>& lines : names)
            {
                const NameLine& last = lines.back();
                for (const int across : {last.box.x,
                                         last.box.x + last.box.width})
                {
                    double x = 0;
                    double y = 0;
                    land(box, turn, across - box.width / 2.0,
                         last.box.y + last.box.height - box.height / 2.0, x,
                         y);
                    if (y > SCREEN_HEIGHT)
                    {
                        FAIL_CHECK(last.text << " is below the screen");
                    }
                }
            }
        }
    }
}

TEST_CASE("Every card's name shows in the fan: whole in a turn's hand, and "
          "its start in a full one")
{
    // Each name's words, as the recording canvas measures them, in the
    // middle of its banner: none of their corners is under a card further
    // right, in a hand of up to NAMES_WHOLE; and in one of up to
    // NAMES_START, the corners of its first line's first three characters
    // aren't
    const std::vector<std::vector<NameLine>> names = everyName();
    for (std::size_t count = 1; count <= NAMES_START; ++count)
    {
        CAPTURE(count);
        for (std::size_t place = 0; place < count; ++place)
        {
            CAPTURE(place);
            const Box box = table::cardBox(place, count, false);
            const int turn = table::cardTurn(place, count);
            for (const std::vector<NameLine>& lines : names)
            {
                for (const NameLine& line : lines)
                {
                    if (count > NAMES_WHOLE && &line != &lines.front())
                    {
                        continue;
                    }
                    const int shown =
                        count <= NAMES_WHOLE ? line.wide : line.start;
                    const double left =
                        line.box.x + (line.box.width - line.wide) / 2.0;
                    for (const double across : {left, left + shown})
                    {
                        for (const int down : {line.box.y,
                                               line.box.y + line.box.height})
                        {
                            double x = 0;
                            double y = 0;
                            land(box, turn, across - box.width / 2.0,
                                 down - box.height / 2.0, x, y);
                            for (std::size_t later = place + 1;
                                 later < count; ++later)
                            {
                                if (covers(table::cardBox(later, count,
                                                          false),
                                           table::cardTurn(later, count), x,
                                           y))
                                {
                                    FAIL_CHECK(line.text << " is covered");
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}

// The turns of each call drawCard() made for this card, whose frame is
// drawn in this box on this canvas: as many calls as drawing it alone
// makes, from its frame on, or none if no frame is drawn there
static std::vector<std::vector<Turn>> turnsOfCard(
    const RecordingCanvas& canvas, const Box& box, const rules::Card& card)
{
    RecordingCanvas alone;
    table::drawCard(alone, box, card, realData().catalog, true, false);
    const std::vector<Call>& calls = canvas.calls();
    for (std::size_t first = 0; first < calls.size(); ++first)
    {
        if (calls[first].kind == CallKind::FillBox && calls[first].box == box)
        {
            std::vector<std::vector<Turn>> turns;
            for (std::size_t place = first;
                 place < calls.size() && place < first + alone.calls().size();
                 ++place)
            {
                turns.push_back(calls[place].turns);
            }
            return turns;
        }
    }
    return {};
}

TEST_CASE("On the recording canvas, each card at rest in the fan is drawn "
          "turned as the arc turns there, and the risen card and the card "
          "picked up upright")
{
    const rules::Catalog& catalog = realData().catalog;
    const rules::Fight fight(
        catalog, setupWith({"pick_swing", "pick_swing", "brace", "brace",
                            "brace"},
                           {"pale_crawler"}));
    const std::vector<rules::Card>& hand = fight.view().hand;
    REQUIRE(hand.size() == 5);
    table::CardTable on(catalog);
    on.reset();

    // With the pointer on the fourth card, it rises upright, and the rest
    // are drawn turned about their middles, once each, the middle one by
    // nothing, every call of each card's
    const Box fourth = table::cardBox(3, 5, false);
    on.point(table::middleOf(fourth), fight, 1000);
    RecordingCanvas canvas;
    on.draw(canvas, fight, "", 1000);
    for (std::size_t place = 0; place < 5; ++place)
    {
        CAPTURE(place);
        const bool risen = place == 3;
        const Box box = table::cardBox(place, 5, risen);
        const std::vector<std::vector<Turn>> turns =
            turnsOfCard(canvas, box, hand[place]);
        REQUIRE_FALSE(turns.empty());
        const std::vector<Turn> expected =
            risen ? std::vector<Turn>{}
                  : std::vector<Turn>{
                        {table::middleOf(box), table::cardTurn(place, 5)}};
        for (const std::vector<Turn>& each : turns)
        {
            CHECK(each == expected);
        }
    }
    CHECK(table::cardTurn(0, 5) != 0);

    // and a card picked up is drawn upright where it rises
    on.press(table::middleOf(fourth), fight, 1100);
    on.release(table::middleOf(fourth), fight, 1150);
    on.point({700, 300}, fight, 1200);
    canvas.clear();
    on.draw(canvas, fight, "", 1200);
    const std::vector<std::vector<Turn>> picked =
        turnsOfCard(canvas, table::cardBox(3, 5, true), hand[3]);
    REQUIRE_FALSE(picked.empty());
    for (const std::vector<Turn>& each : picked)
    {
        CHECK(each.empty());
    }
}
