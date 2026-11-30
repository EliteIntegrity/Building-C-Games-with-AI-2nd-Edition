// Our own tests of the Field Journal's screens, from Chapter 28, drawn on
// the recording canvas: the title's button that opens it, on every device,
// and the journal's pages, its greyed-out buttons, its clicks and what it
// leaves out, as docs/JOURNAL.md says.
#include <string>    // std::string, for labels and texts
#include <vector>    // std::vector, for buttons and calls
#include "doctest/doctest.h"
#include "screen/Device.h"
#include "screen/Pictures.h"
#include "screen/draw/Canvas.h"
#include "screen/run/EndScreens.h"
#include "screen/run/JournalScreen.h"
#include "sound/Cues.h"
#include "words/Journal.h"
#include "words/Words.h"
#include "../../contracts/Chapter23Helpers.h"
#include "../../contracts/Chapter28Helpers.h"
#include "../../contracts/DataHelpers.h"
#include "../../contracts/RecordingCanvas.h"
#include "../../contracts/RecordingSound.h"

using namespace screen::run;
using screen::draw::Box;
using screen::draw::Call;
using screen::draw::Point;
using screen::draw::RecordingCanvas;
using sound::Cue;
using sound::RecordingSound;
using words::Journal;
using words::JournalEntry;

namespace
{

// The place among the title's buttons of the one with this label, or -1
int placeOf(const std::vector<Button>& buttons, const std::string& label)
{
    for (std::size_t place = 0; place < buttons.size(); ++place)
    {
        if (buttons[place].label == label)
        {
            return static_cast<int>(place);
        }
    }
    return -1;
}

// Whether two boxes share any point
bool overlap(const Box& a, const Box& b)
{
    return !(a.x + a.width <= b.x || b.x + b.width <= a.x ||
             a.y + a.height <= b.y || b.y + b.height <= a.y);
}

// The journal's screen as it draws itself now, on a fresh recording canvas
RecordingCanvas drawn(const JournalScreen& screen, const Journal& journal)
{
    RecordingCanvas canvas;
    screen.draw(canvas, journal);
    return canvas;
}

// The middle of the first text drawn with these words, which must be there
Point at(const RecordingCanvas& canvas, const std::string& label)
{
    const std::vector<Call> calls = canvas.callsWithText(label);
    REQUIRE(!calls.empty());
    return middleOf(calls.front().box);
}

// What a click at this point asks of the journal's screen
Asked click(JournalScreen& screen, const Journal& journal, Point point)
{
    screen.press(point, journal);
    return screen.release(point, journal);
}

// A journal of three of the real data's enemies, the first with two moves
// seen
const Journal THREE{{JournalEntry{"pale_crawler", {"bite", "hunker"}},
                     JournalEntry{"drip_bat", {}},
                     JournalEntry{"wick_moth", {"bite"}}}};

}

TEST_CASE("The title's Field Journal button comes after Practice Fights and "
          "before Full Screen, on every device, and asks for the journal")
{
    for (const screen::Device& device :
         {screen::WINDOWS_DEVICE, screen::BROWSER_DEVICE})
    {
        const TitleInfo info = titleOn(device);
        const std::vector<Button> buttons = TitleScreen::buttons(info);
        const int journal = placeOf(buttons, words::FIELD_JOURNAL);
        REQUIRE(journal >= 0);
        CHECK(journal > placeOf(buttons, "Practice Fights"));
        const int full = placeOf(buttons, screen::FULL_SCREEN);
        CHECK((full < 0 || journal < full));

        // Inside the screen, and over no other button
        const Box& area = buttons[static_cast<std::size_t>(journal)].area;
        CHECK(area.x >= 0);
        CHECK(area.y >= 0);
        CHECK(area.x + area.width <= screen::draw::SCREEN_WIDTH);
        CHECK(area.y + area.height <= screen::draw::SCREEN_HEIGHT);
        for (std::size_t other = 0; other < buttons.size(); ++other)
        {
            if (static_cast<int>(other) != journal)
            {
                CAPTURE(buttons[other].label);
                CHECK_FALSE(overlap(area, buttons[other].area));
            }
        }

        // A click on it, once the title is lit, clicks and asks for it
        TitleScreen title;
        RecordingSound sound;
        title.playThrough(sound);
        if (title.waiting(info))
        {
            title.key(info);
        }
        CHECK(tap(title, info, titleButton(info, words::FIELD_JOURNAL)) ==
              Asked{Asked::Kind::Journal});
        CHECK(sound.played() == std::vector<Cue>{Cue::UiClick});
        CHECK(has(drawnTitle(title, info).texts(), words::FIELD_JOURNAL));
    }

    // Full Screen still asks for full screen, where there's one
    const TitleInfo browser = titleOn(screen::BROWSER_DEVICE);
    TitleScreen title;
    title.key(browser);
    CHECK(tap(title, browser, titleButton(browser, screen::FULL_SCREEN)) ==
          Asked{Asked::Kind::FullScreen});
}

