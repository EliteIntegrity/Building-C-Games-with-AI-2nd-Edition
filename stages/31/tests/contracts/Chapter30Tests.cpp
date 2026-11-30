// Chapter 30's tests of the player's side of a shipped game, as
// docs/SHIP.md says: the settings and their save, the title without its
// volumes, the settings screen, the card table's pace, the expedition log
// and its screen, and the help lines' words in the words part.
#include <cstddef>   // std::size_t, for places among the buttons
#include <string>    // std::string, for the words
#include <vector>    // std::vector, for the buttons and the log
#include "Chapter23Helpers.h"
#include "Chapter28Helpers.h"
#include "Chapter30Helpers.h"
#include "DataHelpers.h"
#include "RecordingCanvas.h"
#include "RecordingSound.h"
#include "TestHelpers.h"
#include "doctest/doctest.h"
#include "game/Version.h"
#include "screen/Device.h"
#include "screen/run/EndScreens.h"
#include "screen/run/Expeditions.h"
#include "screen/run/ExpeditionsScreen.h"
#include "screen/run/Settings.h"
#include "screen/run/SettingsScreen.h"
#include "screen/table/CardTable.h"
#include "words/Journal.h"
#include "words/Words.h"

using namespace screen;
using namespace screen::draw;
using namespace screen::run;

namespace
{

// The labels of these buttons, in order
std::vector<std::string> labelsOf(const std::vector<Button>& buttons)
{
    std::vector<std::string> labels;
    for (const Button& button : buttons)
    {
        labels.push_back(button.label);
    }
    return labels;
}

// Whether two boxes share any unit
bool overlap(const Box& a, const Box& b)
{
    return a.x < b.x + b.width && b.x < a.x + a.width &&
           a.y < b.y + b.height && b.y < a.y + a.height;
}

// A click on the settings screen's button at this place among its buttons
Asked tapSetting(SettingsScreen& screen, const SettingsInfo& info,
                 std::size_t place)
{
    const std::vector<Button> buttons = SettingsScreen::buttons(info);
    REQUIRE(place < buttons.size());
    const Point at = middleOf(buttons[place].area);
    screen.press(at, info);
    return screen.release(at, info);
}

// What a click asks that sets these settings
Asked setting(const Settings& settings)
{
    Asked asked{Asked::Kind::Settings};
    asked.settings = settings;
    return asked;
}

// A click on the expedition log where this text was drawn
Asked tapText(ExpeditionsScreen& screen, const std::vector<Expedition>& log,
              const std::string& text)
{
    RecordingCanvas canvas;
    screen.draw(canvas, log);
    const std::vector<Call> calls = canvas.callsWithText(text);
    REQUIRE_FALSE(calls.empty());
    const Point at = middleOf(calls[0].box);
    screen.press(at, log);
    return screen.release(at, log);
}

// The text drawn of the expedition log as it is now
std::string logDrawn(const ExpeditionsScreen& screen,
                     const std::vector<Expedition>& log)
{
    RecordingCanvas canvas;
    screen.draw(canvas, log);
    return drawnText(canvas);
}

}

TEST_CASE("The settings are kept in settings.txt, the pace and full screen "
          "after the volumes, and an older save is at the normal pace, in a "
          "window")
{
    const words::Journal journal = words::journalFrom("met pale_crawler\n");
    REQUIRE_FALSE(journal.entries.empty());
    Settings settings;
    settings.volumes = Volumes{70, 40};
    settings.pace = Pace::Fast;
    settings.fullScreen = true;
    const std::string text = settingsText(settings, journal);
    CHECK(text == "effects 70\nmusic 40\npace fast\nfull_screen on\n" +
                      words::journalText(journal));
    CHECK(settingsText(Settings{}, words::Journal{}) ==
          "effects 80\nmusic 60\npace normal\nfull_screen off\n");

    // Each reads its own lines back, and passes by the others'
    CHECK(settingsFrom(text) == settings);
    CHECK(volumesFrom(text) == settings.volumes);
    CHECK(words::journalFrom(text) == journal);

    // A save from before Chapter 30, and lines it doesn't know
    const Settings older =
        settingsFrom("effects 30\nmusic 100\nmet pale_crawler\n");
    CHECK(older.volumes == Volumes{30, 100});
    CHECK(older.pace == Pace::Normal);
    CHECK_FALSE(older.fullScreen);
    CHECK(settingsFrom("pace slow\nfull_screen maybe\n") == Settings{});
    CHECK(settingsFrom("") == Settings{});
}

