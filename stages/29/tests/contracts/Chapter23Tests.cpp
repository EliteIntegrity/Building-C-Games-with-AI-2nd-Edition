// Chapter 23's tests of what the browser changes, on the screens' side, with
// real screens on the recording canvas: the Device, which is all a screen
// learns of where it runs, the title on each kind of device, the note to
// turn a phone held upright, and the pointer, a mouse or a finger alike: a
// tap that does what a click does, a long press that explains what
// pointing explains, and a pointer that leaves, as docs/PLATFORM.md says.
// The screens' buttons and what the table explains are found where they're
// drawn, so the tests don't hold the screens to a layout
#include <cstddef>       // std::size_t, for places among the buttons
#include <string>        // std::string, for texts
#include <type_traits>   // std::is_base_of_v, for what every screen is
#include <vector>        // std::vector, for buttons, calls and texts
#include "doctest/doctest.h"
#include "Chapter16Helpers.h"
#include "Chapter23Helpers.h"
#include "DataHelpers.h"
#include "RecordingCanvas.h"
#include "RecordingSound.h"
#include "rules/Fight.h"
#include "rules/Run.h"
#include "screen/Device.h"
#include "screen/debug/DevScreen.h"
#include "screen/debug/FightChoice.h"
#include "screen/debug/FightLog.h"
#include "screen/debug/FightScreen.h"
#include "screen/debug/ProblemList.h"
#include "screen/run/EndScreens.h"
#include "screen/run/MapScreen.h"
#include "screen/run/PlaceScreens.h"
#include "screen/table/CardTable.h"

using namespace screen;
using namespace screen::draw;
using screen::run::Asked;
using screen::run::TitleInfo;
using screen::run::TitleScreen;
using screen::table::CardTable;
using screen::table::Tip;

// Every screen is pointed at, so the game can tell whichever shows that the
// pointer has left
static_assert(std::is_base_of_v<Pointed, TitleScreen>);
static_assert(std::is_base_of_v<Pointed, run::ButtonScreen>);
static_assert(std::is_base_of_v<Pointed, run::MapScreen>);
static_assert(std::is_base_of_v<Pointed, run::RewardScreen>);
static_assert(std::is_base_of_v<Pointed, run::CampScreen>);
static_assert(std::is_base_of_v<Pointed, run::TraderScreen>);
static_assert(std::is_base_of_v<Pointed, run::DiscoveryScreen>);
static_assert(std::is_base_of_v<Pointed, run::CacheScreen>);
static_assert(std::is_base_of_v<Pointed, run::FightEndScreen>);
static_assert(std::is_base_of_v<Pointed, run::RunEndScreen>);
static_assert(std::is_base_of_v<Pointed, CardTable>);
static_assert(std::is_base_of_v<Pointed, debug::FightScreen>);
static_assert(std::is_base_of_v<Pointed, debug::DevScreen>);
static_assert(std::is_base_of_v<Pointed, debug::FightLog>);
static_assert(std::is_base_of_v<Pointed, debug::FightChoice>);
static_assert(std::is_base_of_v<Pointed, debug::ProblemList>);

TEST_CASE("A Device made with nothing set is Windows', and a browser "
          "changes all four of its fields")
{
    CHECK(Device{} == WINDOWS_DEVICE);
    CHECK(WINDOWS_DEVICE.canQuit);
    CHECK(WINDOWS_DEVICE.fullScreenKey);
    CHECK_FALSE(WINDOWS_DEVICE.soundWaitsForClick);
    CHECK_FALSE(WINDOWS_DEVICE.uprightNote);

    CHECK_FALSE(BROWSER_DEVICE.canQuit);
    CHECK_FALSE(BROWSER_DEVICE.fullScreenKey);
    CHECK(BROWSER_DEVICE.soundWaitsForClick);
    CHECK(BROWSER_DEVICE.uprightNote);
    CHECK(TitleInfo{}.device == WINDOWS_DEVICE);
}

