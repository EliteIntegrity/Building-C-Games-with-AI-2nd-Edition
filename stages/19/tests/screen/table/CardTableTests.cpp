// Our own tests of the card table, screen::table::CardTable, drawn on the
// recording canvas, with no window and no clock: where it lays everything
// out, how a card is picked up and played, by clicks or by dragging, what
// pointing and a long press explain, what Undo asks and why it can't, and
// how the piles are looked through
#include <algorithm>   // std::count, for the texts drawn
#include <cstddef>     // std::size_t, for counts and places
#include <string>      // std::string, for texts and ids
#include <vector>      // std::vector, for decks, boxes and texts
#include "doctest/doctest.h"
#include "rules/Fight.h"
#include "screen/table/CardTable.h"
#include "screen/table/Cards.h"
#include "screen/Palette.h"
#include "screen/table/TableLayout.h"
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

// How many times this text was drawn, among these
static int timesIn(const std::vector<std::string>& texts,
                   const std::string& text)
{
    return static_cast<int>(std::count(texts.begin(), texts.end(), text));
}

// The middle of a box
static Point middle(const Box& box)
{
    return {box.x + box.width / 2, box.y + box.height / 2};
}

// A click at the middle of this box, at this time
static Asked clickIn(CardTable& on, const Box& box, const rules::Fight& fight,
                     table::Ms now = START)
{
    on.press(middle(box), fight, now);
    return on.release(middle(box), fight, now);
}

// The table drawn at this time, on a recording canvas
static RecordingCanvas drawn(CardTable& on, const rules::Fight& fight,
                             table::Ms now = START)
{
    RecordingCanvas canvas;
    on.draw(canvas, fight, "", now);
    return canvas;
}

TEST_CASE("Up to five living enemies, and more, always fit on the table, "
          "in one row or two")
{
    for (std::size_t count = 1; count <= 7; ++count)
    {
        CAPTURE(count);
        const std::vector<Box> boxes = table::enemyBoxes(count);
        REQUIRE(boxes.size() == count);
        for (std::size_t one = 0; one < count; ++one)
        {
            const Box& box = boxes[one];
            CHECK(box.x >= table::ENEMY_REGION.x);
            CHECK(box.y >= table::ENEMY_REGION.y);
            CHECK(box.x + box.width <=
                  table::ENEMY_REGION.x + table::ENEMY_REGION.width);
            CHECK(box.y + box.height <=
                  table::ENEMY_REGION.y + table::ENEMY_REGION.height);
            for (std::size_t other = one + 1; other < count; ++other)
            {
                const Box& b = boxes[other];
                const bool apart = box.x + box.width <= b.x ||
                                   b.x + b.width <= box.x ||
                                   box.y + box.height <= b.y ||
                                   b.y + b.height <= box.y;
                CHECK(apart);
            }
        }

        // One row up to three, and two rows from four, the first fuller
        const bool tworows = boxes.front().y != boxes.back().y;
        CHECK(tworows == (count > table::ROOMY_ENEMIES));
    }
}

TEST_CASE("The hand fits between the piles, however many cards it holds")
{
    for (std::size_t count = 1; count <= 12; ++count)
    {
        CAPTURE(count);
        for (std::size_t place = 0; place < count; ++place)
        {
            const Box box = table::cardBox(place, count, false);
            CHECK(box.x >= table::DRAW_PILE.x + table::DRAW_PILE.width);
            CHECK(box.x + box.width <= table::DISCARD_PILE.x);
            CHECK(box.y + box.height <= SCREEN_HEIGHT);
        }
    }
}

