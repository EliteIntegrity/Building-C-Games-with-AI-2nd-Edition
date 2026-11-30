// The game, from Chapter 16: a whole run, from the title down the map to the
// boss, or a fall, wiring the parts together.
#pragma once
#include <cstdint>   // std::uint32_t and std::uint64_t, for seeds and data
#include <optional>  // std::optional, for a run that's still to start
#include <string>    // std::string, for notes
#include <vector>    // std::vector, for the expedition log
#include <SDL3/SDL.h>
#include "DebugFight.h"
#include "DeviceApp.h"
#include "content/Load.h"
#include "platform/Saves.h"
#include "rules/Catalog.h"
#include "rules/Choice.h"
#include "rules/Run.h"
#include "screen/debug/DevScreen.h"
#include "screen/debug/FightLog.h"
#include "screen/debug/FightScreen.h"
#include "screen/draw/Fonts.h"
#include "screen/run/EndScreens.h"
#include "screen/run/Expeditions.h"
#include "screen/run/ExpeditionsScreen.h"
#include "screen/run/JournalScreen.h"
#include "screen/run/MapScreen.h"
#include "screen/run/PlaceScreens.h"
#include "screen/run/RunSound.h"
#include "screen/run/Settings.h"
#include "screen/run/SettingsScreen.h"
#include "screen/run/Volumes.h"
#include "sound/MixerSound.h"
#include "words/Journal.h"

namespace game
{

// From Chapter 16, the game: a whole run, from the title down the map to
// the boss, or a fall. It wires the parts together: the rules' run, the
// screens that show it and turn clicks into what they ask, and the save.
//
// It starts at the title, which offers a new expedition, to carry on the
// saved run, if there's one that replays in this version of the game and
// data and isn't over, and the practice fights, DebugFight, which take
// their cards back as a run's fights don't. Then it shows the screen for
// the run's phase: the map; the run's fight on the card table, with its
// log on its button or L, and the dev screen on F1; the cards offered; a
// camp; a trader; or a discovery; and what a cache held. It makes the
// choices they ask for, and saves the run's record after every one, in the
// saves folder, so the title can carry it on. A fight stays on the table
// once it's over, so its last blows play out, until its Continue shows
// what its end did, and the rewards; and as the run ends, it shows its
// expedition log, which it saves too, as expedition-<seed>.txt. Escape
// goes back to the fight from its log or the dev screen, closes a pile
// being looked through, goes back to the title from anywhere else, and on
// the title, from Chapter 23, asks what the title says, which closes the
// game where it can quit.
//
// From Chapter 23, it's on its device, as DeviceApp says, and hands the
// title the Device, in its TitleInfo. Where the sound waits for the first
// click or key, it starts the sound only once the title asks LightLamp; it
// switches full screen when the title asks FullScreen; and in a browser it
// makes only the saves a browser keeps, run.txt and settings.txt, and from
// Chapter 30 expeditions.txt, as docs/PLATFORM.md says: no expedition on
// its own, no run set aside, and no record from the dev screen, which says
// that a browser keeps none.
//
// From Chapter 20, it plays the game's sounds and music through the real
// sound, a MixerSound, which every screen plays through: each sets its
// cues, and the game sets the mood every frame, the title's at full Light,
// and in a run, the place's where the hero is, at the Light the card table
// shows in a fight, and the lamp's level elsewhere. The title changed the
// two volumes until Chapter 30, and the settings screen does from then,
// which it keeps between runs in the saves folder, as settings.txt.
//
// From Chapter 28, it keeps the Field Journal, as docs/JOURNAL.md says: it
// reads it from settings.txt as it starts, notes every choice that starts
// a fight or is made in one, in a run and in the practice fights, saves the
// settings whole after each choice that put anything new in it, as it does
// whenever the volumes change, and hands the card table its journal, so a
// seen move's tip says what the move does. The title's Field Journal
// button shows the journal's screen, whose Back, and Escape, go back to
// the title.
//
// From Chapter 30, as docs/SHIP.md says, the title's Settings button shows
// the settings screen, which sets the volumes, the card table's pace, at
// which the run's table and the practice fights' play, and full screen,
// which the game switches as it handles the click, and the title's
// Expedition Log button shows the expedition log's screen, with the log
// the game keeps. Whether the game is full screen is followed as the
// window says it changes, by F11, a button or the browser's own keys, and
// kept with the settings; on Windows the game opens full screen when the
// settings say so
class RunGame : public DeviceApp
{
public:
    // Starts at the title, with the catalog, the tuning and the
    // fingerprint from the data files, drawing with these fonts. A run
    // started from the tuning must be one that checkRunSetup() passes
    RunGame(rules::Catalog catalog, content::Tuning tuning,
            std::uint64_t fingerprint, screen::draw::Fonts fonts);

