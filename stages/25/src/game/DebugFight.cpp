// How the practice fights take the player's keys and clicks, start each
// fight and save it, as DebugFight.h says.
#include "DebugFight.h"
#include "FightOffer.h"
#include "RunSave.h"
#include "platform/Saves.h"
#include "rules/Describe.h"
#include "rules/Record.h"
#include "rules/SavedFight.h"
#include "rules/View.h"
#include "screen/LogText.h"
#include "sound/Mood.h"

namespace game
{

DebugFight::DebugFight(const rules::Catalog& catalog,
                       const content::Tuning& tuning,
                       const screen::draw::Canvas& canvas,
                       bool keepsRecords)
    : catalog_(catalog), tuning_(tuning), canvas_(canvas),
      choice_(fightOffer(catalog_, tuning_.startingDeck)), screen_(catalog_),
      dev_(catalog_, rules::eventLine), keepsRecords_(keepsRecords)
{
}

void DebugFight::toChoice()
{
    fight_.reset();
    mode_ = Mode::Fight;
    note_.clear();
    devNote_.clear();
    screen_.reset();
}

bool DebugFight::handle(const SDL_Event& event)
{
    const bool key = event.type == SDL_EVENT_KEY_DOWN;

    // Before a fight, the choice has every press and click, and Escape
    // goes back to the title, once for each press
    if (!fight_.has_value())
    {
        if (key && event.key.key == SDLK_ESCAPE)
        {
            return event.key.repeat;
        }
        const std::optional<screen::debug::Chosen> chosen =
            choice_.handle(event);
        if (chosen.has_value())
        {
            startFight(startOf(*chosen, catalog_));
        }
        return true;
    }

    // In a fight, L, F1 and Escape open and close the log and the dev
    // screen, once for each press, however long a key is held
    if (key && (event.key.key == SDLK_L || event.key.key == SDLK_F1 ||
                event.key.key == SDLK_ESCAPE))
    {
        if (!event.key.repeat)
        {
            pressKey(event.key.key);
        }
        return true;
    }
    switch (mode_)
    {
    case Mode::Fight:
        act(screen_.handle(event, *fight_));
        break;
    case Mode::Log:
        if (!log_.handle(event))
        {
            show(Mode::Fight);
        }
        break;
    case Mode::Dev:
        act(dev_.handle(event, *fight_));
        break;
    }
    return true;
}

void DebugFight::draw(screen::draw::Canvas& canvas)
{
    if (!fight_.has_value())
    {
        choice_.draw(canvas);
        return;
    }
    switch (mode_)
    {
    case Mode::Fight:
        screen_.draw(canvas, *fight_, note_);
        break;
    case Mode::Log:
        log_.draw(canvas);
        break;
    case Mode::Dev:
        dev_.draw(canvas, *fight_, startText(start_), devNote_);
        break;
    }
}

void DebugFight::carryOn()
{
    if (!fight_.has_value())
    {
        if (sound_ != nullptr)
        {
            sound_->setMood(
                sound::moodAt(sound::Place::Title, sound::MAX_MOOD_LIGHT));
        }
        return;
    }

    // From Part 4's review, the fight on the card table plays on first,
    // drawn or not. A practice fight is in no zone, so it plays the first,
    // and its layers follow the Light the card table shows
    if (mode_ == Mode::Fight)
    {
        screen_.playOn(*fight_);
    }
    if (sound_ != nullptr)
    {
        sound_->setMood(
            sound::moodAt(sound::Place::Upper, screen_.shownLight()));
    }
}

void DebugFight::playThrough(sound::Sound& sound)
{
    sound_ = &sound;
    choice_.playThrough(sound);
    screen_.playThrough(sound);
    log_.playThrough(sound);
    dev_.playThrough(sound);
}

screen::Pressable* DebugFight::shown()
{
    if (!fight_.has_value())
    {
        return &choice_;
    }
    switch (mode_)
    {
    case Mode::Fight:
        return &screen_;
    case Mode::Log:
        return &log_;
    case Mode::Dev:
        return &dev_;
    }
    return nullptr;
}

void DebugFight::pressKey(SDL_Keycode key)
{
    if (key == SDLK_ESCAPE)
    {
        // A pile being looked through closes first, and then the fight
        // goes back to the choice
        if (mode_ != Mode::Fight)
        {
            show(Mode::Fight);
        }
        else if (!screen_.closePile())
        {
            toChoice();
        }
    }
    else if (key == SDLK_L)
    {
        show(mode_ == Mode::Log ? Mode::Fight : Mode::Log);
    }
    else if (key == SDLK_F1)
    {
        show(mode_ == Mode::Dev ? Mode::Fight : Mode::Dev);
    }
}

void DebugFight::show(Mode mode)
{
    if (mode == Mode::Log)
    {
        const rules::FightView view = fight_->view();
        const std::string when =
            view.over ? (view.won ? "won" : "lost")
                      : "turn " + std::to_string(view.turn);
        log_.open(canvas_, "Fight log: " + when,
                  screen::logEntries(fight_->events(), view, catalog_));
    }
    else if (mode == Mode::Dev)
    {
        dev_.open(canvas_, *fight_);
    }
    mode_ = mode;
    screen_.dropPress();
}

void DebugFight::act(const screen::debug::FightScreen::Asked& asked)
{
    using Kind = screen::debug::FightScreen::Asked::Kind;
    switch (asked.kind)
    {
    case Kind::Choose:
        choose(asked.choice);
        break;
    case Kind::TakeBack:
        // A fight on its own can take its last card back, as it allows
        fight_->takeBack();
        break;
    case Kind::OpenLog:
        show(Mode::Log);
        break;
    case Kind::Leave:
        // Once the fight is over, its button goes back to the choice
        toChoice();
        break;
    case Kind::Nothing:
        break;
    }
}

void DebugFight::act(const screen::debug::DevScreen::Asked& asked)
{
    // The dev screen's commands are choices, made as any other is
    using Kind = screen::debug::DevScreen::Asked::Kind;
    switch (asked.kind)
    {
    case Kind::Choose:
        choose(asked.choice);
        dev_.refresh(canvas_, *fight_);
        break;
    case Kind::Save:
        saveSoFar();
        break;
    case Kind::Close:
        show(Mode::Fight);
        break;
    case Kind::Nothing:
        break;
    }
}

bool DebugFight::choose(const rules::Choice& choice)
{
    if (!fight_->apply(choice))
    {
        return false;
    }
    if (fight_->view().over)
    {
        saveFight();
    }
    return true;
}

std::string DebugFight::save(const std::string& name) const
{
    // The save says how the fight began, so the runner can begin it the
    // same way
    rules::SavedFight saved;
    saved.start = start_;
    saved.record.seed = fight_->seed();
    saved.record.choices = fight_->choices();
    const std::string problem = platform::saveText(name, saved.toText());
    if (!problem.empty())
    {
        SDL_Log("Couldn't save the fight: %s", problem.c_str());
    }
    return problem;
}

void DebugFight::saveFight()
{
    // From Chapter 23, a browser keeps no records, so there it saves
    // nothing, and the note says nothing
    if (!keepsRecords_)
    {
        return;
    }

    // Its file's name says whom it was against and its seed. Either way, the
    // note names the file, and so the seed, which nothing else shows but the
    // dev screen
    const std::string name =
        rules::recordFileName(start_.foe, fight_->seed());
    const std::string problem = save(name);
    const std::string file = std::string(platform::SAVES_FOLDER) + "/" + name;
    note_ = problem.empty()
                ? "The fight is saved as " + file
                : "Couldn't save the fight as " + file + ". " + problem;
}

void DebugFight::saveSoFar()
{
    if (!keepsRecords_)
    {
        devNote_ = NO_RECORDS;
        return;
    }
    const std::string name =
        rules::foeName(start_.foe) + "-" + std::to_string(fight_->seed()) +
        "-dev-" + std::to_string(fight_->choices().size()) + ".txt";
    const std::string problem = save(name);
    const std::string file = std::string(platform::SAVES_FOLDER) + "/" + name;
    devNote_ = problem.empty()
                   ? "The record so far is saved as " + file +
                         ", which \"runner events\" replays"
                   : "Couldn't save the record so far as " + file + ". " +
                         problem;
}

void DebugFight::startFight(const rules::FightStart& start)
{
    std::uint32_t seed = SDL_rand_bits();
    while (seed == lastSeed_)
    {
        seed = SDL_rand_bits();
    }
    lastSeed_ = seed;
    start_ = start;
    fight_.emplace(catalog_,
                   rules::starterFight(start, catalog_, tuning_.startingDeck,
                                       tuning_.startingHealth, seed));
    mode_ = Mode::Fight;
    screen_.reset();
    note_.clear();
    devNote_.clear();

    // A fight can be over as it starts, as when a find's FightStart wins it
    if (fight_->view().over)
    {
        saveFight();
    }
}

}