TEST_CASE("The Swarm Mother's crowd shows only the living, each with a box "
          "of its own")
{
    const rules::Catalog& catalog = realData().catalog;
    rules::FightSetup setup = setupWith(starterDeck(), {"swarm_mother"});
    setup.health = 300;
    setup.maxHealth = 300;
    rules::Fight fight(catalog, setup);
    for (int turn = 0; turn < 9 && !fight.view().over; ++turn)
    {
        choose(fight, rules::Choice::endTurn());
    }
    const rules::FightView view = fight.view();
    std::size_t living = 0;
    for (const rules::EnemyView& enemy : view.enemies)
    {
        living += enemy.health > 0 ? 1 : 0;
    }
    REQUIRE(living > table::ROOMY_ENEMIES);

    CardTable on(catalog);
    const RecordingCanvas canvas = drawn(on, fight);
    const std::vector<Box> boxes = table::enemyBoxes(living);
    for (const Box& box : boxes)
    {
        CHECK(canvas.textsInside(box).size() >= 2);
    }
    CHECK(canvas.callsOfPicture("enemies/drip_bat").size() == living - 1);
}

TEST_CASE("Every card takes two steps: a click picks it up, and a second "
          "plays it")
{
    const rules::Catalog& catalog = realData().catalog;
    const rules::Fight fight(catalog,
                             setupWith(SWINGS_AND_BRACES, {"drip_bat",
                                                           "drip_bat"}));
    CardTable on(catalog);
    const std::vector<Box> enemies = table::enemyBoxes(2);

    // A Pick Swing is lifted, the enemies it can be played at are edged in
    // brass, and the right one asks for it
    CHECK(clickIn(on, table::cardBox(0, 5, false), fight) == Asked{});
    RecordingCanvas canvas = drawn(on, fight);
    CHECK(timesIn(canvas.textsInside(table::cardBox(0, 5, true)),
                  "Pick Swing") == 1);
    bool edged = false;
    for (const Call& call : canvas.callsOf(CallKind::OutlineBox))
    {
        edged = edged || (call.color == screen::BRASS && call.thickness == 3);
    }
    CHECK(edged);
    CHECK(clickIn(on, enemies[1], fight) ==
          Asked{Asked::Kind::Choose, rules::Choice::play(0, 1)});

    // A click on the card picked up puts it back, and above the hand, a
    // card that needs a target goes back too
    CHECK(clickIn(on, table::cardBox(1, 5, false), fight) == Asked{});
    CHECK(clickIn(on, table::cardBox(1, 5, true), fight) == Asked{});
    CHECK(clickIn(on, enemies[0], fight) == Asked{});
    CHECK(clickIn(on, table::cardBox(1, 5, false), fight) == Asked{});
    CHECK(clickIn(on, {700, 460, 10, 10}, fight) == Asked{});
    CHECK(clickIn(on, enemies[0], fight) == Asked{});

    // A Brace, which needs no target, is played above the hand, an enemy's
    // box among those places
    CHECK(clickIn(on, table::cardBox(2, 5, false), fight) == Asked{});
    CHECK(clickIn(on, {700, 460, 10, 10}, fight) ==
          Asked{Asked::Kind::Choose,
                rules::Choice::play(2, rules::NO_TARGET)});
    CHECK(clickIn(on, table::cardBox(3, 5, false), fight) == Asked{});
    CHECK(clickIn(on, enemies[0], fight) ==
          Asked{Asked::Kind::Choose,
                rules::Choice::play(3, rules::NO_TARGET)});
}

