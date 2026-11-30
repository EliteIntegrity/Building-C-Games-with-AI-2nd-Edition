// Our own tests of what the run's screens say of the save, from Chapter
// 22's review, drawn on the recording canvas: a save that failed, on the
// title and along the foot of every run screen, and the title's line for a
// run saved in a fight, which has the fight's health, as the table carried
// on from that save shows it; and from Part 4's review, a keeping of the
// volumes that failed, on the title until one works, and its music coming.
// From Chapter 30, the settings screen says so too, and the title's notes
// and its version cover none of its buttons, and from Chapter 30's seams,
// a keeping that really failed, through the save queue, is said whole,
// naming no folder beyond the program's.
#include <algorithm> // std::find, for a button's label
#include <optional>  // std::optional, for the record read back
#include <string>    // std::string, for texts
#include <vector>    // std::vector, for calls
#include "doctest/doctest.h"
#include "rules/Record.h"
#include "rules/Run.h"
#include "game/Version.h"
#include "platform/Saves.h"
#include "screen/Device.h"
#include "screen/Palette.h"
#include "screen/debug/FightScreen.h"
#include "screen/run/EndScreens.h"
#include "screen/run/PlaceScreens.h"
#include "screen/run/SettingsScreen.h"
#include "../../contracts/Chapter16Helpers.h"
#include "../../contracts/RecordingCanvas.h"

using namespace rules;
using namespace screen::run;
using screen::draw::Call;
using screen::draw::RecordingCanvas;

namespace
{

// What the game says when the run's save fails, as it would say it
const std::string FAILED = "Couldn't save the run: the disk is full";

// Whether two boxes share any unit
bool overlap(const screen::draw::Box& a, const screen::draw::Box& b)
{
    return a.x < b.x + b.width && b.x < a.x + a.width &&
           a.y < b.y + b.height && b.y < a.y + a.height;
}

}

TEST_CASE("A save that failed says so on the title, and on the run's "
          "screens, in damage's red")
{
    TitleInfo info;
    info.problem = FAILED;
    info.note = "An older save was set aside.";
    TitleScreen title;
    RecordingCanvas canvas;
    title.draw(canvas, info);
    std::vector<Call> said = canvas.callsWithText(FAILED);
    REQUIRE(said.size() == 1);
    CHECK(said[0].color == screen::DAMAGE);
    const std::vector<Call> note = canvas.callsWithText(info.note);
    REQUIRE(note.size() == 1);
    CHECK(note[0].box.y > said[0].box.y);

    // On a run's screen, along its foot, and nothing for a save that worked
    const Catalog catalog = chapter16Catalog();
    RunSetup setup = runSetupWith(lineMap({PlaceKind::Camp}));
    Run run(catalog, setup);
    REQUIRE(run.apply(Choice::path(BOSS_COLUMN)));
    CampScreen camp(catalog, setup.tuning);
    RecordingCanvas onCamp;
    camp.draw(onCamp, run);
    drawProblem(onCamp, FAILED);
    said = onCamp.callsWithText(FAILED);
    REQUIRE(said.size() == 1);
    CHECK(said[0].color == screen::DAMAGE);
    CHECK(said[0].box.y + said[0].box.height <=
          screen::draw::SCREEN_HEIGHT);
    CHECK(said[0].box.y > 652);
    RecordingCanvas fine;
    drawProblem(fine, "");
    CHECK(fine.calls().empty());
}