    // The run and the screens point to the catalog kept here, so a copy's
    // would point to the wrong one. There are no copies
    RunGame(const RunGame&) = delete;
    RunGame& operator=(const RunGame&) = delete;

    // The window's title, "Wickdown"
    const char* title() const override;

    // From Part 6's review: as the game closes as the player asked, waits
    // for its saves, and while the run's last save has failed, says so in
    // SDL's log and in SDL's own box, with Try Again and Leave, as
    // screen::run::settleLastSave() says, as docs/SHIP.md says
    void closing() override;

    // From Part 6's review, for the release check alone: every picture in
    // screen::PICTURES, every cue and every place's music, named as the
    // game loads them, for the platform's load check, as platform::App's
    // filesToLoad() says
    CheckFiles filesToLoad() const override;

    // From Part 6's review, for the release check alone: opens the practice
    // fights and starts the one the crash check knows, as
    // DebugFight::startCheckFight() does
    bool startCheckFight() override;

protected:
    // Hands each event to the screen that shows now, and does what it asks.
    // Returns false, which closes the game, when the title asks Quit, as
    // Escape there does where the game can quit
    bool handleShown(const SDL_Event& event) override;

    // From Chapter 23: the screen that shows now, for DeviceApp to tell
    // when the pointer leaves
    screen::Pressable* shown() override;

    // Draws the screen that shows now
    void drawShown(screen::draw::Canvas& canvas) override;

    // From Chapter 20: sets the mood every frame, as playSound() does, with
    // the note to turn a phone or a screen showing
    void carryOn() override;

    // From Part 4's review: the title, lit or in the Dark, while it shows,
    // and otherwise something else, for the page in a browser
    platform::Shows shownShows() const override;

    // From Chapter 30: the window has gone full screen, or left it, so the
    // settings screen shows it, and the settings keep it, as it was last
    // switched
    void switchedFullScreen(bool full) override;

private:
    // What shows: the title; the run, by its phase; a fight's log or the
    // dev screen over it; what a cache held; what a fight's end did; the
    // run's end; the practice fights; from Chapter 28, the Field Journal;
    // or from Chapter 30, the settings or the expedition log
    enum class Mode
    {
        Title,
        Run,
        Log,
        Dev,
        Cache,
        FightEnd,
        End,
        Practice,
        Journal,
        Settings,
        Expeditions,
    };

    // Reads the saved run, and carries it on if it replays, and isn't over.
    // From Chapter 22's review, one from another version of the rules is
    // set aside, renamed run-<seed>-version-<its version>.txt, but in a
    // browser, and the title says so, as screen::run::savedRun() says
    void loadRun();

    // Says on the title what the saved run is, if there's one to carry on,
    // and what went wrong with the last save, if it did
    void describeSave();

    // From Chapter 30: tells the platform what's in play on the title, for
    // a crash log: the run Carry On would play, or with none, nothing, as
    // the game starts, and from Chapter 30's seams whenever the title
    // shows, as after the practice fights, which tell it of their own
    void noteTitleInPlay() const;