TEST_CASE("The title has no volumes, opens the expedition log and the "
          "settings, and shows the version")
{
    const TitleInfo windows = titleOn(WINDOWS_DEVICE);
    const std::vector<std::string> labels = {
        "New Expedition", "Carry On", "Practice Fights",
        words::FIELD_JOURNAL, EXPEDITION_LOG, SETTINGS};
    CHECK(labelsOf(TitleScreen::buttons(windows)) == labels);

    // In a browser, Full Screen comes last, as it did
    TitleInfo browser = titleOn(BROWSER_DEVICE);
    std::vector<std::string> withFull = labels;
    withFull.push_back(FULL_SCREEN);
    CHECK(labelsOf(TitleScreen::buttons(browser)) == withFull);

    // Placed again: each inside the screen, a finger's height, apart from
    // the others, and clear of the title's name and its lines
    const std::vector<Button> all = TitleScreen::buttons(browser);
    for (std::size_t one = 0; one < all.size(); ++one)
    {
        const Box& box = all[one].area;
        CAPTURE(all[one].label);
        CHECK(box.x >= 0);
        CHECK(box.y >= 0);
        CHECK(box.x + box.width <= SCREEN_WIDTH);
        CHECK(box.y + box.height <= SCREEN_HEIGHT);
        CHECK(box.height >= 48);
        CHECK(box.y >= 320);
        for (std::size_t other = one + 1; other < all.size(); ++other)
        {
            CHECK_FALSE(overlap(box, all[other].area));
        }
    }

    // Each asks what it opens, with a click
    TitleScreen title;
    sound::RecordingSound sound;
    title.playThrough(sound);
    CHECK(tap(title, windows, titleButton(windows, EXPEDITION_LOG)) ==
          Asked{Asked::Kind::Expeditions});
    CHECK(tap(title, windows, titleButton(windows, SETTINGS)) ==
          Asked{Asked::Kind::OpenSettings});
    CHECK(sound.played() ==
          std::vector<sound::Cue>{sound::Cue::UiClick, sound::Cue::UiClick});

    // No volume is drawn or changed on it, and the version is drawn
    const RecordingCanvas canvas = drawnTitle(title, windows);
    CHECK_FALSE(has(canvas.texts(), "Effects"));
    CHECK_FALSE(has(canvas.texts(), "80%"));
    CHECK(has(canvas.texts(), std::string("Version ") + game::VERSION));

    // and from the shipping side, where the last crash's log is, if any
    TitleInfo crashed = windows;
    crashed.crash = "The game stopped at an error last time.";
    CHECK(drawnText(drawnTitle(title, crashed)).find(crashed.crash) !=
          std::string::npos);
}

TEST_CASE("The settings screen changes the volumes, the pace and full "
          "screen, and goes back to the title")
{
    SettingsScreen screen;
    sound::RecordingSound sound;
    screen.playThrough(sound);
    screen.reset();
    SettingsInfo info;
    info.device = BROWSER_DEVICE;
    REQUIRE(labelsOf(SettingsScreen::buttons(info)) ==
            std::vector<std::string>{"-", "+", "-", "+", PACE_NORMAL,
                                     PACE_FAST, FULL_SCREEN, SETTINGS_BACK});

    // What it shows, as the settings are
    const std::string shown = [&]
    {
        RecordingCanvas canvas;
        screen.draw(canvas, info);
        return drawnText(canvas);
    }();
    for (const char* words :
         {"Effects", "Music", "80%", "60%", "Pace", "Full screen", "Off"})
    {
        CAPTURE(words);
        CHECK(shown.find(words) != std::string::npos);
    }

    // Each volume a step down or up, the effects' first
    Settings louder = info.settings;
    louder.volumes.effects += VOLUME_STEP;
    CHECK(tapSetting(screen, info, 1) == setting(louder));
    Settings quieter = info.settings;
    quieter.volumes.music -= VOLUME_STEP;
    CHECK(tapSetting(screen, info, 2) == setting(quieter));

    // The pace, and full screen, which the game switches at the click
    Settings fast = info.settings;
    fast.pace = Pace::Fast;
    CHECK(tapSetting(screen, info, 5) == setting(fast));
    CHECK(tapSetting(screen, info, 6) == Asked{Asked::Kind::FullScreen});
    CHECK(tapSetting(screen, info, 7) == Asked{Asked::Kind::Title});
    CHECK(screen.escape() == Asked{Asked::Kind::Title});
    CHECK(sound.played().size() == 5);

    // At the top, "+" can't be clicked, and the pace set can't be chosen
    // again; on Windows full screen is there too
    SettingsInfo loud;
    loud.settings.volumes = Volumes{100, 100};
    loud.settings.pace = Pace::Fast;
    loud.settings.fullScreen = true;
    const std::vector<Button> buttons = SettingsScreen::buttons(loud);
    REQUIRE(buttons.size() == 8);
    CHECK(buttons[0].allowed);
    CHECK_FALSE(buttons[1].allowed);
    CHECK_FALSE(buttons[3].allowed);
    CHECK(buttons[4].allowed);
    CHECK_FALSE(buttons[5].allowed);
    RecordingCanvas onCanvas;
    screen.draw(onCanvas, loud);
    CHECK(has(onCanvas.texts(), "On"));
}

