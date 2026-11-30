// Our own tests of the run's screens' sounds, from Chapter 20, played into
// the recording sound: a click on a button, from Chapter 30 the settings
// screen's volumes, which the title holds no longer, and the expedition
// log's clicks, how the volumes are kept, the place whose music plays at
// each level, and the cues of the run's own events as each choice is
// made, but never a fight's
#include <cstddef>   // std::size_t, for a button's place
#include <cstdint>   // std::uint32_t, for an expedition's seed
#include <string>    // std::string, for texts
#include <utility>   // std::pair, for a button and what it asks
#include <vector>    // std::vector, for the cues
#include "doctest/doctest.h"
#include "rules/Effect.h"
#include "rules/Find.h"
#include "rules/Map.h"
#include "rules/Run.h"
#include "rules/Trigger.h"
#include "screen/run/EndScreens.h"
#include "screen/run/Expeditions.h"
#include "screen/run/ExpeditionsScreen.h"
#include "screen/run/PlaceScreens.h"
#include "screen/run/RunSound.h"
#include "screen/run/Settings.h"
#include "screen/run/SettingsScreen.h"
#include "screen/run/Volumes.h"
#include "sound/Cues.h"
#include "sound/Mood.h"
#include "../../contracts/Chapter16Helpers.h"
#include "../../contracts/RecordingCanvas.h"
#include "../../contracts/RecordingSound.h"

using namespace rules;
using namespace screen::run;
using screen::draw::Box;
using screen::draw::Call;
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

// From Chapter 30: what a click on the settings screen's button at this
// place asks
Asked clickSettings(SettingsScreen& screen, const SettingsInfo& info,
                    int place)
{
    const auto at = static_cast<std::size_t>(place);
    const std::vector<Button> buttons = SettingsScreen::buttons(info);
    REQUIRE(at < buttons.size());
    const Point point = middleOf(buttons[at].area);
    screen.press(point, info);
    return screen.release(point, info);
}

// From Chapter 30: what a click on the expedition log where it drew this
// text asks
Asked clickLog(ExpeditionsScreen& screen, const std::vector<Expedition>& log,
               const std::string& text)
{
    RecordingCanvas canvas;
    screen.draw(canvas, log);
    const std::vector<Call> calls = canvas.callsWithText(text);
    REQUIRE_FALSE(calls.empty());
    const Point point = middleOf(calls[0].box);
    screen.press(point, log);
    return screen.release(point, log);
}

// A run's view at this level
RunView atLevel(int level)
{
    RunView view;
    view.level = level;
    return view;
}

// From Chapter 30's seams: whether what a title is shown holds volumes,
// as TitleInfo did until the settings screen took them
template <typename Info>
constexpr bool holdsVolumes = requires(Info info) { info.volumes; };

}

TEST_CASE("A click on a run's screen's button clicks, and a miss doesn't")
{
    const Catalog catalog = chapter16Catalog();
    RunSetup setup = runSetupWith(lineMap({PlaceKind::Camp}));
    Run run(catalog, setup);
    REQUIRE(run.apply(Choice::path(BOSS_COLUMN)));
    CampScreen screen(catalog, setup.tuning);
    RecordingSound sound;
    screen.playThrough(sound);

    screen.press(Point{2, 2}, run);
    CHECK(screen.release(Point{2, 2}, run) == Asked{});
    CHECK(sound.played().empty());

    RecordingCanvas canvas;
    screen.draw(canvas, run);
    const Point rest = middleOf(canvas.callsWithText("Rest")[0].box);
    screen.press(rest, run);
    CHECK(screen.release(rest, run) ==
          Asked{Asked::Kind::Choose, Choice::rest()});
    CHECK(sound.played() == std::vector<Cue>{Cue::UiClick});
}

