// Our own tests of the fight's screen, screen::debug::FightScreen, the door
// to the card table that the game and the run's screens show a fight
// through, drawn on the recording canvas, with no window: what it draws of
// a fight, from the fight's View and the catalog, and what a click on it
// asks of the game, through its press() and release(). The card table's
// own tests, of what's behind the door, are in table/
#include <algorithm>   // std::count, for the texts drawn
#include <cstddef>     // std::size_t, for places in the hand
#include <string>      // std::string, for texts and ids
#include <vector>      // std::vector, for decks, calls and texts
#include "doctest/doctest.h"
#include "rules/Fight.h"
#include "screen/debug/FightScreen.h"
#include "screen/Palette.h"
#include "screen/table/TableLayout.h"
#include "../contracts/RecordingCanvas.h"
#include "../contracts/TestHelpers.h"

using namespace screen::draw;
using screen::debug::FightScreen;
using Asked = FightScreen::Asked;
namespace table = screen::table;

// A hand of two Pick Swings and three Braces, in that order, as the first
// hand of a setup that keeps its deck's order
static const std::vector<std::string> SWINGS_AND_BRACES = {
    "pick_swing", "pick_swing", "brace", "brace", "brace"};

// How many times this text was drawn, among these
static int timesIn(const std::vector<std::string>& texts,
                   const std::string& text)
{
    return static_cast<int>(std::count(texts.begin(), texts.end(), text));
}

// The fight as the screen draws it, with this note, on a recording canvas
static RecordingCanvas drawn(const FightScreen& screen,
                             const rules::Fight& fight,
                             const std::string& note = "")
{
    RecordingCanvas canvas;
    screen.draw(canvas, fight, note);
    return canvas;
}

// A click at the middle of this box: a press there, and a release
static Asked clickIn(FightScreen& screen, const Box& box,
                     const rules::Fight& fight)
{
    const Point middle = {box.x + box.width / 2, box.y + box.height / 2};
    screen.press(middle, fight);
    return screen.release(middle, fight);
}

TEST_CASE("The fight screen shows the fight on the card table, each enemy "
          "named as the player calls it")
{
    const rules::Catalog& catalog = realData().catalog;
    const rules::Fight fight(catalog, setupWith(SWINGS_AND_BRACES,
                                                {"drip_bat", "drip_bat"}));
    const FightScreen screen(catalog);
    const RecordingCanvas canvas = drawn(screen, fight, "A note");

    const std::vector<Box> boxes = table::enemyBoxes(2);
    const std::vector<std::string> left = canvas.textsInside(boxes[0]);
    CHECK(timesIn(left, "Left Drip Bat") == 1);
    CHECK(timesIn(left, "10 / 10 health") == 1);
    CHECK(timesIn(left, "Attack 3") == 1);
    CHECK(timesIn(left, "Swoop 3") == 1);
    CHECK(timesIn(canvas.textsInside(boxes[1]), "Right Drip Bat") == 1);
    CHECK(timesIn(canvas.texts(), "Turn 1") == 1);
    CHECK(timesIn(canvas.texts(), "A note") == 1);
    CHECK(timesIn(canvas.textsInside(table::END_TURN_BUTTON), "End Turn") ==
          1);

    // An attack's intention is in damage's red
    const std::vector<Call> attack = canvas.callsWithText("Attack 3");
    REQUIRE(attack.size() == 2);
    CHECK(attack[0].color == screen::DAMAGE);
}

TEST_CASE("The lamp lights the cave and the enemies' figures, and nothing "
          "drawn over them")
{
    const rules::Catalog& catalog = realData().catalog;
    for (const int light : {6, 2, 0})
    {
        CAPTURE(light);
        rules::FightSetup setup =
            setupWith(SWINGS_AND_BRACES, {"pale_crawler"});
        setup.light = light;
        const rules::Fight fight(catalog, setup);
        const RecordingCanvas canvas = drawn(FightScreen(catalog), fight);

        const std::vector<Call>& calls = canvas.calls();
        REQUIRE(calls.size() > 2);
        CHECK(calls[0].kind == CallKind::FillBox);
        CHECK(calls[0].box == SCREEN);
        const std::vector<Call> lights = canvas.callsOf(CallKind::Light);
        REQUIRE(lights.size() == 1);
        CHECK(lights[0].light == light);
        const std::vector<Call> figure =
            canvas.callsOfPicture("enemies/pale_crawler");
        REQUIRE(figure.size() == 1);
        CHECK(figure[0].place < lights[0].place);
        for (const CallKind kind : {CallKind::Text, CallKind::Spans})
        {
            for (const Call& call : canvas.callsOf(kind))
            {
                CHECK(call.place > lights[0].place);
            }
        }
    }
}

TEST_CASE("Through the fight screen, a click picks a card up, and a second "
          "on an enemy asks to play it there")
{
    const rules::Catalog& catalog = realData().catalog;
    const rules::Fight fight(catalog,
                             setupWith(SWINGS_AND_BRACES, {"pale_crawler"}));
    FightScreen screen(catalog);
    CHECK(clickIn(screen, table::cardBox(1, 5, false), fight) == Asked{});
    const Box enemy = table::enemyBoxes(1)[0];
    CHECK(clickIn(screen, enemy, fight) ==
          Asked{Asked::Kind::Choose, rules::Choice::play(1, 0)});

    // A card that needs no target is played with a second click anywhere
    // above the hand
    CHECK(clickIn(screen, table::cardBox(3, 5, false), fight) == Asked{});
    CHECK(clickIn(screen, {700, 460, 10, 10}, fight) ==
          Asked{Asked::Kind::Choose,
                rules::Choice::play(3, rules::NO_TARGET)});
}

