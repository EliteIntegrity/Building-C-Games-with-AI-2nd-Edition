// Our own tests of a press called off, from Part 4's review, as when a
// browser takes a finger's touch for a gesture of its own: on every screen
// that a click makes a choice on, a press called off clicks nothing, and
// the release after it, if one came, asks nothing either; a card being
// dragged goes back to the hand; and the title in the Dark lights no lamp.
#include <vector>    // std::vector, for the cues
#include "doctest/doctest.h"
#include "rules/Fight.h"
#include "rules/Run.h"
#include "screen/debug/FightChoice.h"
#include "screen/debug/FightScreen.h"
#include "screen/run/EndScreens.h"
#include "screen/run/MapScreen.h"
#include "screen/table/CardTable.h"
#include "screen/table/TableLayout.h"
#include "sound/Cues.h"
#include "../contracts/Chapter16Helpers.h"
#include "../contracts/Chapter23Helpers.h"
#include "../contracts/RecordingCanvas.h"
#include "../contracts/RecordingSound.h"
#include "../contracts/TestHelpers.h"

using screen::draw::Point;
using screen::draw::RecordingCanvas;
using screen::table::CardTable;
using sound::Cue;
using sound::RecordingSound;
namespace run = screen::run;
namespace table = screen::table;

TEST_CASE("A press on End Turn called off ends no turn, and its release "
          "asks nothing")
{
    const rules::Fight fight = crawlerFight();
    CardTable table(realData().catalog);
    table.reset();
    drawnTable(table, fight);
    const Point endTurn = middleOf(table::END_TURN_BUTTON);

    // Without the calling off, the same press and release end the turn
    table.press(endTurn, fight, START);
    REQUIRE(table.release(endTurn, fight, START + 80).kind ==
            CardTable::Asked::Kind::Choose);

    table.press(endTurn, fight, START + 200);
    table.cancelPress();
    table.leave();
    CHECK(table.release(endTurn, fight, START + 280) == CardTable::Asked{});
}

TEST_CASE("A card being dragged when its press is called off goes back to "
          "the hand, unplayed, and its release plays nothing")
{
    const rules::Fight fight = crawlerFight();
    CardTable table(realData().catalog);
    RecordingSound sound;
    table.playThrough(sound);
    table.reset();
    const Point swing = cardAt(table, fight, "Pick Swing");
    const Point crawler = explainedAt(fight, table::Tip::Kind::Intention);

    table.press(swing, fight, START);
    table.point(crawler, fight, START + 40);
    REQUIRE(sound.played() == std::vector<Cue>{Cue::UiPickUp});
    table.cancelPress();
    table.leave();
    CHECK(sound.played() == std::vector<Cue>{Cue::UiPickUp, Cue::UiPutBack});
    CHECK(table.release(crawler, fight, START + 80) == CardTable::Asked{});

    // The card is back in the hand, so a click on the Crawler plays
    // nothing, as it does with no card picked up
    table.press(crawler, fight, START + 200);
    CHECK(table.release(crawler, fight, START + 280) == CardTable::Asked{});
}

TEST_CASE("Through the fight screen, a press called off asks nothing")
{
    const rules::Fight fight = crawlerFight();
    screen::debug::FightScreen screen(realData().catalog);
    RecordingCanvas canvas;
    screen.draw(canvas, fight, "");
    const Point endTurn = middleOf(table::END_TURN_BUTTON);
    screen.press(endTurn, fight);
    screen.cancelPress();
    screen.leave();
    CHECK(screen.release(endTurn, fight) ==
          screen::debug::FightScreen::Asked{});
}

TEST_CASE("A press on a run's screen called off makes no choice")
{
    const rules::Catalog catalog = chapter16Catalog();
    rules::Run run(catalog, runSetupWith(forkMap()));
    run::MapScreen map(catalog);
    const Point place = middleOf(run::MapScreen::placeArea(1, 3));
    map.press(place, run);
    map.cancelPress();
    map.leave();
    CHECK(map.release(place, run) == run::Asked{});

    // and the next press and release make it, as before
    map.press(place, run);
    CHECK(map.release(place, run) ==
          run::Asked{run::Asked::Kind::Choose, rules::Choice::path(3)});
}

TEST_CASE("On the title, a press called off clicks no button, and one in "
          "the Dark lights no lamp")
{
    const run::TitleInfo lit = titleOn(screen::WINDOWS_DEVICE);
    run::TitleScreen title;
    const Point newRun = titleButton(lit, "New Expedition");
    title.press(newRun, lit);
    title.cancelPress();
    title.leave();
    CHECK(title.release(newRun, lit) == run::Asked{});

    const run::TitleInfo dark = titleOn(screen::BROWSER_DEVICE);
    run::TitleScreen inDark;
    const Point middle{640, 360};
    inDark.press(middle, dark);
    inDark.cancelPress();
    inDark.leave();
    CHECK(inDark.release(middle, dark) == run::Asked{});
    CHECK(inDark.waiting(dark));

    // and the next click lights it, as the first would have
    inDark.press(middle, dark);
    CHECK(inDark.release(middle, dark) ==
          run::Asked{run::Asked::Kind::LightLamp});
}

TEST_CASE("On the choice of fight, a press called off chooses nothing")
{
    screen::debug::Offer offer;
    offer.foes = {{"Pale Crawler", ""}};
    offer.decks = {{"Starting deck", ""}};
    offer.finds = {{"No find", ""}};
    screen::debug::FightChoice choice(offer);
    RecordingCanvas canvas;
    choice.draw(canvas);
    const Point start = middleOf(canvas.callsWithText("Start")[0].box);
    choice.press(start);
    choice.cancelPress();
    choice.leave();
    CHECK_FALSE(choice.release(start).has_value());
}