TEST_CASE("On Windows, the title opens lit, as it always has, Escape quits, "
          "and it has no Full Screen button")
{
    TitleScreen title;
    sound::RecordingSound sound;
    title.playThrough(sound);
    const TitleInfo info = titleOn(WINDOWS_DEVICE);

    const RecordingCanvas canvas = drawnTitle(title, info);
    CHECK(lit(canvas));
    for (const char* label : {"New Expedition", "Carry On", "Practice Fights"})
    {
        CHECK(has(canvas.texts(), label));
    }
    CHECK_FALSE(has(canvas.texts(), LIGHT_THE_LAMP));
    CHECK_FALSE(has(canvas.texts(), FULL_SCREEN));
    CHECK(TitleScreen::buttons(info).size() == 8);

    // The first click is a click, as every one after it is
    CHECK(tap(title, info, titleButton(info, "New Expedition")) ==
          Asked{Asked::Kind::NewRun});
    CHECK(sound.played() == std::vector<sound::Cue>{sound::Cue::UiClick});
    CHECK(title.escape(info) == Asked{Asked::Kind::Quit});
    CHECK(title.key(info) == Asked{});
}

TEST_CASE("In a browser, the title opens in the Dark, and the first click "
          "lights the lamp and does nothing more")
{
    TitleScreen title;
    sound::RecordingSound sound;
    title.playThrough(sound);
    const TitleInfo info = titleOn(BROWSER_DEVICE);

    // In the Dark, with its name and the words, and not one button
    const RecordingCanvas dark = drawnTitle(title, info);
    CHECK(inTheDark(dark));
    CHECK(has(dark.texts(), "Wickdown"));
    CHECK(has(dark.texts(), LIGHT_THE_LAMP));
    for (const run::Button& button : TitleScreen::buttons(info))
    {
        CAPTURE(button.label);
        CHECK_FALSE(has(dark.texts(), button.label));
    }

    // A click on where New Expedition will be lights the lamp, plays
    // nothing, and starts nothing
    const Point fresh = titleButton(info, "New Expedition");
    CHECK(tap(title, info, fresh) == Asked{Asked::Kind::LightLamp});
    CHECK(sound.played().empty());

    // Then it's the title, lit, with Full Screen, and a click is a click
    const RecordingCanvas shown = drawnTitle(title, info);
    CHECK(lit(shown));
    CHECK_FALSE(has(shown.texts(), LIGHT_THE_LAMP));
    CHECK(has(shown.texts(), "New Expedition"));
    CHECK(has(shown.texts(), FULL_SCREEN));
    CHECK(tap(title, info, fresh) == Asked{Asked::Kind::NewRun});
    CHECK(tap(title, info, titleButton(info, FULL_SCREEN)) ==
          Asked{Asked::Kind::FullScreen});
    CHECK(sound.timesPlayed(sound::Cue::UiClick) == 2);

    // A page can't quit, so Escape asks nothing, and nor does a key
    CHECK(title.escape(info) == Asked{});
    CHECK(title.key(info) == Asked{});
}

TEST_CASE("In a browser, the first key but Escape lights the lamp, and "
          "nothing more, and Escape leaves the title in the Dark")
{
    const TitleInfo info = titleOn(BROWSER_DEVICE);
    TitleScreen byKey;
    CHECK(byKey.key(info) == Asked{Asked::Kind::LightLamp});
    CHECK(lit(drawnTitle(byKey, info)));
    CHECK(byKey.key(info) == Asked{});

    // From Chapter 25, Escape isn't one of the keys that light the lamp,
    // since a browser doesn't count it as a person's input, so a page can't
    // start its sound at it, as docs/SAME.md says. It asks what Escape asks
    // on the title, which in a browser is nothing, and the title stays in
    // the Dark, waiting for a click or another key
    TitleScreen byEscape;
    CHECK(byEscape.escape(info) == Asked{});
    const RecordingCanvas still = drawnTitle(byEscape, info);
    CHECK(inTheDark(still));
    CHECK(has(still.texts(), LIGHT_THE_LAMP));
    CHECK(byEscape.escape(info) == Asked{});
    CHECK(inTheDark(drawnTitle(byEscape, info)));
    CHECK(byEscape.key(info) == Asked{Asked::Kind::LightLamp});
    CHECK(lit(drawnTitle(byEscape, info)));

    // and a click after an Escape lights it, and does nothing more
    TitleScreen thenClick;
    CHECK(thenClick.escape(info) == Asked{});
    CHECK(tap(thenClick, info, titleButton(info, "New Expedition")) ==
          Asked{Asked::Kind::LightLamp});
    CHECK(lit(drawnTitle(thenClick, info)));

    // On a device whose sound waits but which can quit, Escape in the Dark
    // asks what Escape on the title asks there, to quit, and lights nothing,
    // and after the first key, Escape still quits
    Device waits;
    waits.soundWaitsForClick = true;
    const TitleInfo waiting = titleOn(waits);
    TitleScreen quits;
    CHECK(inTheDark(drawnTitle(quits, waiting)));
    CHECK(quits.escape(waiting) == Asked{Asked::Kind::Quit});
    CHECK(inTheDark(drawnTitle(quits, waiting)));
    CHECK(quits.key(waiting) == Asked{Asked::Kind::LightLamp});
    CHECK(quits.escape(waiting) == Asked{Asked::Kind::Quit});
}

