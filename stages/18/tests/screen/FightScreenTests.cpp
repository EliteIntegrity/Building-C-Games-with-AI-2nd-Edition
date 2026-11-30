// Our own tests of the fight's debug screen, screen::debug::FightScreen,
// drawn on the recording canvas, with no window, as every screen can be:
// what it draws of a fight, and where, from the fight's View and the
// catalog, and what a click on it asks of the game
#include <algorithm>   // std::count, for the texts drawn
#include <cstddef>     // std::size_t, for places in the hand
#include <string>      // std::string, for texts and ids
#include <vector>      // std::vector, for decks, calls and texts
#include "doctest/doctest.h"
#include "rules/Fight.h"
#include "screen/debug/DebugDraw.h"
#include "screen/debug/FightScreen.h"
#include "../contracts/RecordingCanvas.h"
#include "../contracts/TestHelpers.h"

using namespace screen::draw;
using screen::debug::FightScreen;
using Asked = FightScreen::Asked;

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

TEST_CASE("The fight screen draws each enemy in its box, named as the "
          "player calls it")
{
    const rules::Catalog& catalog = realData().catalog;
    const rules::Fight fight(catalog, setupWith(SWINGS_AND_BRACES,
                                                {"drip_bat", "drip_bat"}));
    const FightScreen screen(catalog);
    const RecordingCanvas canvas = drawn(screen, fight);

    const std::vector<std::string> left =
        canvas.textsInside(screen::debug::enemyArea(0, 2));
    CHECK(timesIn(left, "Left Drip Bat") == 1);
    CHECK(timesIn(left, "10 / 10 health") == 1);
    CHECK(timesIn(left, "Guard 0") == 1);
    CHECK(timesIn(left, "Next: Attack 3") == 1);
    CHECK(timesIn(left, "Swoop 3") == 1);
    const std::vector<std::string> right =
        canvas.textsInside(screen::debug::enemyArea(1, 2));
    CHECK(timesIn(right, "Right Drip Bat") == 1);
    CHECK(timesIn(right, "Left Drip Bat") == 0);

    // An enemy's name is SemiBold, and what it will do in brass
    const std::vector<Call> names = canvas.callsWithText("Left Drip Bat");
    REQUIRE(names.size() == 1);
    CHECK(names[0].weight == Weight::SemiBold);
    const std::vector<Call> next = canvas.callsWithText("Next: Attack 3");
    REQUIRE(next.size() == 2);
    CHECK(next[0].color == screen::debug::EDGE);
}

TEST_CASE("An intention's parts are a line of spans under its number")
{
    // Two Pick Swings kill the left Drip Bat, and the right one frenzies,
    // gaining 2 Might, so its Swoop of 3 shows 5
    const rules::Catalog& catalog = realData().catalog;
    rules::Fight fight(catalog,
                       setupWith(SWINGS_AND_BRACES, {"drip_bat", "drip_bat"}));
    choose(fight, rules::Choice::play(0, 0));
    choose(fight, rules::Choice::play(0, 0));
    const FightScreen screen(catalog);
    const RecordingCanvas canvas = drawn(screen, fight);

    const Box right = screen::debug::enemyArea(1, 2);
    const std::vector<std::string> texts = canvas.textsInside(right);
    CHECK(timesIn(texts, "Next: Attack 5") == 1);
    CHECK(timesIn(texts, "Might 2") == 1);
    const std::vector<Call> parts = canvas.callsWithText("Swoop 3 + Might 2");
    REQUIRE(parts.size() == 1);
    CHECK(parts[0].kind == CallKind::Spans);
    CHECK(parts[0].size == TextSize::Tiny);
    REQUIRE(parts[0].spans.size() == 2);
    CHECK(parts[0].spans[0].text == "Swoop 3");
    CHECK(parts[0].spans[1].text == " + Might 2");
    CHECK(parts[0].spans[1].color == screen::debug::EDGE);

    // and the dead one keeps its box, dimmed, with nothing it would do
    const std::vector<std::string> left =
        canvas.textsInside(screen::debug::enemyArea(0, 2));
    CHECK(timesIn(left, "0 / 10 health") == 1);
    CHECK(timesIn(left, "Next: Attack 3") == 0);
    const std::vector<Call> dead = canvas.callsWithText("Left Drip Bat");
    REQUIRE(dead.size() == 1);
    CHECK(dead[0].color == screen::debug::DIM);
}