TEST_CASE("Through the fight screen, a click asks to end the turn, to open "
          "the log, or once the fight is over, to leave it")
{
    const rules::Catalog& catalog = realData().catalog;
    rules::Fight fight(catalog,
                       setupWith(SWINGS_AND_BRACES, {"pale_crawler"}));
    FightScreen screen(catalog);
    CHECK(clickIn(screen, table::END_TURN_BUTTON, fight) ==
          Asked{Asked::Kind::Choose, rules::Choice::endTurn()});
    CHECK(clickIn(screen, table::LOG_BUTTON, fight) ==
          Asked{Asked::Kind::OpenLog});

    // A press on End Turn that ends somewhere else is no click
    screen.press(table::middleOf(table::END_TURN_BUTTON), fight);
    CHECK(screen.release({10, 10}, fight) == Asked{});

    choose(fight, rules::Choice::setHealth(1, 0));
    choose(fight, rules::Choice::play(0, 0));
    REQUIRE(fight.view().won);
    screen.reset();
    const RecordingCanvas canvas = drawn(screen, fight);
    CHECK(timesIn(canvas.texts(), "You won") == 1);
    CHECK(timesIn(canvas.textsInside(table::END_BUTTON), "New Fight") == 1);
    CHECK(clickIn(screen, table::END_BUTTON, fight) ==
          Asked{Asked::Kind::Leave});
}

TEST_CASE("In a run, the button that leaves a fight that's over says "
          "Continue")
{
    const rules::Catalog& catalog = realData().catalog;
    rules::Fight fight(catalog,
                       setupWith(SWINGS_AND_BRACES, {"pale_crawler"}));
    choose(fight, rules::Choice::setHealth(1, 0));
    choose(fight, rules::Choice::play(0, 0));
    REQUIRE(fight.view().won);
    FightScreen screen(catalog, "Continue");
    const RecordingCanvas canvas = drawn(screen, fight);
    const std::vector<std::string> button =
        canvas.textsInside(table::END_BUTTON);
    CHECK(timesIn(button, "Continue") == 1);
    CHECK(timesIn(button, "New Fight") == 0);
    CHECK(clickIn(screen, table::END_BUTTON, fight) ==
          Asked{Asked::Kind::Leave});
}

TEST_CASE("Through the fight screen, Undo asks to take the last card back, "
          "only when the fight allows it")
{
    const rules::Catalog& catalog = realData().catalog;
    rules::Fight fight(catalog,
                       setupWith(SWINGS_AND_BRACES, {"pale_crawler"}));
    FightScreen screen(catalog);
    drawn(screen, fight);
    CHECK(clickIn(screen, table::UNDO_BUTTON, fight) == Asked{});
    choose(fight, rules::Choice::play(0, 0));
    REQUIRE(fight.canTakeBack());
    CHECK(clickIn(screen, table::UNDO_BUTTON, fight) ==
          Asked{Asked::Kind::TakeBack});

    // A run's fight takes nothing back, so from the look survey's Job 6, as
    // the owner decided, it has no Undo, nor its reason, and a click where
    // Undo is in practice asks nothing
    rules::FightSetup setup = setupWith(SWINGS_AND_BRACES, {"pale_crawler"});
    setup.takeBacks = false;
    rules::Fight stands(catalog, setup);
    FightScreen run(catalog, "Continue");
    choose(stands, rules::Choice::play(0, 0));
    REQUIRE_FALSE(stands.canTakeBack());
    CHECK(clickIn(run, table::UNDO_BUTTON, stands) == Asked{});
    const RecordingCanvas canvas = drawn(run, stands);
    CHECK(timesIn(canvas.texts(), stands.takeBackRefusal().text) == 0);
    CHECK(timesIn(canvas.texts(), "Undo") == 0);
}

TEST_CASE("Closing a pile, as Escape does, closes only a pile that's open")
{
    const rules::Catalog& catalog = realData().catalog;
    const rules::Fight fight(catalog,
                             setupWith(SWINGS_AND_BRACES, {"pale_crawler"}));
    FightScreen screen(catalog);
    CHECK_FALSE(screen.closePile());
    CHECK(clickIn(screen, table::DISCARD_PILE, fight) == Asked{});
    CHECK(screen.closePile());
    CHECK_FALSE(screen.closePile());

    // and with it closed, a click on End Turn is a click on End Turn again
    CHECK(clickIn(screen, table::END_TURN_BUTTON, fight) ==
          Asked{Asked::Kind::Choose, rules::Choice::endTurn()});
}

TEST_CASE("What the Dark hides isn't drawn on the card table")
{
    const rules::Catalog& catalog = realData().catalog;
    rules::FightSetup setup = setupWith(SWINGS_AND_BRACES, {"pale_crawler"});
    setup.light = 0;
    const rules::Fight fight(catalog, setup);
    const RecordingCanvas canvas = drawn(FightScreen(catalog), fight);

    const Box enemy = table::enemyBoxes(1)[0];
    CHECK(timesIn(canvas.textsInside(enemy), "Hidden") == 1);
    for (const std::string& text : canvas.textsInside(enemy))
    {
        CAPTURE(text);
        CHECK(text.find("Bite") == std::string::npos);
        CHECK(text.find("Attack") == std::string::npos);
    }
    // From Chapter 28, the lamp says its Light alone, since the band it's
    // in is lit beside it
    CHECK(timesIn(canvas.texts(), "Light 0") == 1);
    CHECK(timesIn(canvas.texts(), "Light 0, Dark") == 0);
}