TEST_CASE("Each of the Device's fields changes only what it says, so the "
          "title learns nothing else of where it runs")
{
    const std::vector<run::Button> windows =
        TitleScreen::buttons(titleOn(WINDOWS_DEVICE));

    // With no key for full screen, the title has Windows' buttons, and
    // Full Screen after them, which can be clicked, inside the screen,
    // over no other
    Device noKey;
    noKey.fullScreenKey = false;
    const TitleInfo info = titleOn(noKey);
    const std::vector<run::Button> buttons = TitleScreen::buttons(info);
    REQUIRE(buttons.size() == windows.size() + 1);
    for (std::size_t place = 0; place < windows.size(); ++place)
    {
        CHECK(buttons[place].label == windows[place].label);
        CHECK(buttons[place].area == windows[place].area);
    }
    const run::Button& full = buttons.back();
    CHECK(full.label == FULL_SCREEN);
    CHECK(full.allowed);
    CHECK(full.area.x >= 0);
    CHECK(full.area.y >= 0);
    CHECK(full.area.x + full.area.width <= SCREEN_WIDTH);
    CHECK(full.area.y + full.area.height <= SCREEN_HEIGHT);
    for (const run::Button& other : windows)
    {
        CAPTURE(other.label);
        const Box& a = other.area;
        const Box& b = full.area;
        CHECK((a.x + a.width <= b.x || b.x + b.width <= a.x ||
               a.y + a.height <= b.y || b.y + b.height <= a.y));
    }

    // It opens lit, since its sound needn't wait, and Escape still quits
    TitleScreen title;
    CHECK(lit(drawnTitle(title, info)));
    CHECK(tap(title, info, middleOf(full.area)) ==
          Asked{Asked::Kind::FullScreen});
    CHECK(title.escape(info) == Asked{Asked::Kind::Quit});

    // A device that can't quit, and is otherwise Windows', has Windows'
    // title, but Escape asks nothing
    Device stays;
    stays.canQuit = false;
    TitleScreen staying;
    CHECK(TitleScreen::buttons(titleOn(stays)).size() == windows.size());
    CHECK(lit(drawnTitle(staying, titleOn(stays))));
    CHECK(staying.escape(titleOn(stays)) == Asked{});
}