    // Starts a new run, from a seed the last one didn't have, and saves it
    void newRun();

    // Shows this, starting each screen afresh
    void show(Mode mode);

    // Does what a click on one of the run's screens, or the title, asks
    void act(const screen::run::Asked& asked);

    // From Chapter 23: does what the title asks, at this event, which only
    // it asks: Quit, returning false, FullScreen, switching full screen as
    // the click is handled, and LightLamp, starting the sound. Anything
    // else it does as act() does, returning true
    bool actOnTitle(const screen::run::Asked& asked, const SDL_Event& event);

    // Does what a click on the run's fight asks
    void act(const screen::debug::FightScreen::Asked& asked);

    // Does what a click on the dev screen asks
    void act(const screen::debug::DevScreen::Asked& asked);

    // From Chapter 28: hands the event to the Field Journal's screen, as
    // the title hands one to its own, and returns what it asks: a click, or
    // Escape, once for each press
    screen::run::Asked handleJournal(const SDL_Event& event);

    // From Chapter 30: hands the event to the settings screen, or the
    // expedition log's, as the Field Journal's is handed one, and does what
    // it asks, switching full screen as the click is handled
    void handlePage(const SDL_Event& event);

    // From Chapter 30: what the settings screen shows: the settings, with
    // whether the game is full screen now, the device, and what went wrong
    // with keeping them, if it did
    screen::run::SettingsInfo settingsInfo() const;

    // Makes a choice in the run, if it's allowed, saves the run, and shows
    // what comes next. Returns whether it was allowed
    bool choose(const rules::Choice& choice);

    // Saves the run's record in the saves folder, and once it's over, its
    // expedition log
    void saveRun();

    // Hands the event to the screen for the run's phase
    void handleRun(const SDL_Event& event);

    // The screen for the run's phase, other than the fight's
    screen::run::ButtonScreen* placeScreen();

    // How the run's fight began, for the dev screen
    std::string fightStart() const;

    // From Chapter 23: reads the volumes kept in the saves folder, as the
    // game starts, whether or not the sound waits, and from Chapter 28, the
    // Field Journal kept after them, and from Chapter 30 the rest of the
    // settings, for the settings screen to show
    void loadSettings();

    // From Chapter 28: keeps the settings whole in the saves folder, the
    // volumes and the Field Journal, as docs/JOURNAL.md says. A keeping
    // that fails says so on the title until one works, and the journal held
    // here is kept for the next. From Chapter 30, it keeps settings_, the
    // pace and full screen with the volumes, as screen::run::settingsText()
    // writes them
    void saveSettings();

    // From Chapter 30: reads the expedition log kept in the saves folder,
    // as the game starts, into expeditions_, as docs/SHIP.md says. It's the
    // shipping side's, in RunGameSaves.cpp, as AGENTS.md's table says
    void loadExpeditions();

    // From Chapter 30: follows the saves that have finished since the last
    // frame, every frame, so what the title and the run's screens say of a
    // save is what became of it, as docs/SHIP.md says. It's the shipping
    // side's, in RunGameSaves.cpp, as AGENTS.md's table says
    void followSaves();

    // From Chapter 23: saves the run's record so far, as the dev screen's
    // Save asks, or in a browser says that it keeps none, in devNote_. From
    // Chapter 30's split, it's in RunGameSaves.cpp, with every other save
    void saveDevRecord();

    // From Part 6's review: asks for the expedition log, expeditions_, to
    // be kept, in expeditions.txt, as followSaves() follows it
    void saveExpeditions();

    // From Part 6's review: asks for the expedition log to be kept again if
    // its last save failed, as followSaves() found, with the next save the
    // game makes, the run's or the settings'
    void retryExpeditions();

    // From Part 6's review: asks for the run's save once more, as saveRun()
    // asks for it, and returns its number, as closing() does at Try Again
    platform::SaveNumber saveRunAgain();

