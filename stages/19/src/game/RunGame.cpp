#include "RunGame.h"
#include <cstddef>   // std::size_t, for counting fights
#include <utility>   // std::move, to keep the catalog and the tuning
#include "RunSave.h"
#include "platform/Saves.h"
#include "rules/Describe.h"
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

// Whether the run is won or lost
bool isOver(const rules::Run& run)
{
    const rules::RunPhase phase = run.state().phase;
    return phase == rules::RunPhase::Won || phase == rules::RunPhase::Lost;
}

}

RunGame::RunGame(rules::Catalog catalog, content::Tuning tuning,
                 std::uint64_t fingerprint, screen::draw::Fonts fonts)
    : CanvasApp(std::move(fonts), PICTURES_DIR),
      catalog_(std::move(catalog)), tuning_(std::move(tuning)),
      fingerprint_(fingerprint), map_(catalog_), reward_(catalog_),
      camp_(catalog_, tuning_.run), trader_(catalog_), discovery_(catalog_),
      cache_(catalog_), fightEnd_(catalog_), runEnd_(catalog_),
      fight_(catalog_, "Continue"), dev_(catalog_, rules::eventLine),
      practice_(catalog_, tuning_, canvas())
{
    loadRun();
}

const char* RunGame::title() const
{
    return "Wickdown";
}

void RunGame::loadRun()
{
    const std::optional<std::string> text = loadSaved(RUN_SAVE);
    if (!text.has_value())
    {
        return;
    }
    const std::optional<rules::Record> record = rules::Record::fromText(*text);
    if (!record.has_value() || !record->run)
    {
        info_.note = "The saved expedition can't be read, so a new one "
                     "starts afresh.";
        return;
    }

    // A save from another version of the rules or the data says so, and
    // the title offers only a new run
    rules::Run run(catalog_,
                   rules::newRun(catalog_, tuning_.run, tuning_.startingDeck,
                                 tuning_.startingHealth, record->seed,
                                 fingerprint_));
    if (!rules::replay(run, *record))
    {
        info_.note = "The saved expedition is from another version of the "
                     "game or its data, so it can't be carried on.";
        return;
    }
    if (!isOver(run))
    {
        run_.emplace(std::move(run));
    }
    describeSave();
}