TEST_CASE("At the fast pace, the card table plays a choice out in half the "
          "time, beat for beat")
{
    const PlayedOut normal = playedOutAt(Pace::Normal);
    const PlayedOut fast = playedOutAt(Pace::Fast);
    REQUIRE(normal.time > 100);
    CHECK(fast.time * 100 <= normal.time * FAST_PACE_PERCENT + 1000);
    CHECK(fast.time * 100 >= normal.time * FAST_PACE_PERCENT - 1000);

    // The same beats, with the same cues, in the same order, and the same
    // numbers at the end, so nothing but the time changed
    CHECK_FALSE(normal.cues.empty());
    CHECK(fast.cues == normal.cues);
    CHECK_FALSE(normal.differed);
    CHECK_FALSE(fast.differed);
    CHECK(pacePercent(Pace::Normal) == 100);
    CHECK(pacePercent(Pace::Fast) == 50);
}

TEST_CASE("A finished expedition's log: its seed, how far, how it ended, "
          "its deck and finds, and the version")
{
    const auto run = finishedRun(3);
    const rules::RunView view = run->view();
    const Expedition expedition = expeditionOf(*run, game::VERSION);
    CHECK(expedition.seed == 3);
    CHECK(expedition.version == game::VERSION);
    CHECK(expedition.won == (view.phase == rules::RunPhase::Won));
    CHECK(expedition.level == view.level);
    CHECK(expedition.deck == view.deck);
    CHECK(expedition.finds == view.finds);
    CHECK(expeditionsFrom(expeditionsText({expedition})) ==
          std::vector<Expedition>{expedition});

    // As the log writes one
    Expedition written = madeUp(2427993167u, 7, {"pick_swing", "brace"},
                                {"spare_wick", "lucky_carabiner"});
    written.finds[1].broken = true;
    CHECK(expeditionText(written) ==
          std::string("expedition 2427993167\nversion ") + game::VERSION +
              "\nended lost\nlevel 7\ncard pick_swing\ncard brace\n"
              "find spare_wick\nfind lucky_carabiner broken\n");

    // A run still going is no expedition yet
    const content::Content& data = realData();
    const rules::Run going(
        data.catalog,
        rules::newRun(data.catalog, data.tuning.run, data.tuning.startingDeck,
                      data.tuning.startingHealth, 3, data.fingerprint));
    CHECK(expeditionOf(going, game::VERSION) == Expedition{});
}

TEST_CASE("The expedition log keeps the newest 50, newest first")
{
    std::vector<Expedition> log;
    for (std::uint32_t seed = 1; seed <= 55; ++seed)
    {
        log = withExpedition(log, madeUp(seed, 3, {"brace"}, {}));
    }
    REQUIRE(log.size() == static_cast<std::size_t>(MOST_EXPEDITIONS));
    CHECK(log.front().seed == 55);
    CHECK(log.back().seed == 6);
    CHECK(expeditionsFrom(expeditionsText(log)) == log);

    // Read back, lines it doesn't know are passed by, and an empty text
    // holds none
    const std::string text = "noise\n" + expeditionText(log[0]) +
                             "colour blue\n" + expeditionText(log[1]);
    CHECK(expeditionsFrom(text) ==
          std::vector<Expedition>{log[0], log[1]});
    CHECK(expeditionsFrom("").empty());

    // No more than 50 are read
    std::string more;
    for (std::uint32_t seed = 1; seed <= 52; ++seed)
    {
        more += expeditionText(madeUp(seed, 2, {"brace"}, {}));
    }
    const std::vector<Expedition> read = expeditionsFrom(more);
    REQUIRE(read.size() == static_cast<std::size_t>(MOST_EXPEDITIONS));
    CHECK(read.front().seed == 1);
}

