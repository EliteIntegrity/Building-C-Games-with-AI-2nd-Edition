// How the practice fights take the player's keys and clicks, start each
// fight and save it, as DebugFight.h says.
#include "DebugFight.h"
#include <vector>    // std::vector, for the events a choice made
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
                       std::uint64_t fingerprint,
                       const screen::draw::Canvas& canvas,
                       bool keepsRecords, words::Journal& journal)
    : catalog_(catalog), tuning_(tuning), fingerprint_(fingerprint),
      canvas_(canvas),
      choice_(fightOffer(catalog_, tuning_.startingDeck)), screen_(catalog_),
      dev_(catalog_, rules::eventLine), keepsRecords_(keepsRecords),
      journal_(journal)
{
    screen_.keepJournal(journal_);
}

bool DebugFight::takeNoted()
{
    const bool noted = noted_;
    noted_ = false;
    return noted;
}

void DebugFight::note(const rules::FightView& before, std::size_t from)
{
    const std::vector<rules::Event>& events = fight_->events();
    const std::vector<rules::Event> made(
        events.begin() + static_cast<std::ptrdiff_t>(from), events.end());
    noted_ = words::noteFight(journal_, before, made, fight_->view(),
                              catalog_) ||
             noted_;
}

void DebugFight::toChoice()
{
    fight_.reset();
    mode_ = Mode::Fight;
    note_.clear();
    devNote_.clear();
    fightSave_ = 0;
    devSave_ = 0;
    screen_.reset();

    // From Chapter 30's seams, the fight that was in play has ended, so
    // nothing is, for a crash log, as game::noteForCrash() says
    noteForCrash(fingerprint_);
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
    // From Chapter 30's seams, a save that failed after it was asked for
    // says so in its note, as a run's does
    followSaves();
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

void DebugFight::setPace(screen::Pace pace)
{
    screen_.setPace(pace);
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
        // A fight on its own can take its last card back, as it allows,
        // and from Chapter 30's seams, its record so far is what's in play
        if (fight_->takeBack())
        {
            noteInPlay();
        }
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
    // From Chapter 28, the journal notes what the choice showed
    const rules::FightView before = fight_->view();
    const std::size_t from = fight_->events().size();
    if (!fight_->apply(choice))
    {
        return false;
    }

    // From Chapter 30's seams, the record so far is what's in play, for a
    // crash log, and from Part 6's review it's noted as soon as the rules
    // have the choice, before the journal, so a crash in noting holds it
    noteInPlay();
    note(before, from);
    if (fight_->view().over)
    {
        saveFight();
    }
    return true;
}

bool DebugFight::startCheckFight(std::uint32_t seed)
{
    startFightAt(rules::FightStart{}, seed);
    return choose(rules::Choice::endTurn());
}

void DebugFight::startFight(const rules::FightStart& start)
{
    std::uint32_t seed = SDL_rand_bits();
    while (seed == lastSeed_)
    {
        seed = SDL_rand_bits();
    }
    startFightAt(start, seed);
}

void DebugFight::startFightAt(const rules::FightStart& start,
                              std::uint32_t seed)
{
    lastSeed_ = seed;
    start_ = start;
    fight_.emplace(catalog_,
                   rules::starterFight(start, catalog_, tuning_.startingDeck,
                                       tuning_.startingHealth, seed));
    mode_ = Mode::Fight;
    screen_.reset();
    note_.clear();
    devNote_.clear();
    fightSave_ = 0;
    devSave_ = 0;

    // From Chapter 30's seams, the fight just begun is what's in play, for
    // a crash log, as game::noteForCrash() says
    noteInPlay();

    // From Chapter 28, its start isn't a choice, so the journal notes its
    // first View, with no events and no View before it
    noted_ = words::noteFight(journal_, rules::FightView{}, {},
                              fight_->view(), catalog_) ||
             noted_;

    // A fight can be over as it starts, as when a find's FightStart wins it
    if (fight_->view().over)
    {
        saveFight();
    }
}

}