TEST_CASE("What the Dark hides isn't drawn")
{
    const rules::Catalog& catalog = realData().catalog;
    rules::FightSetup setup = setupWith(SWINGS_AND_BRACES, {"pale_crawler"});
    setup.light = 0;
    const rules::Fight fight(catalog, setup);
    const RecordingCanvas canvas = drawn(FightScreen(catalog), fight);

    const std::vector<std::string> texts =
        canvas.textsInside(screen::debug::enemyArea(0, 1));
    CHECK(timesIn(texts, "Next: hidden") == 1);
    for (const std::string& text : canvas.texts())
    {
        CAPTURE(text);
        CHECK(text.find("Bite") == std::string::npos);
        CHECK(text.find("Attack") == std::string::npos);
    }
    CHECK(timesIn(canvas.texts(), "0 (Dark)") == 1);
}

TEST_CASE("The lamp lights the cave behind the fight, and nothing drawn "
          "over it")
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

        // The cave fills the screen first, and the lamp lights it, once
        const std::vector<Call>& calls = canvas.calls();
        REQUIRE(calls.size() > 2);
        CHECK(calls[0].kind == CallKind::FillBox);
        CHECK(calls[0].box == SCREEN);
        const std::vector<Call> lights = canvas.callsOf(CallKind::Light);
        REQUIRE(lights.size() == 1);
        CHECK(lights[0].light == light);
        CHECK(lights[0].place == 1);

        // so every word on the screen is drawn after it, unlit
        for (const CallKind kind : {CallKind::Text, CallKind::Spans})
        {
            for (const Call& call : canvas.callsOf(kind))
            {
                CHECK(call.place > lights[0].place);
            }
        }
    }
}

TEST_CASE("Each card in the hand is drawn in its box, with its name, its "
          "text and its cost")
{
    const rules::Catalog& catalog = realData().catalog;
    const rules::Fight fight(
        catalog, setupWith({"pick_swing", "brace", "trim_the_wick", "douse",
                            "chalk_the_wall"},
                           {"pale_crawler"}));
    const RecordingCanvas canvas = drawn(FightScreen(catalog), fight);

    const rules::FightView view = fight.view();
    REQUIRE(view.hand.size() == 5);
    for (std::size_t place = 0; place < view.hand.size(); ++place)
    {
        const rules::CardDef* def = catalog.findCard(view.hand[place].id);
        REQUIRE(def != nullptr);
        CAPTURE(def->name);
        const std::vector<std::string> texts = canvas.textsInside(
            screen::debug::cardArea(place, view.hand.size(), false));
        const std::string cost = std::to_string(def->cost) + " Stamina";
        CHECK(timesIn(texts, def->name) == 1);
        CHECK(timesIn(texts, cost) == 1);

        // The text, wrapped to the card, is all there, line by line
        std::string text;
        for (const std::string& line : texts)
        {
            if (line != def->name && line != cost)
            {
                text += (text.empty() ? "" : " ") + line;
            }
        }
        CHECK(text == def->text);
    }
}

TEST_CASE("The fight screen's heading, numbers and buttons say how the "
          "fight stands")
{
    const rules::Catalog& catalog = realData().catalog;
    rules::Fight fight(catalog,
                       setupWith(SWINGS_AND_BRACES, {"pale_crawler"}));
    const FightScreen screen(catalog);
    RecordingCanvas canvas = drawn(screen, fight, "A note");
    CHECK(timesIn(canvas.texts(), "Turn 1") == 1);
    CHECK(timesIn(canvas.texts(), "50 / 50 health") == 1);
    CHECK(timesIn(canvas.texts(), "6 (Bright)") == 1);
    CHECK(timesIn(canvas.texts(), "A note") == 1);
    CHECK(timesIn(canvas.textsInside(screen::debug::BUTTON_AREA),
                  "End Turn") == 1);
    CHECK(timesIn(canvas.textsInside(screen::debug::LOG_BUTTON_AREA),
                  "Fight Log") == 1);

    // Once the fight is won, it says so, and its button starts another
    choose(fight, rules::Choice::setHealth(1, 0));
    choose(fight, rules::Choice::play(0, 0));
    REQUIRE(fight.view().won);
    canvas = drawn(screen, fight);
    const std::vector<Call> won = canvas.callsWithText("You've won!");
    REQUIRE(won.size() == 1);
    CHECK(won[0].size == TextSize::Huge);
    CHECK(timesIn(canvas.textsInside(screen::debug::BUTTON_AREA),
                  "New Fight") == 1);
}