TEST_CASE("A window taller than it's wide shows only the note to turn the "
          "phone, on a device with the note, and never on Windows")
{
    CHECK(showsUprightNote(BROWSER_DEVICE, 390, 844));
    CHECK(showsUprightNote(BROWSER_DEVICE, 719, 720));
    CHECK_FALSE(showsUprightNote(BROWSER_DEVICE, 844, 390));
    CHECK_FALSE(showsUprightNote(BROWSER_DEVICE, 720, 720));
    CHECK_FALSE(showsUprightNote(BROWSER_DEVICE, 1920, 1080));
    CHECK_FALSE(showsUprightNote(WINDOWS_DEVICE, 390, 844));
    CHECK_FALSE(showsUprightNote(WINDOWS_DEVICE, 1280, 720));
    Device note;
    note.uprightNote = true;
    CHECK(showsUprightNote(note, 390, 844));

    // A browser can't tell a phone from a narrow window, so the note says
    // what to do with either
    CHECK(std::string(TURN_THE_PHONE) ==
          "Turn your phone sideways, or make the window wider");

    // The note fills the screen first, so nothing shows beneath it, and
    // says only that, in Huge text, in lines that each fit across the
    // screen, as the canvas wraps them
    RecordingCanvas canvas;
    drawUprightNote(canvas);
    REQUIRE_FALSE(canvas.calls().empty());
    const Call& first = canvas.calls()[0];
    CHECK(first.kind == CallKind::FillBox);
    CHECK(first.box == SCREEN);
    const std::vector<Call> lines = canvas.callsOf(CallKind::Text);
    REQUIRE_FALSE(lines.empty());
    std::string said;
    for (const Call& line : lines)
    {
        CAPTURE(line.text);
        CHECK(line.size == TextSize::Huge);
        CHECK(line.box.x >= 0);
        CHECK(line.box.x + line.box.width <= SCREEN_WIDTH);
        CHECK(canvas.lineWidth(line.text, line.size, line.weight) <=
              line.box.width);
        said += (said.empty() ? "" : " ") + line.text;
    }
    CHECK(said == TURN_THE_PHONE);
    CHECK(canvas.callsOf(CallKind::Spans).empty());
    CHECK(canvas.callsOf(CallKind::Picture).empty());
}

TEST_CASE("A tap does what a click does, on the title, the map and the card "
          "table, with nothing pointed at first")
{
    const TitleInfo info = titleOn(WINDOWS_DEVICE);
    TitleScreen title;
    CHECK(tap(title, info, titleButton(info, "Carry On")) ==
          Asked{Asked::Kind::CarryOn});
    CHECK(tap(title, info, titleButton(info, "Practice Fights")) ==
          Asked{Asked::Kind::Practice});

    const rules::Catalog catalog = chapter16Catalog();
    rules::Run run(catalog, runSetupWith(forkMap()));
    run::MapScreen map(catalog);
    const Point place = middleOf(run::MapScreen::placeArea(1, 3));
    map.press(place, run);
    CHECK(map.release(place, run) ==
          Asked{Asked::Kind::Choose, rules::Choice::path(3)});
    map.leave();

    // On the table, a mouse points before it clicks, and a finger doesn't,
    // and lifts after: a card picked up, then the Crawler, ask the same
    const rules::Fight fight = crawlerFight();
    const Point crawler = explainedAt(fight, Tip::Kind::Intention);
    CardTable mouse(realData().catalog);
    CardTable finger(realData().catalog);
    mouse.reset();
    finger.reset();
    const Point swing = cardAt(finger, fight, "Pick Swing");
    std::vector<CardTable::Asked> clicked;
    std::vector<CardTable::Asked> tapped;
    table::Ms now = START;
    for (const Point at : {swing, crawler})
    {
        mouse.point(at, fight, now);
        mouse.press(at, fight, now);
        clicked.push_back(mouse.release(at, fight, now + 80));
        finger.press(at, fight, now);
        tapped.push_back(finger.release(at, fight, now + 80));
        finger.leave();
        now += 200;
    }
    CHECK(tapped == clicked);
    REQUIRE(tapped.size() == 2);
    CHECK(tapped[0] == CardTable::Asked{});
    REQUIRE(tapped[1].kind == CardTable::Asked::Kind::Choose);
    CHECK(tapped[1].choice.kind == rules::ChoiceKind::Play);
    CHECK(tapped[1].choice.target == 0);
    REQUIRE(tapped[1].choice.card >= 0);
    CHECK(fight.view().hand[static_cast<std::size_t>(tapped[1].choice.card)]
              .id == "pick_swing");
}

