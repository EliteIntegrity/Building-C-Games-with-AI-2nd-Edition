// RunGame's screens: which one shows now, as the run's phase and the mode
// say, and drawing it, with the mood after it, as RunGame.h says.
#include "RunGame.h"
#include "rules/Map.h"
#include "screen/Pictures.h"

// From Chapter 16, which of RunGame's screens shows, and how it's drawn,
// from Chapter 23, which one the device tells that the pointer has left,
// and from Chapter 28, the Field Journal's among them

namespace game
{

screen::run::ButtonScreen* RunGame::placeScreen()
{
    switch (run_->view().phase)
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

std::string RunGame::fightStart() const
{
    const rules::RunView view = run_->view();
    return "Run seed " + std::to_string(run_->seed()) + ", level " +
           std::to_string(view.level) + ", column " +
           std::to_string(view.column);
}

screen::Pressable* RunGame::shown()
{
    switch (mode_)
    {
    case Mode::Title:
        return &title_;
    case Mode::Log:
        return &log_;
    case Mode::Dev:
        return &dev_;
    case Mode::Cache:
        return &cache_;
    case Mode::FightEnd:
        return &fightEnd_;
    case Mode::End:
        return &runEnd_;
    case Mode::Practice:
        return practice_.shown();
    case Mode::Journal:
        return &journalScreen_;
    case Mode::Run:
        break;
    }
    if (onTable_)
    {
        return &fight_;
    }
    return placeScreen();
}

void RunGame::drawShown(screen::draw::Canvas& canvas)
{
    drawScreen(canvas);
}

void RunGame::carryOn()
{
    playSound();
}

platform::Shows RunGame::shownShows() const
{
    if (mode_ != Mode::Title)
    {
        return platform::Shows::Other;
    }
    return title_.waiting(info_) ? platform::Shows::TitleInTheDark
                                 : platform::Shows::Title;
}

void RunGame::drawScreen(screen::draw::Canvas& canvas)
{
    // From Chapter 22's review, a save that failed says so on every run
    // screen, along its foot, until a save works again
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
        screen::run::drawProblem(canvas, note_);
        return;
    case Mode::FightEnd:
        fightEnd_.draw(canvas, *run_);
        screen::run::drawProblem(canvas, note_);
        return;
    case Mode::End:
        runEnd_.draw(canvas, *run_);
        screen::run::drawProblem(canvas, note_);
        return;
    case Mode::Practice:
        practice_.draw(canvas);
        return;
    case Mode::Journal:
        journalScreen_.draw(canvas, journal_);
        return;
    case Mode::Run:
        break;
    }

    // Undo is greyed out on the table with the rules' reason, since every
    // play in a run stands, so the note is only for a save that failed
    if (onTable_)
    {
        // From Chapter 21, the cave behind the fight is its zone's, or the
        // boss's at the bottom
        const int level = run_->view().level;
        fight_.setCave(screen::cavePicture(rules::zoneOf(level),
                                           level >= rules::BOSS_LEVEL));
        fight_.draw(canvas, *run_->fight(), note_);
        return;
    }
    placeScreen()->draw(canvas, *run_);
    screen::run::drawProblem(canvas, note_);
}

}