TEST_CASE("The journal's first page can't go back and its last can't go "
          "on, and a click on either greyed-out button does nothing")
{
    JournalScreen screen(realData().catalog);
    RecordingSound sound;
    screen.playThrough(sound);
    screen.reset();
    const RecordingCanvas first = drawn(screen, THREE);
    CHECK(click(screen, THREE, at(first, JOURNAL_PREVIOUS)) == Asked{});
    CHECK(screen.page() == 0);
    CHECK(sound.played().empty());

    // Next clicks, to the second page and then the last, which stays
    CHECK(click(screen, THREE, at(first, JOURNAL_NEXT)) == Asked{});
    CHECK(sound.played() == std::vector<Cue>{Cue::UiClick});
    click(screen, THREE, at(first, JOURNAL_NEXT));
    CHECK(screen.page() == 2);
    const RecordingCanvas last = drawn(screen, THREE);
    CHECK(drawnText(last).find("Wick Moth") != std::string::npos);
    click(screen, THREE, at(last, JOURNAL_NEXT));
    CHECK(screen.page() == 2);
    CHECK(sound.timesPlayed(Cue::UiClick) == 2);

    // Back clicks too, and reset() opens it at the first page again
    CHECK(click(screen, THREE, at(last, JOURNAL_BACK)).kind ==
          Asked::Kind::Title);
    CHECK(sound.timesPlayed(Cue::UiClick) == 3);
    screen.reset();
    CHECK(screen.page() == 0);
}

TEST_CASE("A press the journal's screen calls off, or one that ends off its "
          "button, turns no page")
{
    JournalScreen screen(realData().catalog);
    screen.reset();
    const RecordingCanvas first = drawn(screen, THREE);
    const Point next = at(first, JOURNAL_NEXT);
    screen.press(next, THREE);
    screen.cancelPress();
    CHECK(screen.release(next, THREE) == Asked{});
    CHECK(screen.page() == 0);
    screen.press(next, THREE);
    CHECK(screen.release(Point{2, 2}, THREE) == Asked{});
    CHECK(screen.page() == 0);
}

TEST_CASE("The journal's page shows every move seen, each wrapped inside "
          "the screen, and its painting, and says which page it is")
{
    JournalScreen screen(realData().catalog);
    screen.reset();
    const RecordingCanvas first = drawn(screen, THREE);
    const std::string text = drawnText(first);
    const rules::EnemyDef* crawler =
        realData().catalog.findEnemy("pale_crawler");
    REQUIRE(crawler != nullptr);
    for (const char* move : {"bite", "hunker"})
    {
        const rules::MoveDef* def = crawler->findMove(move);
        REQUIRE(def != nullptr);
        CHECK(text.find(def->name + ": " + words::moveWords(*def)) !=
              std::string::npos);
    }
    CHECK(text.find("1 of 3") != std::string::npos);
    for (const Call& call : first.callsOf(screen::draw::CallKind::Text))
    {
        CAPTURE(call.text);
        CHECK(call.box.x >= 0);
        CHECK(call.box.x + call.box.width <= screen::draw::SCREEN_WIDTH);
    }
    for (const Call& call : first.callsOf(screen::draw::CallKind::Spans))
    {
        CAPTURE(call.text);
        CHECK(call.box.x >= 0);
        CHECK(call.box.x + first.lineWidth(call.spans, call.size) <=
              screen::draw::SCREEN_WIDTH);
    }
    const std::vector<Call> painting =
        first.callsOfPicture(screen::enemyPicture("pale_crawler"));
    REQUIRE(painting.size() == 1);
    CHECK(painting[0].box.width == painting[0].box.height);
}

TEST_CASE("The journal's screen shows nothing of an enemy or a move the "
          "catalog no longer has")
{
    JournalScreen screen(realData().catalog);
    screen.reset();
    const Journal gone{{JournalEntry{"gone_beast", {"gone_move"}}}};
    const RecordingCanvas only = drawn(screen, gone);
    CHECK(!only.callsWithText(NOTHING_MET).empty());
    CHECK(drawnText(only).find("gone") == std::string::npos);

    // Among those it has, the pages are theirs alone, in the journal's order
    const Journal mixed{{JournalEntry{"gone_beast", {}},
                         JournalEntry{"pale_crawler", {"gone_move", "bite"}},
                         JournalEntry{"drip_bat", {}}}};
    const RecordingCanvas first = drawn(screen, mixed);
    const std::string text = drawnText(first);
    CHECK(text.find("Pale Crawler") != std::string::npos);
    CHECK(text.find("gone") == std::string::npos);
    CHECK(text.find("1 of 2") != std::string::npos);
    click(screen, mixed, at(first, JOURNAL_NEXT));
    CHECK(drawnText(drawn(screen, mixed)).find("Drip Bat") !=
          std::string::npos);
}