TEST_CASE("A crowded row has only the living, in narrower boxes with Tiny "
          "text")
{
    const rules::Catalog& catalog = realData().catalog;
    const rules::Fight fight(
        catalog, setupWith(SWINGS_AND_BRACES,
                           {"drip_bat", "drip_bat", "drip_bat", "drip_bat"}));
    const RecordingCanvas canvas = drawn(FightScreen(catalog), fight);
    for (std::size_t place = 0; place < 4; ++place)
    {
        const Box box = screen::debug::enemyArea(place, 4);
        CHECK(box.width < screen::debug::ENEMY_WIDTH);
        const std::string name = "Drip Bat " + std::to_string(place + 1);
        CAPTURE(name);
        CHECK(timesIn(canvas.textsInside(box), name) == 1);
        const std::vector<Call> names = canvas.callsWithText(name);
        REQUIRE(names.size() == 1);
        CHECK(names[0].size == TextSize::Tiny);
    }
}

TEST_CASE("A click on a card that needs a target picks it up, and a click "
          "on an enemy asks to play it there")
{
    const rules::Catalog& catalog = realData().catalog;
    const rules::Fight fight(catalog,
                             setupWith(SWINGS_AND_BRACES, {"pale_crawler"}));
    FightScreen screen(catalog);
    const Box card = screen::debug::cardArea(1, 5, false);
    CHECK(clickIn(screen, card, fight) == Asked{});

    // The card is lifted, and the enemy it can be played at has a thick,
    // bright edge
    RecordingCanvas canvas = drawn(screen, fight);
    CHECK(timesIn(canvas.textsInside(screen::debug::cardArea(1, 5, true)),
                  "Pick Swing") == 1);
    const Box enemy = screen::debug::enemyArea(0, 1);
    bool marked = false;
    for (const Call& call : canvas.callsOf(CallKind::OutlineBox))
    {
        marked = marked || (call.box == enemy && call.thickness == 3 &&
                            call.color == screen::debug::EDGE);
    }
    CHECK(marked);

    // A click on the enemy asks to play it there, and puts it down
    CHECK(clickIn(screen, enemy, fight) ==
          Asked{Asked::Kind::Choose, rules::Choice::play(1, 0)});
    canvas = drawn(screen, fight);
    CHECK(timesIn(canvas.textsInside(card), "Pick Swing") == 1);
}

TEST_CASE("A click asks to play a card that needs no target at once, to end "
          "the turn, or to open the log")
{
    const rules::Catalog& catalog = realData().catalog;
    const rules::Fight fight(catalog,
                             setupWith(SWINGS_AND_BRACES, {"pale_crawler"}));
    FightScreen screen(catalog);
    CHECK(clickIn(screen, screen::debug::cardArea(3, 5, false), fight) ==
          Asked{Asked::Kind::Choose,
                rules::Choice::play(3, rules::NO_TARGET)});
    CHECK(clickIn(screen, screen::debug::BUTTON_AREA, fight) ==
          Asked{Asked::Kind::Choose, rules::Choice::endTurn()});
    CHECK(clickIn(screen, screen::debug::LOG_BUTTON_AREA, fight) ==
          Asked{Asked::Kind::OpenLog});

    // A press that ends somewhere else is no click
    screen.press({1000, 440}, fight);
    CHECK(screen.release({10, 10}, fight) == Asked{});
}