TEST_CASE("A run saved in a fight after a blow says the fight's health, and "
          "carries on at it")
{
    // The run's View has the fight's health only once the fight ends, so
    // the title's line takes the fight's own View's in a fight. The test's
    // husk never strikes, so the dev screen's command takes the health
    // down as a blow would, and the turn ends, as the game saves after
    const Catalog catalog = chapter16Catalog();
    const RunSetup setup = runSetupWith(lineMap());
    Run run(catalog, setup);
    REQUIRE(run.apply(Choice::path(BOSS_COLUMN)));
    REQUIRE(run.apply(Choice::setHealth(setup.health - 13, NO_TARGET)));
    REQUIRE(run.apply(Choice::endTurn()));
    REQUIRE(run.view().phase == RunPhase::Fight);
    const int health = run.fight()->view().health;
    REQUIRE(health > 0);
    REQUIRE(health < setup.health);
    CHECK(run.view().health == setup.health);
    const std::string line = savedLine(run);
    CHECK(line == "Level 1, " + zoneName(1) + ": " + std::to_string(health) +
                      " of " + std::to_string(setup.maxHealth) +
                      " health, " + std::to_string(setup.silver) +
                      " silver");

    // and carried on from its record, the line and the table say the same
    const std::optional<Record> saved =
        Record::fromText(run.record().toText());
    REQUIRE(saved.has_value());
    Run carried(catalog, setup);
    REQUIRE(replay(carried, *saved));
    CHECK(savedLine(carried) == line);
    const screen::debug::FightScreen table(catalog);
    RecordingCanvas canvas;
    table.draw(canvas, *carried.fight(), "");
    CHECK(canvas.callsWithText(std::to_string(health) + " / " +
                               std::to_string(setup.maxHealth) + " health")
              .size() == 1);
}

TEST_CASE("A keeping of the volumes that failed says so on the title, in "
          "damage's red, after the save's, and the music coming, dimly")
{
    TitleInfo info;
    info.problem = FAILED;
    info.volumesProblem = "Couldn't keep the volumes: storage is off";
    info.musicComing = true;
    TitleScreen title;
    RecordingCanvas canvas;
    title.draw(canvas, info);
    const std::vector<Call> save = canvas.callsWithText(FAILED);
    const std::vector<Call> volumes =
        canvas.callsWithText(info.volumesProblem);
    const std::vector<Call> music = canvas.callsWithText(MUSIC_COMING);
    REQUIRE(save.size() == 1);
    REQUIRE(volumes.size() == 1);
    REQUIRE(music.size() == 1);
    CHECK(volumes[0].color == screen::DAMAGE);
    CHECK(music[0].color == screen::DIM);
    CHECK(volumes[0].box.y > save[0].box.y);
    CHECK(music[0].box.y > volumes[0].box.y);
    CHECK(music[0].box.y + music[0].box.height <=
          screen::draw::SCREEN_HEIGHT);

    // Once a keeping works, and the music is here, neither is said
    info.volumesProblem.clear();
    info.musicComing = false;
    RecordingCanvas after;
    title.draw(after, info);
    CHECK(after.callsWithText("Couldn't keep the volumes: storage is off")
              .empty());
    CHECK(after.callsWithText(MUSIC_COMING).empty());
}

TEST_CASE("A keeping of the settings that failed says so on the settings "
          "screen, in damage's red, under its buttons")
{
    SettingsInfo info;
    info.problem =
        "Couldn't keep the volumes and the Field Journal: storage is off";
    const SettingsScreen settings;
    RecordingCanvas canvas;
    settings.draw(canvas, info);
    const std::vector<Call> said = canvas.callsWithText(info.problem);
    REQUIRE(said.size() == 1);
    CHECK(said[0].color == screen::DAMAGE);
    for (const Button& button : SettingsScreen::buttons(info))
    {
        CAPTURE(button.label);
        CHECK(said[0].box.y >= button.area.y + button.area.height);
    }
    CHECK(said[0].box.y + said[0].box.height <=
          screen::draw::SCREEN_HEIGHT);

    // Once a keeping works, it's said no more
    info.problem.clear();
    RecordingCanvas after;
    settings.draw(after, info);
    CHECK(after.callsOf(screen::draw::CallKind::Text).size() ==
          canvas.callsOf(screen::draw::CallKind::Text).size() - 1);
}

