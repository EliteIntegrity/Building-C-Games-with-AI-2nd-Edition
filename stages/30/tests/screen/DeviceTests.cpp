// Our own tests of what the device changes on the screens' side, from
// Chapter 23, beside the contract's in contracts/Chapter23Tests.cpp, drawn
// on the recording canvas: the title in the Dark, which draws nothing but
// its painting, its name and the words to light the lamp, and lights only
// at a whole click or a key; the card table's long press, which leave()
// puts away too; and the one long press the table and the contract share.
#include <string>    // std::string, for texts
#include <vector>    // std::vector, for texts and calls
#include "doctest/doctest.h"
#include "rules/Fight.h"
#include "screen/Device.h"
#include "screen/Pictures.h"
#include "screen/run/EndScreens.h"
#include "screen/table/CardTable.h"
#include "screen/table/Timings.h"
#include "../contracts/Chapter23Helpers.h"
#include "../contracts/DataHelpers.h"
#include "../contracts/RecordingCanvas.h"
#include "../contracts/RecordingSound.h"

using namespace screen;
using namespace screen::draw;
using screen::run::Asked;
using screen::run::TitleInfo;
using screen::run::TitleScreen;
using screen::table::CardTable;
using screen::table::Tip;

TEST_CASE("In the Dark, the title draws its painting, its name and the "
          "words to light the lamp, and nothing else")
{
    TitleInfo info = titleOn(BROWSER_DEVICE);
    info.note = "The saved expedition can't be read.";
    info.problem = "Couldn't save the run: the disk is full";
    TitleScreen title;
    const RecordingCanvas dark = drawnTitle(title, info);
    CHECK(dark.texts() ==
          std::vector<std::string>{"Wickdown", LIGHT_THE_LAMP});
    const std::vector<Call> pictures = dark.callsOf(CallKind::Picture);
    REQUIRE(pictures.size() == 1);
    CHECK(pictures[0].text == TITLE_PICTURE);

    // Lit, it says all it always has, and from Chapter 30, its version
    // and its buttons for the expedition log and the settings, which took
    // its volumes
    CHECK(title.key(info) == Asked{Asked::Kind::LightLamp});
    const RecordingCanvas shown = drawnTitle(title, info);
    CHECK(has(shown.texts(), info.saved));
    CHECK(has(shown.texts(), "Settings"));
    CHECK(has(shown.texts(), "Expedition Log"));
    CHECK_FALSE(has(shown.texts(), "Effects"));
}

TEST_CASE("In the Dark, a release with no press before it is no click, and "
          "a press begun there clicks nothing once the lamp is lit")
{
    const TitleInfo info = titleOn(BROWSER_DEVICE);
    TitleScreen title;
    sound::RecordingSound sound;
    title.playThrough(sound);
    const Point fresh = titleButton(info, "New Expedition");

    // A release alone lights nothing
    CHECK(title.release(fresh, info) == Asked{});
    CHECK(inTheDark(drawnTitle(title, info)));

    // A press in the Dark, then a key, which lights the lamp: the press's
    // release then clicks nothing, since the first key does nothing more
    title.press(fresh, info);
    CHECK(title.key(info) == Asked{Asked::Kind::LightLamp});
    CHECK(title.release(fresh, info) == Asked{});
    CHECK(sound.played().empty());

    // And the next click is a click
    CHECK(tap(title, info, fresh) == Asked{Asked::Kind::NewRun});
}

TEST_CASE("When the pointer leaves, a long press held on the table explains "
          "nothing until the pointer moves or presses again")
{
    const rules::Fight fight = crawlerFight();
    const Point crawler = explainedAt(fight, Tip::Kind::Intention);
    CardTable table(realData().catalog);
    table.reset();
    table.press(crawler, fight, START);
    const table::Ms held = START + Pointed::LONG_PRESS_TIME;
    CHECK(table.tipShown(fight, held).kind == Tip::Kind::Intention);

    // The pointer leaves, as when a phone held is turned upright
    table.leave();
    CHECK(table.tipShown(fight, held + 10).kind == Tip::Kind::None);

    // The finger moves, no further than a press may, and it explains again
    table.point(Point{crawler.x + 1, crawler.y}, fight, held + 20);
    CHECK(table.tipShown(fight, held + 20).kind == Tip::Kind::Intention);
    CHECK(table.release(crawler, fight, held + 30) == CardTable::Asked{});
}

TEST_CASE("The card table's long press is the contract's, so there's one")
{
    CHECK(table::LONG_PRESS == Pointed::LONG_PRESS_TIME);
}