TEST_CASE("The expedition log's screen lists them newest first, and opens "
          "one, with its deck and finds")
{
    CHECK(expeditionLine(madeUp(7, 5, {}, {})) ==
          "Seed 7: lost on level 5, the flooded middle");
    Expedition won = madeUp(9, rules::LEVELS + 1, {}, {});
    won.won = true;
    CHECK(expeditionLine(won) == "Seed 9: won at the bottom of the cave");
    CHECK(expeditionLine(madeUp(8, rules::LEVELS + 1, {}, {})) ==
          "Seed 8: lost at the bottom of the cave");

    ExpeditionsScreen screen(realData().catalog);
    sound::RecordingSound sound;
    screen.playThrough(sound);
    screen.reset();
    CHECK(logDrawn(screen, {}).find(std::string(NO_EXPEDITIONS).substr(
              0, 26)) != std::string::npos);

    // Twelve, newest first, seed 12 to seed 1: the first page holds ten
    std::vector<Expedition> log;
    for (std::uint32_t seed = 12; seed >= 1; --seed)
    {
        log.push_back(madeUp(seed, 2, {"pick_swing", "pick_swing", "brace"},
                             {"spare_wick"}));
    }
    REQUIRE(log.size() == 12);
    const std::string first = logDrawn(screen, log);
    CHECK(first.find(expeditionLine(log[0])) != std::string::npos);
    CHECK(first.find(expeditionLine(log[9])) != std::string::npos);
    CHECK(first.find(expeditionLine(log[10])) == std::string::npos);
    CHECK(tapText(screen, log, EXPEDITIONS_NEXT) == Asked{});
    CHECK(logDrawn(screen, log).find(expeditionLine(log[10])) !=
          std::string::npos);
    CHECK(tapText(screen, log, EXPEDITIONS_PREVIOUS) == Asked{});

    // One opened: its deck, each card once with how many, its finds and
    // its version; Back goes to the list, and Back again to the title
    CHECK(tapText(screen, log, expeditionLine(log[0])) == Asked{});
    const std::string opened = logDrawn(screen, log);
    CHECK(opened.find("Pick Swing x2") != std::string::npos);
    CHECK(opened.find("Brace x1") != std::string::npos);
    CHECK(opened.find("Spare Wick") != std::string::npos);
    CHECK(opened.find(game::VERSION) != std::string::npos);
    CHECK(screen.escape() == Asked{});
    CHECK(logDrawn(screen, log).find(expeditionLine(log[1])) !=
          std::string::npos);
    CHECK(tapText(screen, log, EXPEDITIONS_BACK) ==
          Asked{Asked::Kind::Title});
    CHECK(sound.played().size() == 4);
}

TEST_CASE("The card table's help lines and aim line are the words part's")
{
    CHECK(words::playHelp() ==
          "Click a card to pick it up, or drag it to play it.");
    CHECK(words::nextMoveHelp() ==
          "Over each enemy is the move it makes when you end your turn.");

    const rules::Fight fight = crawlerFight();
    const rules::Catalog& catalog = realData().catalog;
    CHECK(words::aimWords("pick_swing", fight.view(), 0, catalog) ==
          "Pick Swing at the Pale Crawler: Deal 5 damage");
    CHECK(words::aimWords("no_such_card", fight.view(), 0, catalog) == "");
    CHECK(words::aimWords("pick_swing", fight.view(), 3, catalog) == "");

    // The table says them, on a fight's first turn
    screen::table::CardTable table(catalog);
    table.reset();
    const RecordingCanvas canvas = drawnTable(table, fight);
    CHECK(has(canvas.texts(), words::playHelp()));
    CHECK(has(canvas.texts(), words::nextMoveHelp()));
}