TEST_CASE("The settings screen turns each volume down and up a step, as "
          "far as it goes, and the title has none")
{
    // From Chapter 30, the title's volumes went to the settings screen
    SettingsScreen screen;
    RecordingSound sound;
    screen.playThrough(sound);
    SettingsInfo info;
    CHECK(info.settings.volumes ==
          Volumes{sound::EFFECTS_VOLUME, sound::MUSIC_VOLUME});

    // The effects' down and up, and then the music's
    for (const auto& [place, volumes] :
         {std::pair{0, Volumes{70, 60}}, std::pair{1, Volumes{90, 60}},
          std::pair{2, Volumes{80, 50}}, std::pair{3, Volumes{80, 70}}})
    {
        Settings changed = info.settings;
        changed.volumes = volumes;
        Asked asked{Asked::Kind::Settings};
        asked.settings = changed;
        CHECK(clickSettings(screen, info, place) == asked);
    }
    CHECK(sound.played() == std::vector<Cue>(4, Cue::UiClick));

    // A volume at its least can't go down, nor one at its most up, and a
    // click on either plays nothing
    info.settings.volumes = Volumes{100, 0};
    CHECK(clickSettings(screen, info, 1) == Asked{});
    CHECK(clickSettings(screen, info, 2) == Asked{});
    CHECK(sound.played().size() == 4);

    // and the screen shows how loud each is
    RecordingCanvas canvas;
    screen.draw(canvas, info);
    CHECK(canvas.callsWithText("Effects").size() == 1);
    CHECK(canvas.callsWithText("100%").size() == 1);
    CHECK(canvas.callsWithText("0%").size() == 1);

    // The title has no button that changes one, and from Chapter 30's
    // seams, what it's shown holds none, as docs/SHIP.md says
    for (const Button& button : TitleScreen::buttons(TitleInfo{}))
    {
        CAPTURE(button.label);
        CHECK(button.label != "-");
        CHECK(button.label != "+");
    }
    CHECK_FALSE(holdsVolumes<TitleInfo>);
    CHECK(holdsVolumes<Settings>);
}

TEST_CASE("The expedition log plays a click for each button that does "
          "something, and nothing for one greyed out")
{
    std::vector<Expedition> log;
    for (std::uint32_t seed = 1; seed <= 3; ++seed)
    {
        Expedition one;
        one.seed = seed;
        one.version = "1.0.0";
        one.level = 4;
        one.deck = {"pick_swing"};
        log.push_back(one);
    }
    const Catalog catalog = chapter16Catalog();
    ExpeditionsScreen screen(catalog);
    RecordingSound sound;
    screen.playThrough(sound);
    screen.reset();

    // One page, so Previous and Next lead nowhere, and ask nothing
    for (const char* label : {EXPEDITIONS_PREVIOUS, EXPEDITIONS_NEXT})
    {
        CAPTURE(label);
        CHECK(clickLog(screen, log, label) == Asked{});
    }
    CHECK(sound.played().empty());

    // Opened, and back to the list, with a click each, and Escape there
    // asks for the title, with none
    CHECK(clickLog(screen, log, expeditionLine(log[2])) == Asked{});
    CHECK(clickLog(screen, log, EXPEDITIONS_BACK) == Asked{});
    CHECK(sound.played() == std::vector<Cue>(2, Cue::UiClick));
    CHECK(screen.escape() == Asked{Asked::Kind::Title});
    CHECK(sound.played().size() == 2);
}

TEST_CASE("The volumes are kept as text, and read back within range")
{
    const Volumes volumes{30, 100};
    CHECK(volumesText(volumes) == "effects 30\nmusic 100\n");
    CHECK(volumesFrom(volumesText(volumes)) == volumes);
    CHECK(volumesFrom("") == Volumes{});
    CHECK(volumesFrom("music 20\nnoise 5\neffects loud\n") ==
          Volumes{sound::EFFECTS_VOLUME, 20});
    CHECK(volumesFrom("effects 140\nmusic -10\n") == Volumes{100, 0});
    CHECK(louder(Volumes{95, 5}, false, VOLUME_STEP) == Volumes{100, 5});
    CHECK(louder(Volumes{95, 5}, true, -VOLUME_STEP) == Volumes{95, 0});
}

