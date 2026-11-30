// Our own tests of the Field Journal's screens, from Chapter 28, drawn on
// the recording canvas: the title's button that opens it, on every device,
// and the journal's pages, its greyed-out buttons, its clicks and what it
// leaves out, and from the look survey, its list of the creatures met, as
// docs/JOURNAL.md says.
#include <algorithm> // std::sort and others, to read what's drawn
#include <string>    // std::string, for labels and texts
#include <vector>    // std::vector, for buttons and calls
#include "doctest/doctest.h"
#include "screen/Device.h"
#include "screen/Palette.h"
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

// The list: each name of the real data's enemies drawn wholly to the left
// of the page's painting, the one picture drawn, from the top
std::vector<Call> listed(const RecordingCanvas& canvas)
{
    const std::vector<Call> pictures =
        canvas.callsOf(screen::draw::CallKind::Picture);
    REQUIRE(pictures.size() == 1);
    std::vector<Call> names;
    for (const auto& [id, enemy] : realData().catalog.enemies)
    {
        for (const Call& call : canvas.callsWithText(enemy.name))
        {
            if (call.box.x + call.box.width <= pictures.front().box.x)
            {
                names.push_back(call);
            }
        }
    }
    std::sort(names.begin(), names.end(), [](const Call& a, const Call& b)
              { return a.box.y < b.box.y; });
    return names;
}

// The middle of the name at this place in the list, from the top, which
// must be there
Point listedAt(const RecordingCanvas& canvas, std::size_t place)
{
    const std::vector<Call> names = listed(canvas);
    REQUIRE(names.size() > place);
    return middleOf(names[place].box);
}

// The text of each of these calls, in order
std::vector<std::string> textsOf(const std::vector<Call>& calls)
{
    std::vector<std::string> texts(calls.size());
    std::transform(calls.begin(), calls.end(), texts.begin(),
                   [](const Call& call) { return call.text; });
    return texts;
}

// The names in the list with a brass edge drawn round them, as the page
// shown is marked
std::vector<std::string> marked(const RecordingCanvas& canvas)
{
    std::vector<std::string> found;
    for (const Call& name : listed(canvas))
    {
        for (const Call& edge :
             canvas.callsOf(screen::draw::CallKind::OutlineBox))
        {
            if (edge.color == screen::BRASS &&
                edge.box.contains(middleOf(name.box)))
            {
                found.push_back(name.text);
            }
        }
    }
    return found;
}

// How many boxes filled over this point
int filledAt(const RecordingCanvas& canvas, Point point)
{
    const std::vector<Call> fills =
        canvas.callsOf(screen::draw::CallKind::FillBox);
    return static_cast<int>(std::count_if(
        fills.begin(), fills.end(),
        [point](const Call& fill) { return fill.box.contains(point); }));
}

// A journal that has met every enemy of the real data, more than the list
// holds at once, in the catalog's order, with no move seen
Journal everyEnemy()
{
    Journal every;
    for (const auto& [id, enemy] : realData().catalog.enemies)
    {
        every.entries.push_back(JournalEntry{id, {}});
    }
    return every;
}