void RunGame::describeSave()
{
    info_.canCarryOn = run_.has_value() && !isOver(*run_);
    info_.saved.clear();
    if (!info_.canCarryOn)
    {
        return;
    }
    const rules::RunView view = run_->view();
    const std::string where =
        view.level == 0
            ? "Above the cave"
            : view.level > rules::LEVELS
                  ? "At the bottom of the cave"
                  : "Level " + std::to_string(view.level) + ", " +
                        screen::run::zoneName(view.level);
    info_.saved = where + ": " + std::to_string(view.health) + " of " +
                  std::to_string(view.maxHealth) + " health, " +
                  std::to_string(view.silver) + " silver";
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

bool RunGame::handle(const SDL_Event& event)
{
    // The practice fights take every event, Escape among them, until
    // Escape on their choice goes back to the title
    if (mode_ == Mode::Practice)
    {
        if (!practice_.handle(event))
        {
            show(Mode::Title);
        }
        return true;
    }

    const bool key = event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat;
    const SDL_Keycode code = key ? event.key.key : SDLK_UNKNOWN;
    const bool fighting = run_.has_value() && onTable_;

    // Escape: back to the fight from its log or the dev screen, the game
    // closes from the title, a pile being looked through closes, and
    // anywhere else goes back to the title
    if (code == SDLK_ESCAPE)
    {
        if (mode_ == Mode::Title)
        {
            return false;
        }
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
        act(title_.handle(event, info_));
        break;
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
        break;
    }
    return true;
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

screen::run::ButtonScreen* RunGame::placeScreen()
{
    switch (run_->state().phase)
    {
    case rules::RunPhase::Map:
        return &map_;
    case rules::RunPhase::Reward:
        return &reward_;
    case rules::RunPhase::Camp:
        return &camp_;
    case rules::RunPhase::Trader:
        return &trader_;
    case rules::RunPhase::Discovery:
        return &discovery_;
    case rules::RunPhase::Won:
    case rules::RunPhase::Lost:
        return &runEnd_;
    case rules::RunPhase::Fight:
        break;
    }
    return nullptr;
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
        onTable_ = run_->state().phase == rules::RunPhase::Fight;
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
    case Kind::Nothing:
        break;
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
    {
        // The run's record so far, which carries on as any save does
        const std::string name =
            "run-" + std::to_string(run_->seed()) + "-dev-" +
            std::to_string(run_->choices().size()) + ".txt";
        const std::string problem =
            platform::saveText(name, run_->record().toText());
        const std::string file =
            std::string(platform::SAVES_FOLDER) + "/" + name;
        devNote_ = problem.empty()
                       ? "The run so far is saved as " + file
                       : "Couldn't save the run as " + file + ". " + problem;
        break;
    }
    case Kind::Close:
        show(Mode::Run);
        break;
    case Kind::Nothing:
        break;
    }
}

bool RunGame::choose(const rules::Choice& choice)
{
    const std::size_t fights = fightsIn(*run_);
    if (!run_->apply(choice))
    {
        return false;
    }
    saveRun();

    // A fight just begun shows on the card table, and stays there once
    // it's over, even one that ended as it began, until its Continue shows
    // what its end did. The dev screen stays open for its next command,
    // unless that ended the fight, which then shows on the table. A run
    // that ended elsewhere shows its log. Otherwise the run's screen starts
    // afresh, with any deck it had open closed
    const bool fighting = run_->state().phase == rules::RunPhase::Fight;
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

void RunGame::saveRun()
{
    const std::string problem =
        platform::saveText(RUN_SAVE, run_->record().toText());
    note_ = problem.empty() ? "" : "Couldn't save the run: " + problem;
    if (!problem.empty())
    {
        SDL_Log("%s", note_.c_str());
    }
    if (isOver(*run_))
    {
        std::string log;
        for (const std::string& line :
             screen::run::RunEndScreen::logLines(*run_, catalog_))
        {
            log += line + "\n";
        }
        const std::string name =
            "expedition-" + std::to_string(run_->seed()) + ".txt";
        const std::string logProblem = platform::saveText(name, log);
        if (!logProblem.empty())
        {
            SDL_Log("Couldn't save the expedition log: %s",
                    logProblem.c_str());
        }
    }
}

std::string RunGame::fightStart() const
{
    const rules::RunView view = run_->view();
    return "Run seed " + std::to_string(run_->seed()) + ", level " +
           std::to_string(view.level) + ", column " +
           std::to_string(view.column);
}

void RunGame::drawFrame(screen::draw::Canvas& canvas)
{
    switch (mode_)
    {
    case Mode::Title:
        title_.draw(canvas, info_);
        return;
    case Mode::Log:
        log_.draw(canvas);
        return;
    case Mode::Dev:
        dev_.draw(canvas, *run_->fight(), fightStart(), devNote_);
        return;
    case Mode::Cache:
        cache_.draw(canvas, *run_);
        return;
    case Mode::FightEnd:
        fightEnd_.draw(canvas, *run_);
        return;
    case Mode::End:
        runEnd_.draw(canvas, *run_);
        return;
    case Mode::Practice:
        practice_.draw(canvas);
        return;
    case Mode::Run:
        break;
    }

    // Undo is greyed out on the table with the rules' reason, since every
    // play in a run stands, so the note is only for a save that failed
    if (onTable_)
    {
        fight_.draw(canvas, *run_->fight(), note_);
        return;
    }
    placeScreen()->draw(canvas, *run_);
}

}