    // From Chapter 20: starts the real sound, as the game starts, or from
    // Chapter 23, once the lamp is lit where the sound waits for it: hands
    // every screen it to play through, and plays at the settings' volumes
    void startSound();

    // From Chapter 20: plays at these volumes from now on, and keeps them
    // in the saves folder for the next time the game starts. From Part 4's
    // review, a keeping that fails says so on the title until one works,
    // and from Chapter 28 they're kept with the journal, by saveSettings().
    // From Chapter 30, it's the settings screen's volumes and pace, which
    // the card tables play at from the next choice on
    void changeSettings(const screen::run::Settings& settings);

    // From Chapter 30: plays as settings_ says: the sound at its volumes,
    // if it has started, and the run's card table and the practice fights'
    // at its pace
    void followSettings();

    // From Chapter 20: sets the mood for what shows now, and plays the cues
    // of the run's own events that what shows hasn't played yet. From Part
    // 4's review, a fight on the card table plays on here, whether the
    // table is drawn or the note to turn a phone shows in its place, and
    // so do the practice fights, as carryOn() says, so the mood follows
    // the Light the table shows as its events play out, every frame; and
    // the title is told whether its music is still on its way
    void playSound();

    // From Part 4's review: whether every layer of the title's music is
    // ready, as the platform's assets say, which on Windows it always is
    bool titleMusicReady() const;

    // Draws the screen that shows now, before playSound() follows it
    void drawScreen(screen::draw::Canvas& canvas);

    rules::Catalog catalog_;   // before run_ and the screens, which point
                               // to it
    words::Journal journal_;   // from Chapter 28: the Field Journal, before
                               // the card tables, which point to it
    screen::run::Settings settings_;   // from Chapter 30: as kept, which
                                       // saveSettings() keeps
    std::vector<screen::run::Expedition> expeditions_;   // from Chapter 30:
                                                         // the log, newest
                                                         // first
    std::optional<sound::MixerSound> sound_;   // before the screens, which
                                               // play through it, once it
                                               // starts
    screen::run::RunCues runCues_;   // the run's own events' cues
    content::Tuning tuning_;   // each run's deck, health and numbers
    std::uint64_t fingerprint_ = 0;
    std::optional<rules::Run> run_;           // none before the first
    std::optional<std::uint32_t> lastSeed_;   // the last new run's seed
    Mode mode_ = Mode::Title;

    screen::run::TitleInfo info_;
    screen::run::TitleScreen title_;
    screen::run::MapScreen map_;
    screen::run::RewardScreen reward_;
    screen::run::CampScreen camp_;
    screen::run::TraderScreen trader_;
    screen::run::DiscoveryScreen discovery_;
    screen::run::CacheScreen cache_;
    screen::run::FightEndScreen fightEnd_;
    screen::run::RunEndScreen runEnd_;
    screen::run::JournalScreen journalScreen_;   // from Chapter 28
    screen::run::SettingsScreen settingsScreen_;         // from Chapter 30
    screen::run::ExpeditionsScreen expeditionsScreen_;   // from Chapter 30
    screen::debug::FightScreen fight_;
    screen::debug::FightLog log_;
    screen::debug::DevScreen dev_;
    std::string note_;      // what went wrong with the last save, if it did
    std::string devNote_;   // where the dev screen saved the record so far
    bool onTable_ = false;  // whether the run's fight shows on the card
                            // table: from its start until its Continue
    bool fullScreen_ = false;   // from Chapter 30: whether the game is full
                                // screen now, as the window last said
    DebugFight practice_;   // the practice fights, after the screens they
                            // share the catalog with
    platform::SaveNumber lastRunSave_ = 0;   // from Part 6's review: the
                                             // run's last save asked for
    bool expeditionsUnsaved_ = false;   // from Part 6's review: whether the
                                        // expedition log's last save failed
};

}