// The names of a journal's enemies, in its order
std::vector<std::string> namesIn(const Journal& journal)
{
    std::vector<std::string> names(journal.entries.size());
    std::transform(
        journal.entries.begin(), journal.entries.end(), names.begin(),
        [](const JournalEntry& entry)
        { return realData().catalog.findEnemy(entry.enemy)->name; });
    return names;
}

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
          "catalog no longer has, and says so in words a phone can read")
{
    JournalScreen screen(realData().catalog);
    screen.reset();
    const Journal gone{{JournalEntry{"gone_beast", {"gone_move"}}}};
    const RecordingCanvas only = drawn(screen, gone);
    CHECK(drawnText(only).find(NOTHING_MET) != std::string::npos);
    CHECK(drawnText(only).find("gone") == std::string::npos);

    // What it says then reads on a phone: wrapped above its buttons, inside
    // the screen, and as large as a page's moves at least
    const Box back = only.callsWithText(JOURNAL_BACK).at(0).box;
    for (const Call& line : only.callsOf(screen::draw::CallKind::Text))
    {
        if (std::string(NOTHING_MET).find(line.text) != std::string::npos)
        {
            CAPTURE(line.text);
            CHECK(line.size >= screen::draw::TextSize::Small);
            CHECK(line.box.x + only.lineWidth(line.text, line.size,
                                              line.weight) <= RIGHT);
            CHECK(line.box.y + line.box.height <= back.y);
        }
    }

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

TEST_CASE("The journal lists the creatures met down the left of the page, "
          "in its order, and never one not met")
{
    JournalScreen screen(realData().catalog);
    const RecordingCanvas first = drawn(screen, THREE);
    CHECK(textsOf(listed(first)) == namesIn(THREE));
    for (const auto& [id, enemy] : realData().catalog.enemies)
    {
        CAPTURE(id);
        CHECK(first.callsWithText(enemy.name).empty() ==
              !words::hasMet(THREE, id));
    }

    // The page keeps its large painting, and nothing listed is gone
    const Call painting =
        first.callsOf(screen::draw::CallKind::Picture).front();
    CHECK(painting.box.width >= 400);
    const Journal mixed{{JournalEntry{"gone_beast", {}},
                         JournalEntry{"drip_bat", {}}}};
    CHECK(textsOf(listed(drawn(screen, mixed))) ==
          std::vector<std::string>{"Drip Bat"});
}

TEST_CASE("A click on a name in the journal's list opens its page, which "
          "the list marks")
{
    JournalScreen screen(realData().catalog);
    RecordingSound sound;
    screen.playThrough(sound);
    const RecordingCanvas first = drawn(screen, THREE);
    CHECK(marked(first) == std::vector<std::string>{"Pale Crawler"});
    CHECK(click(screen, THREE, listedAt(first, 2)) == Asked{});
    CHECK(screen.page() == 2);
    CHECK(sound.played() == std::vector<Cue>{Cue::UiClick});
    const RecordingCanvas moth = drawn(screen, THREE);
    CHECK(!moth.callsOfPicture(screen::enemyPicture("wick_moth")).empty());
    CHECK(marked(moth) == std::vector<std::string>{"Wick Moth"});

    // Previous moves the mark with the page, and a click on the name of
    // the page shown does nothing, as a greyed-out button does
    click(screen, THREE, at(moth, JOURNAL_PREVIOUS));
    const RecordingCanvas bat = drawn(screen, THREE);
    CHECK(marked(bat) == std::vector<std::string>{"Drip Bat"});
    CHECK(click(screen, THREE, listedAt(bat, 1)) == Asked{});
    CHECK(screen.page() == 1);
    CHECK(sound.timesPlayed(Cue::UiClick) == 2);
}

TEST_CASE("The journal's list reads on a phone, clear of the page and the "
          "buttons, with a finger's room for each name")
{
    JournalScreen screen(realData().catalog);
    for (const Journal& journal : {THREE, everyEnemy()})
    {
        const RecordingCanvas canvas = drawn(screen, journal);
        const std::vector<Call> names = listed(canvas);
        REQUIRE(names.size() >= 3);
        for (std::size_t place = 0; place < names.size(); ++place)
        {
            const Call& name = names[place];
            CAPTURE(name.text);
            CHECK(name.size >= screen::draw::TextSize::Small);
            CHECK(name.box.x >= 0);
            CHECK(name.box.y + name.box.height <=
                  screen::draw::SCREEN_HEIGHT);
            CHECK(name.box.x + canvas.lineWidth(name.text, name.size,
                                                name.weight) <=
                  name.box.x + name.box.width);
            if (place > 0)
            {
                CHECK(name.box.y - names[place - 1].box.y >= 40);
            }
            for (const Call& other :
                 canvas.callsOf(screen::draw::CallKind::Text))
            {
                CAPTURE(other.text);
                CHECK((other.place == name.place ||
                       !overlap(name.box, other.box)));
            }
        }
    }
}

TEST_CASE("A list longer than the screen turns with Previous and Next, so "
          "every creature met can be reached")
{
    JournalScreen screen(realData().catalog);
    const Journal every = everyEnemy();
    const int count = static_cast<int>(every.entries.size());
    const std::vector<std::string> names = namesIn(every);
    const RecordingCanvas first = drawn(screen, every);
    CHECK(listed(first).size() < every.entries.size());
    CHECK(!first.callsWithText(JOURNAL_MORE_AFTER).empty());

    // Next walks down the list, and on to its next part, marking each
    std::vector<std::string> reached;
    for (int page = 0; page < count; ++page)
    {
        const RecordingCanvas now = drawn(screen, every);
        CHECK(marked(now) == std::vector<std::string>{
                                 names[static_cast<std::size_t>(page)]});
        for (const std::string& name : textsOf(listed(now)))
        {
            if (std::find(reached.begin(), reached.end(), name) ==
                reached.end())
            {
                reached.push_back(name);
            }
        }
        click(screen, every, at(now, JOURNAL_NEXT));
    }
    CHECK(reached == names);

    // The last part says there are more before it, and a click on its
    // first name opens that one's page
    const RecordingCanvas last = drawn(screen, every);
    CHECK(!last.callsWithText(JOURNAL_MORE_BEFORE).empty());
    click(screen, every, listedAt(last, 0));
    CHECK(screen.page() == count - static_cast<int>(listed(last).size()));

    // Previous from there turns the list back to the part before it
    click(screen, every, at(drawn(screen, every), JOURNAL_PREVIOUS));
    const RecordingCanvas back = drawn(screen, every);
    const int shown = static_cast<int>(listed(back).size());
    REQUIRE(shown <= screen.page() + 1);
    CHECK(textsOf(listed(back)) ==
          std::vector<std::string>(names.begin() + screen.page() + 1 - shown,
                                   names.begin() + screen.page() + 1));
    CHECK(marked(back) ==
          std::vector<std::string>{names[static_cast<std::size_t>(
              screen.page())]});
}

TEST_CASE("The name in the journal's list that the pointer is on is lit, "
          "until it leaves")
{
    JournalScreen screen(realData().catalog);
    const Point bat = listedAt(drawn(screen, THREE), 1);
    const int unlit = filledAt(drawn(screen, THREE), bat);
    screen.point(bat);
    CHECK(filledAt(drawn(screen, THREE), bat) > unlit);
    screen.leave();
    CHECK(filledAt(drawn(screen, THREE), bat) == unlit);
}
