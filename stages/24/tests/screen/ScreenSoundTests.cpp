// Our own tests of the debug screens' sounds, from Chapter 20, played into
// the recording sound: the fight's log and the dev screen turn a page as
// they open, the choice of fight clicks, and the fight screen hands its
// sound on to the card table behind it
#include <string>    // std::string, for the log's title
#include <vector>    // std::vector, for the cues and the options
#include "doctest/doctest.h"
#include "rules/Describe.h"
#include "rules/Fight.h"
#include "screen/debug/DevScreen.h"
#include "screen/debug/FightChoice.h"
#include "screen/debug/FightLog.h"
#include "screen/debug/FightScreen.h"
#include "screen/table/TableLayout.h"
#include "sound/Cues.h"
#include "../contracts/RecordingCanvas.h"
#include "../contracts/RecordingSound.h"
#include "../contracts/TestHelpers.h"

using screen::draw::Box;
using screen::draw::Point;
using screen::draw::RecordingCanvas;
using sound::Cue;
using sound::RecordingSound;

namespace
{

// The middle of a box
Point middleOf(const Box& box)
{
    return Point{box.x + box.width / 2, box.y + box.height / 2};
}

// A hand of two Pick Swings and three Braces
const std::vector<std::string> HAND = {"pick_swing", "pick_swing", "brace",
                                       "brace", "brace"};

}

TEST_CASE("The fight's log and the dev screen turn a page as they open")
{
    const rules::Catalog& catalog = realData().catalog;
    const rules::Fight fight(catalog, setupWith(HAND, {"pale_crawler"}));
    RecordingCanvas canvas;
    RecordingSound sound;

    screen::debug::FightLog log;
    log.playThrough(sound);
    log.open(canvas, "Fight log: turn 1", {});
    CHECK(sound.played() == std::vector<Cue>{Cue::UiPage});

    sound.clear();
    screen::debug::DevScreen dev(catalog, rules::eventLine);
    dev.playThrough(sound);
    dev.open(canvas, fight);
    CHECK(sound.played() == std::vector<Cue>{Cue::UiPage});

    // Taking in a dev command's events is no new page
    dev.refresh(canvas, fight);
    CHECK(sound.played() == std::vector<Cue>{Cue::UiPage});
}

TEST_CASE("The choice of fight clicks for each option and for Start")
{
    screen::debug::Offer offer;
    offer.foes = {{"Pale Crawler", ""}, {"Two Drip Bats", ""}};
    offer.decks = {{"Starting deck", ""}};
    offer.finds = {{"No find", ""}};
    screen::debug::FightChoice choice(offer);
    RecordingSound sound;
    choice.playThrough(sound);

    RecordingCanvas canvas;
    choice.draw(canvas);
    const Point bats = middleOf(canvas.callsWithText("Two Drip Bats")[0].box);
    choice.press(bats);
    CHECK_FALSE(choice.release(bats).has_value());
    const Point start = middleOf(canvas.callsWithText("Start")[0].box);
    choice.press(start);
    CHECK(choice.release(start).has_value());
    CHECK(sound.played() == std::vector<Cue>(2, Cue::UiClick));

    // A press and a release on nothing click nothing
    choice.press(Point{1, 1});
    choice.release(Point{1, 1});
    CHECK(sound.played().size() == 2);
}

TEST_CASE("The fight screen plays through the sound it hands the table")
{
    const rules::Catalog& catalog = realData().catalog;
    const rules::Fight fight(catalog, setupWith(HAND, {"pale_crawler"}));
    screen::debug::FightScreen screen(catalog);
    RecordingSound sound;
    screen.playThrough(sound);

    RecordingCanvas canvas;
    screen.draw(canvas, fight, "");
    CHECK(screen.shownLight() == fight.view().light);
    const Point card =
        middleOf(screen::table::cardBox(0, HAND.size(), false));
    screen.press(card, fight);
    screen.release(card, fight);
    CHECK(sound.played() == std::vector<Cue>{Cue::UiPickUp});
}