TEST_CASE("Each level plays its zone's music, and the bottom the boss's")
{
    using sound::Place;
    CHECK(placeOf(atLevel(0)) == Place::Upper);
    CHECK(placeOf(atLevel(1)) == Place::Upper);
    CHECK(placeOf(atLevel(ZONE_LEVELS)) == Place::Upper);
    CHECK(placeOf(atLevel(ZONE_LEVELS + 1)) == Place::Middle);
    CHECK(placeOf(atLevel(2 * ZONE_LEVELS)) == Place::Middle);
    CHECK(placeOf(atLevel(2 * ZONE_LEVELS + 1)) == Place::Deep);
    CHECK(placeOf(atLevel(LEVELS)) == Place::Deep);
    CHECK(placeOf(atLevel(BOSS_LEVEL)) == Place::Boss);
    CHECK(runMood(atLevel(6), 2) == sound::moodAt(Place::Middle, 2));
    CHECK(runMood(atLevel(BOSS_LEVEL), 0) == sound::moodAt(Place::Boss, 0));
}

TEST_CASE("The run's own events play as each choice is made, once each")
{
    const Catalog catalog = chapter16Catalog();
    RunSetup setup = runSetupWith(lineMap({PlaceKind::Camp}));
    Run run(catalog, setup);
    RecordingSound sound;
    RunCues cues;
    cues.playThrough(sound);

    // What came before it's caught up plays nothing
    cues.catchUp(run);
    cues.hear(run, catalog);
    CHECK(sound.played().empty());

    REQUIRE(run.apply(Choice::path(BOSS_COLUMN)));
    cues.hear(run, catalog);
    CHECK(sound.played() == std::vector<Cue>{Cue::RunStep});
    cues.hear(run, catalog);
    CHECK(sound.played() == std::vector<Cue>{Cue::RunStep});

    sound.clear();
    REQUIRE(run.apply(Choice::trim()));
    cues.hear(run, catalog);
    CHECK(sound.played() == std::vector<Cue>{Cue::RunTrim});
}

TEST_CASE("A fight's events are the table's, and its end's are the run's")
{
    const Catalog catalog = chapter16Catalog();
    Run run(catalog, runSetupWith(lineMap()));
    RecordingSound sound;
    RunCues cues;
    cues.playThrough(sound);
    cues.catchUp(run);

    // Going down to a fight plays the step, and none of the fight's
    REQUIRE(run.apply(Choice::path(BOSS_COLUMN)));
    REQUIRE(run.state().phase == RunPhase::Fight);
    cues.hear(run, catalog);
    CHECK(sound.played() == std::vector<Cue>{Cue::RunStep});

    // and once it's won, what its end brought plays, as it shows: from
    // Chapter 22's review, the very cues, in order, so silence can't pass
    sound.clear();
    winFight(run);
    cues.hear(run, catalog);
    CHECK(sound.played() == std::vector<Cue>{Cue::RunCoinsIn});
    CHECK(sound.timesPlayed(Cue::CombatWon) == 0);
    CHECK(sound.timesPlayed(Cue::CardsDraw) == 0);
}

TEST_CASE("A find that wakes as the hero arrives plays, though a fight's "
          "finds are the table's")
{
    // From Chapter 22's review: a Warm Stone, which heals 2 at each place
    // the hero arrives at, wakes outside any fight, so its FindWoke is the
    // run's own, and plays with the step and the healing
    Catalog catalog = chapter16Catalog();
    FindDef warm;
    warm.id = "warm_stone";
    warm.name = "Warm Stone";
    warm.text = "Heal 2 health at each place you reach";
    warm.triggers = {Trigger{Moment::PlaceEntered,
                             {Effect{EffectKind::Heal, 2, 1, Target::Self}}}};
    catalog.finds[warm.id] = warm;
    RunSetup setup = runSetupWith(lineMap({PlaceKind::Camp}));
    setup.health = 40;
    setup.finds = {"warm_stone"};
    Run run(catalog, setup);
    RecordingSound sound;
    RunCues cues;
    cues.playThrough(sound);
    cues.catchUp(run);
    REQUIRE(run.apply(Choice::path(BOSS_COLUMN)));
    cues.hear(run, catalog);
    CHECK(sound.played() ==
          std::vector<Cue>{Cue::RunStep, Cue::FindsWake, Cue::RunRest});

    // and whether a fight is under way is told by where it began and ended
    const std::vector<Event>& events = run.events();
    CHECK_FALSE(inFight(events, events.size()));
    Run fighting(catalog, runSetupWith(lineMap()));
    REQUIRE(fighting.apply(Choice::path(BOSS_COLUMN)));
    CHECK(inFight(fighting.events(), fighting.events().size()));
    CHECK_FALSE(inFight(fighting.events(), 0));
}
