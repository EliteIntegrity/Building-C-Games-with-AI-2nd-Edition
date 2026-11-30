// Our own tests of what the run's screens say of the save, from Chapter
// 22's review, drawn on the recording canvas: a save that failed, on the
// title and along the foot of every run screen, and the title's line for a
// run saved in a fight, which has the fight's health, as the table carried
// on from that save shows it; and from Part 4's review, a keeping of the
// volumes that failed, on the title until one works, and its music coming.
#include <optional>  // std::optional, for the record read back
#include <string>    // std::string, for texts
#include <vector>    // std::vector, for calls
#include "doctest/doctest.h"
#include "rules/Record.h"
#include "rules/Run.h"
#include "screen/Palette.h"
#include "screen/debug/FightScreen.h"
#include "screen/run/EndScreens.h"
#include "screen/run/PlaceScreens.h"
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