TEST_CASE("A card dragged onto an enemy, or above the hand, is played "
          "there, and one let go anywhere else goes back")
{
    const rules::Catalog& catalog = realData().catalog;
    const rules::Fight fight(catalog,
                             setupWith(SWINGS_AND_BRACES, {"pale_crawler"}));
    CardTable on(catalog);
    const Point enemy = middle(table::enemyBoxes(1)[0]);

    const Point swing = middle(table::cardBox(1, 5, false));
    on.press(swing, fight, START);
    on.point({swing.x, swing.y - 40}, fight, START + 50);
    on.point(enemy, fight, START + 100);
    RecordingCanvas canvas = drawn(on, fight, START + 100);
    CHECK(timesIn(canvas.textsInside(table::centeredAt(
                      enemy, table::CARD_WIDTH, table::CARD_HEIGHT)),
                  "Pick Swing") == 1);
    CHECK(on.release(enemy, fight, START + 150) ==
          Asked{Asked::Kind::Choose, rules::Choice::play(1, 0)});

    // A Brace dragged up off the hand is played, and one dragged back onto
    // the hand isn't
    const Point brace = middle(table::cardBox(4, 5, false));
    on.press(brace, fight, START);
    on.point({brace.x, 400}, fight, START + 50);
    CHECK(on.release({brace.x, 400}, fight, START + 60) ==
          Asked{Asked::Kind::Choose,
                rules::Choice::play(4, rules::NO_TARGET)});
    on.press(brace, fight, START);
    on.point({brace.x - 200, brace.y}, fight, START + 50);
    CHECK(on.release({brace.x - 200, brace.y}, fight, START + 60) ==
          Asked{});
    canvas = drawn(on, fight, START + 60);
    CHECK(timesIn(canvas.textsInside(table::cardBox(4, 5, false)),
                  "Brace") == 1);
}

TEST_CASE("Pointing at an intention or a status explains it, and so does a "
          "long press, which isn't a click")
{
    const rules::Catalog& catalog = realData().catalog;
    rules::Fight fight(catalog,
                       setupWith(SWINGS_AND_BRACES, {"drip_bat", "drip_bat"}));
    choose(fight, rules::Choice::play(0, 0));
    choose(fight, rules::Choice::play(0, 0));
    CardTable on(catalog);
    on.reset();
    const table::EnemyParts parts =
        table::enemyParts(table::enemyBoxes(1)[0], false);

    // The right bat frenzied, so its Swoop shows 5, made of 3 and 2 Might
    on.point(middle(parts.intention), fight, START);
    CHECK(on.tipShown(fight, START).kind == table::Tip::Kind::Intention);
    RecordingCanvas canvas = drawn(on, fight);
    bool told = false;
    for (const std::string& text : canvas.texts())
    {
        told = told || text.find("hit you for 5") != std::string::npos;
    }
    CHECK(told);

    const std::vector<table::Chip> chips = table::statusChips(
        fight.view().enemies[1].statuses, {parts.left, 0}, parts.width);
    REQUIRE(chips.size() == 1);
    on.pointerGone();
    CHECK(on.tipShown(fight, START).kind == table::Tip::Kind::None);

    // A long press shows the same, and lets go of nothing
    on.press(middle(parts.intention), fight, START);
    CHECK(on.tipShown(fight, START + 100).kind == table::Tip::Kind::None);
    CHECK(on.tipShown(fight, START + table::LONG_PRESS).kind ==
          table::Tip::Kind::Intention);
    CHECK(on.release(middle(parts.intention), fight,
                     START + table::LONG_PRESS) == Asked{});
}

TEST_CASE("Undo asks to take the last card back, and when it can't, it's "
          "greyed out with the rules' reason")
{
    const rules::Catalog& catalog = realData().catalog;
    rules::Fight fight(catalog,
                       setupWith({"trim_the_wick", "brace", "pick_swing",
                                  "pick_swing", "brace", "brace"},
                                 {"pale_crawler"}));
    CardTable on(catalog);

    // Nothing played yet
    RecordingCanvas canvas = drawn(on, fight);
    CHECK(timesIn(canvas.textsInside(table::UNDO_REASON),
                  "Nothing has been played this turn.") == 1);
    CHECK(clickIn(on, table::UNDO_BUTTON, fight) == Asked{});
    CHECK(on.takeBack(fight, START) == Asked{});

    // A Brace can be taken back, by Undo or Ctrl+Z, and then it's back
    choose(fight, rules::Choice::play(1, rules::NO_TARGET));
    CHECK(clickIn(on, table::UNDO_BUTTON, fight, START + 10) ==
          Asked{Asked::Kind::TakeBack});
    CHECK(on.takeBack(fight, START + 20) == Asked{Asked::Kind::TakeBack});
    REQUIRE(fight.takeBack());
    canvas = drawn(on, fight, START + 30);
    CHECK_FALSE(on.playing());
    CHECK(timesIn(canvas.textsInside(table::cardBox(1, 5, false)),
                  "Brace") == 1);

    // Trim the Wick drew a card, so it stands, and Undo says why
    choose(fight, rules::Choice::play(0, rules::NO_TARGET));
    canvas = drawn(on, fight, START + 100000);
    CHECK(timesIn(canvas.textsInside(table::UNDO_REASON),
                  "Trim the Wick drew a card.") == 1);
    const std::vector<Call> undo = canvas.callsWithText("Undo");
    REQUIRE(undo.size() == 1);
    CHECK(undo[0].color == screen::DIM);
    CHECK(clickIn(on, table::UNDO_BUTTON, fight, START + 100000) ==
          Asked{});
}

