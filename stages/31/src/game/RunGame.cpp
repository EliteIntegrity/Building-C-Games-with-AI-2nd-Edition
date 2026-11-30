// How the game plays a whole run: starting it, making the choices its
// screens ask for, and showing each screen in turn, as RunGame.h says.
#include "RunGame.h"
#include <cstddef>   // std::size_t and std::ptrdiff_t, for counting fights
                     // and events
#include <utility>   // std::move, to keep the catalog and the tuning
#include <vector>    // std::vector, for a choice's events
#include "RunSave.h"
#include "platform/Saves.h"
#include "platform/Window.h"
#include "rules/Describe.h"
#include "rules/Map.h"
#include "rules/Record.h"
#include "rules/View.h"
#include "screen/LogText.h"

namespace game
{

namespace
{

// How many fights the run has started, which tells a fight just begun
std::size_t fightsIn(const rules::Run& run)
{
    std::size_t fights = 0;
    for (const rules::Event& event : run.events())
    {
        fights += event.kind == rules::EventKind::FightStarted ? 1 : 0;
    }
    return fights;
}

// Whether the hero's place is a cache, which the run left at once
bool atCache(const rules::Run& run)
{
    const rules::RunView view = run.view();
    for (const rules::PlaceView& place : view.map)
    {
        if (place.level == view.level && place.column == view.column)
        {
            return place.kind == rules::PlaceKind::Cache;
        }
    }
    return false;
}

}

RunGame::RunGame(rules::Catalog catalog, content::Tuning tuning,
                 std::uint64_t fingerprint, screen::draw::Fonts fonts)
    : DeviceApp(std::move(fonts), PICTURES_DIR),
      catalog_(std::move(catalog)), tuning_(std::move(tuning)),
      fingerprint_(fingerprint), map_(catalog_), reward_(catalog_),
      camp_(catalog_, tuning_.run), trader_(catalog_), discovery_(catalog_),
      cache_(catalog_), fightEnd_(catalog_), runEnd_(catalog_),
      journalScreen_(catalog_), expeditionsScreen_(catalog_),
      fight_(catalog_, "Continue"),
      dev_(catalog_, rules::eventLine),
      practice_(catalog_, tuning_, fingerprint_, canvas(), !inBrowser(),
                journal_)
{
    // From Chapter 23, the title learns the device, and where the sound
    // waits for the first click or key, it starts only once that comes.
    // From Chapter 28, the settings hold the Field Journal too, which the
    // run's card table says the seen moves from
    info_.device = device();
    loadSettings();
    loadExpeditions();

    // From Chapter 30, the tables play at the pace kept, and on Windows the
    // window opens full screen if the settings say so, as it was left
    fullScreen_ = !inBrowser() && settings_.fullScreen;
    platform::openFullScreen(fullScreen_);
    followSettings();
    fight_.keepJournal(journal_);
    if (!device().soundWaitsForClick)
    {
        startSound();
    }
    loadRun();
}

const char* RunGame::title() const
{
    return "Wickdown";
}

void RunGame::newRun()
{
    std::uint32_t seed = SDL_rand_bits();
    while (seed == lastSeed_)
    {
        seed = SDL_rand_bits();
    }
    lastSeed_ = seed;
    run_.emplace(catalog_,
                 rules::newRun(catalog_, tuning_.run, tuning_.startingDeck,
                               tuning_.startingHealth, seed, fingerprint_));
    runCues_.catchUp(*run_);
    info_.note.clear();
    onTable_ = false;
    saveRun();
    show(Mode::Run);
}

void RunGame::show(Mode mode)
{
    if (mode == Mode::Log)
    {
        const rules::Fight& fight = *run_->fight();
        const rules::FightView view = fight.view();
        const std::string when =
            view.over ? (view.won ? "won" : "lost")
                      : "turn " + std::to_string(view.turn);
        log_.open(canvas(), "Fight log: " + when,
                  screen::logEntries(fight.events(), view, catalog_));
    }
    else if (mode == Mode::Dev)
    {
        dev_.open(canvas(), *run_->fight());
    }
    else if (mode == Mode::Title)
    {
        describeSave();
        noteTitleInPlay();   // from Chapter 30's seams, for a crash log
    }
    else if (mode == Mode::Journal)
    {
        journalScreen_.reset();   // from Chapter 28, at its first page
    }
    else if (mode == Mode::Settings)
    {
        settingsScreen_.reset();   // from Chapter 30
    }
    else if (mode == Mode::Expeditions)
    {
        expeditionsScreen_.reset();   // from Chapter 30, at its list's first
    }
    else if (mode == Mode::End && mode_ != Mode::End && sound_)
    {
        sound_->play(sound::Cue::UiPage);   // the expedition log opens
    }
    mode_ = mode;
    for (screen::run::ButtonScreen* screen :
         {static_cast<screen::run::ButtonScreen*>(&map_),
          static_cast<screen::run::ButtonScreen*>(&reward_),
          static_cast<screen::run::ButtonScreen*>(&camp_),
          static_cast<screen::run::ButtonScreen*>(&trader_),
          static_cast<screen::run::ButtonScreen*>(&discovery_),
          static_cast<screen::run::ButtonScreen*>(&cache_),
          static_cast<screen::run::ButtonScreen*>(&fightEnd_),
          static_cast<screen::run::ButtonScreen*>(&runEnd_)})
    {
        screen->reset();
    }
    fight_.dropPress();
}

bool RunGame::handleShown(const SDL_Event& event)
{
    // The practice fights take every event, Escape among them, until
    // Escape on their choice goes back to the title
    if (mode_ == Mode::Practice)
    {
        if (!practice_.handle(event))
        {
            show(Mode::Title);
        }

        // From Chapter 28, what the practice fights put in the journal is
        // kept as a run's is
        if (practice_.takeNoted())
        {
            saveSettings();
        }
        return true;
    }

    // From Chapter 28, the Field Journal's screen takes every event, Escape
    // among them, as the title does
    if (mode_ == Mode::Journal)
    {
        act(handleJournal(event));
        return true;
    }

    // From Chapter 30, so do the settings and the expedition log
    if (mode_ == Mode::Settings || mode_ == Mode::Expeditions)
    {
        handlePage(event);
        return true;
    }

    const bool key = event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat;
    const SDL_Keycode code = key ? event.key.key : SDLK_UNKNOWN;
    const bool fighting = run_.has_value() && onTable_;

    // Escape: back to the fight from its log or the dev screen, a pile
    // being looked through closes, and anywhere else but the title goes
    // back to the title. From Chapter 23, the title answers it itself, as
    // it does every key, as it can quit where the game can
    if (code == SDLK_ESCAPE && mode_ != Mode::Title)
    {
        if (mode_ == Mode::Log || mode_ == Mode::Dev)
        {
            show(Mode::Run);
        }
        else if (!(mode_ == Mode::Run && fighting && fight_.closePile()))
        {
            show(Mode::Title);
        }
        return true;
    }
    if (fighting && (code == SDLK_L || code == SDLK_F1) &&
        (mode_ == Mode::Run || mode_ == Mode::Log || mode_ == Mode::Dev))
    {
        const Mode open = code == SDLK_L ? Mode::Log : Mode::Dev;
        show(mode_ == open ? Mode::Run : open);
        return true;
    }

    switch (mode_)
    {
    case Mode::Title:
        return actOnTitle(title_.handle(event, info_), event);
    case Mode::Run:
        handleRun(event);
        break;
    case Mode::Log:
        if (!log_.handle(event))
        {
            show(Mode::Run);
        }
        break;
    case Mode::Dev:
        act(dev_.handle(event, *run_->fight()));
        break;
    case Mode::Cache:
        act(cache_.handle(event, *run_));
        break;
    case Mode::FightEnd:
        act(fightEnd_.handle(event, *run_));
        break;
    case Mode::End:
        act(runEnd_.handle(event, *run_));
        break;
    case Mode::Practice:
    case Mode::Journal:
    case Mode::Settings:
    case Mode::Expeditions:
        break;
    }
    return true;
}

screen::run::Asked RunGame::handleJournal(const SDL_Event& event)
{
    if (event.type == SDL_EVENT_KEY_DOWN)
    {
        return event.key.key == SDLK_ESCAPE && !event.key.repeat
                   ? journalScreen_.escape()
                   : screen::run::Asked{};
    }
    screen::draw::Point point;
    if (screen::run::moveOf(event, point))
    {
        journalScreen_.point(point);
        return screen::run::Asked{};
    }
    bool down = false;
    if (!screen::run::pointOf(event, point, down))
    {
        return screen::run::Asked{};
    }
    if (down)
    {
        journalScreen_.press(point, journal_);
        return screen::run::Asked{};
    }
    return journalScreen_.release(point, journal_);
}

void RunGame::handleRun(const SDL_Event& event)
{
    if (onTable_)
    {
        act(fight_.handle(event, *run_->fight()));
        return;
    }
    screen::run::ButtonScreen* screen = placeScreen();
    if (screen != nullptr)
    {
        act(screen->handle(event, *run_));
    }
}

void RunGame::act(const screen::run::Asked& asked)
{
    using Kind = screen::run::Asked::Kind;
    switch (asked.kind)
    {
    case Kind::Choose:
        choose(asked.choice);
        break;
    case Kind::NewRun:
        newRun();
        break;
    case Kind::CarryOn:
        // A run saved in a fight carries on at the table
        onTable_ = run_->view().phase == rules::RunPhase::Fight;
        fight_.reset();
        show(Mode::Run);
        break;
    case Kind::Practice:
        practice_.toChoice();
        show(Mode::Practice);
        break;
    case Kind::Continue:
        show(isOver(*run_) ? Mode::End : Mode::Run);
        break;
    case Kind::Title:
        show(Mode::Title);
        break;
    case Kind::Journal:
        show(Mode::Journal);
        break;
    case Kind::Expeditions:
        show(Mode::Expeditions);   // from Chapter 30
        break;
    case Kind::OpenSettings:
        show(Mode::Settings);   // from Chapter 30
        break;
    case Kind::Settings:
        changeSettings(asked.settings);   // from Chapter 30
        break;
    case Kind::Quit:
    case Kind::FullScreen:
    case Kind::LightLamp:
        // The title's own, which actOnTitle() does, at the event, and from
        // Chapter 30 the settings screen's FullScreen, which handlePage()
        // does
    case Kind::Nothing:
        break;
    }
}

bool RunGame::actOnTitle(const screen::run::Asked& asked,
                         const SDL_Event& event)
{
    using Kind = screen::run::Asked::Kind;
    switch (asked.kind)
    {
    case Kind::Quit:
        return false;
    case Kind::FullScreen:
        // A page may go full screen only as it handles a click, as now
        platform::switchFullScreen(event);
        return true;
    case Kind::LightLamp:
        // The opening: the sound starts, and with it the title's music
        startSound();
        playSound();
        return true;
    default:
        act(asked);
        return true;
    }
}

void RunGame::act(const screen::debug::FightScreen::Asked& asked)
{
    using Kind = screen::debug::FightScreen::Asked::Kind;
    switch (asked.kind)
    {
    case Kind::Choose:
        choose(asked.choice);
        break;
    case Kind::OpenLog:
        show(Mode::Log);
        break;
    case Kind::Leave:
        // Continue, once the fight is over, shows what its end did
        onTable_ = false;
        show(Mode::FightEnd);
        break;
    case Kind::TakeBack:
        // A run's fight takes nothing back, so the table never asks this
    case Kind::Nothing:
        break;
    }
}

void RunGame::act(const screen::debug::DevScreen::Asked& asked)
{
    using Kind = screen::debug::DevScreen::Asked::Kind;
    switch (asked.kind)
    {
    case Kind::Choose:
        if (choose(asked.choice) && mode_ == Mode::Dev)
        {
            dev_.refresh(canvas(), *run_->fight());
        }
        break;
    case Kind::Save:
        saveDevRecord();
        break;
    case Kind::Close:
        show(Mode::Run);
        break;
    case Kind::Nothing:
        break;
    }
}

bool RunGame::choose(const rules::Choice& choice)
{
    // From Chapter 28, the fight's View as the choice is made, if the run
    // is in one, for the Field Journal
    const std::size_t fights = fightsIn(*run_);
    const bool inFight = run_->view().phase == rules::RunPhase::Fight &&
                         run_->fight() != nullptr;
    const rules::FightView before =
        inFight ? run_->fight()->view() : rules::FightView{};
    const std::size_t seen = run_->events().size();
    if (!run_->apply(choice))
    {
        return false;
    }
    saveRun();

    // From Chapter 28, a choice that started a fight or was made in one is
    // noted in the Field Journal, with the run's events it made, and the
    // settings are kept whole if that put anything new in it
    if (inFight || fightsIn(*run_) > fights)
    {
        const std::vector<rules::Event>& events = run_->events();
        const std::vector<rules::Event> made(
            events.begin() + static_cast<std::ptrdiff_t>(seen), events.end());
        if (words::noteFight(journal_, before, made, run_->fight()->view(),
                             catalog_))
        {
            saveSettings();
        }
    }

    // A choice made on the run's screens plays its events' cues as it's
    // made, and the card table plays a fight's as it plays them out
    if (!onTable_)
    {
        runCues_.hear(*run_, catalog_);
    }

    // A fight just begun shows on the card table, and stays there once
    // it's over, even one that ended as it began, until its Continue shows
    // what its end did. The dev screen stays open for its next command,
    // unless that ended the fight, which then shows on the table. A run
    // that ended elsewhere shows its log. Otherwise the run's screen starts
    // afresh, with any deck it had open closed
    const bool fighting = run_->view().phase == rules::RunPhase::Fight;
    if (fightsIn(*run_) > fights)
    {
        onTable_ = true;
        fight_.reset();
        show(Mode::Run);
    }
    else if (onTable_)
    {
        if (mode_ != Mode::Dev || !fighting)
        {
            show(Mode::Run);
        }
    }
    else if (isOver(*run_))
    {
        show(Mode::End);
    }
    else if (choice.kind == rules::ChoiceKind::Path && atCache(*run_))
    {
        show(Mode::Cache);
    }
    else if (mode_ == Mode::Run)
    {
        show(Mode::Run);
    }
    return true;
}

}