TEST_CASE("A long press explains what pointing explains, as long as it's "
          "held, and isn't a click")
{
    const rules::Fight fight = crawlerFight();
    const Point crawler = explainedAt(fight, Tip::Kind::Intention);

    // What pointing at the Crawler's intention explains, and the words it
    // draws for it
    CardTable never(realData().catalog);
    never.reset();
    CardTable pointing(realData().catalog);
    pointing.reset();
    pointing.point(crawler, fight, START);
    const Tip pointed = pointing.tipShown(fight, START);
    REQUIRE(pointed.kind == Tip::Kind::Intention);
    const std::vector<std::string> words =
        added(drawnTable(pointing, fight), drawnTable(never, fight));
    REQUIRE_FALSE(words.empty());

    // A finger picks up a Pick Swing, then presses on the intention: once
    // it's held long enough, it explains just what pointing did
    CardTable held(realData().catalog);
    held.reset();
    const Point swing = cardAt(held, fight, "Pick Swing");
    held.press(swing, fight, START);
    CHECK(held.release(swing, fight, START + 80) == CardTable::Asked{});
    held.leave();
    const table::Ms from = START + 200;
    held.press(crawler, fight, from);
    CHECK(held.tipShown(fight, from + Pointed::LONG_PRESS_TIME - 1).kind ==
          Tip::Kind::None);
    CHECK(held.tipShown(fight, from + Pointed::LONG_PRESS_TIME) == pointed);
    const RecordingCanvas shown =
        drawnTable(held, fight, from + Pointed::LONG_PRESS_TIME);
    for (const std::string& line : words)
    {
        CAPTURE(line);
        CHECK(has(shown.texts(), line));
    }

    // Its release plays nothing at the Crawler, and the card stays picked
    // up, so a tap there then plays it
    const table::Ms after = from + Pointed::LONG_PRESS_TIME + 50;
    CHECK(held.release(crawler, fight, after) == CardTable::Asked{});
    held.leave();
    CHECK(held.tipShown(fight, after).kind == Tip::Kind::None);
    held.press(crawler, fight, after + 100);
    const CardTable::Asked played =
        held.release(crawler, fight, after + 180);
    CHECK(played.kind == CardTable::Asked::Kind::Choose);
    CHECK(played.choice.target == 0);
}

TEST_CASE("When the pointer leaves, every screen puts away what pointing "
          "lit or explained, and ends no press")
{
    // The title: a button lit while it's pointed at, and as though never
    // pointed at once the pointer leaves
    for (const Device& device : {WINDOWS_DEVICE, BROWSER_DEVICE})
    {
        const TitleInfo info = titleOn(device);
        TitleScreen fresh;
        TitleScreen title;
        if (device.soundWaitsForClick)
        {
            fresh.key(info);
            title.key(info);
        }
        const Point at = titleButton(info, "New Expedition");
        title.point(at);
        CHECK(firstDifference(drawnTitle(title, info),
                              drawnTitle(fresh, info)) != "");
        title.leave();
        CHECK(firstDifference(drawnTitle(title, info),
                              drawnTitle(fresh, info)) == "");

        // A press under way still clicks when it's released
        title.press(at, info);
        title.leave();
        CHECK(title.release(at, info) == Asked{Asked::Kind::NewRun});
    }

    // A run's screen of buttons: a cache's, with its Continue
    const rules::Catalog catalog = chapter16Catalog();
    const rules::Run run(catalog, runSetupWith(forkMap()));
    run::CacheScreen fresh(catalog);
    run::CacheScreen cache(catalog);
    RecordingCanvas before;
    fresh.draw(before, run);
    const std::vector<Call> words = before.callsWithText("Continue");
    REQUIRE(words.size() == 1);
    cache.point(middleOf(words[0].box));
    RecordingCanvas pointed;
    cache.draw(pointed, run);
    CHECK(firstDifference(pointed, before) != "");
    cache.leave();
    RecordingCanvas left;
    cache.draw(left, run);
    CHECK(firstDifference(left, before) == "");

    // The card table: what pointing explained is put away
    const rules::Fight fight = crawlerFight();
    CardTable never(realData().catalog);
    never.reset();
    CardTable table(realData().catalog);
    table.reset();
    table.point(explainedAt(fight, Tip::Kind::Intention), fight, START);
    CHECK(table.tipShown(fight, START).kind == Tip::Kind::Intention);
    table.leave();
    CHECK(table.tipShown(fight, START).kind == Tip::Kind::None);
    CHECK(firstDifference(drawnTable(table, fight),
                          drawnTable(never, fight)) == "");
}