TEST_CASE("The title's notes and its version, in small dim words, cover "
          "none of its buttons, on either device")
{
    for (const screen::Device& device :
         {screen::WINDOWS_DEVICE, screen::BROWSER_DEVICE})
    {
        TitleInfo info;
        info.device = device;
        info.canCarryOn = true;
        info.saved = "Level 4, the upper caves: 38 of 50 health, 20 silver";
        info.crash = "The game stopped at an error last time. Its crash log "
                     "is saves\\last-crash.txt, which runner crash replays.";
        info.problem = FAILED;
        info.volumesProblem = "Couldn't keep the volumes and the Field "
                              "Journal: storage is off";
        info.note = "An older save was set aside.";
        info.musicComing = true;
        TitleScreen title;
        title.key(info);
        RecordingCanvas canvas;
        title.draw(canvas, info);

        const std::string version = std::string("Version ") + game::VERSION;
        const std::vector<Call> drawn = canvas.callsWithText(version);
        REQUIRE(drawn.size() == 1);
        CHECK(drawn[0].color == screen::DIM);
        CHECK(drawn[0].size == screen::draw::TextSize::Tiny);

        // Every line of words but the buttons' own labels, wrapped or not,
        // is clear of every button, and on the screen
        const std::vector<Button> buttons = TitleScreen::buttons(info);
        std::vector<std::string> labels;
        for (const Button& button : buttons)
        {
            labels.push_back(button.label);
        }
        int lines = 0;
        for (const Call& call :
             canvas.callsOf(screen::draw::CallKind::Text))
        {
            if (std::find(labels.begin(), labels.end(), call.text) !=
                labels.end())
            {
                continue;
            }
            ++lines;
            CAPTURE(call.text);
            CHECK(call.box.y + call.box.height <=
                  screen::draw::SCREEN_HEIGHT);
            for (const Button& button : buttons)
            {
                CAPTURE(button.label);
                CHECK_FALSE(overlap(call.box, button.area));
            }
        }
        CHECK(lines >= 9);
    }
}

TEST_CASE("From Chapter 30's seams, a keeping of the settings that really "
          "failed, through the save queue, names no folder beyond the "
          "program's, and is said whole on the settings screen and the "
          "title, in its frame")
{
    // A save in the saves folder with a name no file can have, as the
    // platform says it fails: on Windows, its file can't be opened, and in
    // a browser, it's no save a browser keeps
    const platform::SaveNumber number = platform::saveSoon(
        "seams<check>.txt", "effects 80\nmusic 60\n");
    platform::finishSaves();
    REQUIRE(platform::saveState(number) == platform::SaveState::Failed);
    const std::string problem = platform::saveProblem(number);
    CAPTURE(problem);

    // It names the file from the program's folder, as the crash log does,
    // so a player's own folders, their name among them, aren't said
    CHECK(problem.find("seams<check>.txt") != std::string::npos);
    CHECK(problem.find(platform::savesFolder()) == std::string::npos);

    // As the game says it, as it follows the saves
    const std::string note =
        "Couldn't keep the settings and the Field Journal: " + problem;
    CAPTURE(note);

    // On the settings screen, every line of it is under the buttons, and
    // inside the page's frame
    SettingsInfo shown;
    shown.problem = note;
    const SettingsScreen settings;
    RecordingCanvas page;
    settings.draw(page, shown);
    int said = 0;
    for (const Call& call : page.callsOf(screen::draw::CallKind::Text))
    {
        if (call.color != screen::DAMAGE)
        {
            continue;
        }
        ++said;
        CAPTURE(call.text);
        CHECK(note.find(call.text) != std::string::npos);
        CHECK(call.box.y + call.box.height <=
              PAGE_FRAME.y + PAGE_FRAME.height);
        for (const Button& button : SettingsScreen::buttons(shown))
        {
            CHECK(call.box.y >= button.area.y + button.area.height);
        }
    }
    CHECK(said >= 1);

    // and on the title, with the run's save failed too, clear of every
    // button, and on the screen
    for (const screen::Device& device :
         {screen::WINDOWS_DEVICE, screen::BROWSER_DEVICE})
    {
        TitleInfo info;
        info.device = device;
        info.problem = FAILED;
        info.volumesProblem = note;
        TitleScreen title;
        title.key(info);
        RecordingCanvas canvas;
        title.draw(canvas, info);
        int lines = 0;
        for (const Call& call :
             canvas.callsOf(screen::draw::CallKind::Text))
        {
            if (call.color != screen::DAMAGE)
            {
                continue;
            }
            ++lines;
            CAPTURE(call.text);
            CHECK(call.box.y + call.box.height <=
                  screen::draw::SCREEN_HEIGHT);
            for (const Button& button : TitleScreen::buttons(info))
            {
                CHECK_FALSE(overlap(call.box, button.area));
            }
        }
        CHECK(lines >= 2);
    }
}