TEST_CASE("The discard pile can be looked through, in order, and the draw "
          "pile shows only what's in it")
{
    const rules::Catalog& catalog = realData().catalog;
    rules::Fight fight(catalog, setupWith(starterDeck(), {"pale_crawler"}));

    // The first hand is four Pick Swings and a Brace, so the draw pile is
    // three Braces and two Trim the Wicks, each kind shown once, by name
    CardTable on(catalog);
    CHECK(clickIn(on, table::DRAW_PILE, fight) == Asked{});
    CHECK(on.pileShown() == table::PileKind::Draw);
    const Box firstRow = {32, 96, 1216, 200};
    RecordingCanvas canvas = drawn(on, fight);
    CHECK(timesIn(canvas.texts(), "Draw pile: 5 cards. Its order is secret") ==
          1);
    std::vector<std::string> row = canvas.textsInside(firstRow);
    CHECK(timesIn(row, "Brace") == 1);
    CHECK(timesIn(row, "Trim the Wick") == 1);
    CHECK(timesIn(row, "x3") == 1);
    CHECK(timesIn(row, "x2") == 1);

    // A click anywhere closes it, and asks nothing
    CHECK(clickIn(on, table::END_TURN_BUTTON, fight) == Asked{});
    CHECK(on.pileShown() == table::PileKind::None);

    // After the turn, the discard pile has the first hand, card by card
    choose(fight, rules::Choice::endTurn());
    on.reset();
    CHECK(clickIn(on, table::DISCARD_PILE, fight) == Asked{});
    CHECK(on.pileShown() == table::PileKind::Discard);
    canvas = drawn(on, fight);
    CHECK(timesIn(canvas.texts(), "Discard pile: 5 cards, the latest last") ==
          1);
    row = canvas.textsInside(firstRow);
    CHECK(timesIn(row, "Pick Swing") == 4);
    CHECK(timesIn(row, "Brace") == 1);
}

TEST_CASE("Every card's name, kind and text fit inside its card in the hand")
{
    // Each card in the data, the mended ones among them, drawn at the
    // hand's size, measured as the recording canvas measures
    const rules::Catalog& catalog = realData().catalog;
    const Box box = table::cardBox(0, 5, false);
    for (const auto& [id, def] : catalog.cards)
    {
        CAPTURE(id);
        RecordingCanvas canvas;
        table::drawCard(canvas, box, rules::Card{id, 0}, catalog, true,
                        false);
        for (const Call& call : canvas.callsOf(CallKind::Text))
        {
            CAPTURE(call.text);
            CHECK(canvas.lineWidth(call.text, call.size, call.weight) <=
                  call.box.width);
            CHECK(call.box.x >= box.x);
            CHECK(call.box.x + call.box.width <= box.x + box.width);
            CHECK(call.box.y >= box.y);
            CHECK(call.box.y + call.box.height <= box.y + box.height);
        }

        // and its name is all there, in one line or more
        std::string all;
        for (const std::string& text : canvas.texts())
        {
            all += text + " ";
        }
        CHECK(all.find(def.name + " ") != std::string::npos);
    }
}