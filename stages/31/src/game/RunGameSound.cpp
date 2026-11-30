// RunGame's sound, from Chapter 20: the real sound handed to every screen,
// the mood set every frame, and the volumes changed, which RunGameSaves.cpp
// keeps, from Chapter 28 with the Field Journal in the same settings' save.
#include "RunGame.h"
#include "platform/Assets.h"
#include "sound/Mood.h"

// From Chapter 20, how RunGame plays its sounds and music: it hands every
// screen the real sound, sets the mood every frame, and keeps the volumes.
// From Chapter 23, where the sound waits for the first click or key, it
// reads the volumes as it starts, but starts the sound only at LightLamp.
// From Chapter 28, the settings' save holds the Field Journal after the
// volumes, and the game keeps both whenever either changes

namespace game
{

void RunGame::startSound()
{
    if (sound_)
    {
        return;
    }
    sound_.emplace(ASSETS_DIR, sound::Output::Speakers);
    for (screen::Audible* screen :
         {static_cast<screen::Audible*>(&title_),
          static_cast<screen::Audible*>(&map_),
          static_cast<screen::Audible*>(&reward_),
          static_cast<screen::Audible*>(&camp_),
          static_cast<screen::Audible*>(&trader_),
          static_cast<screen::Audible*>(&discovery_),
          static_cast<screen::Audible*>(&cache_),
          static_cast<screen::Audible*>(&fightEnd_),
          static_cast<screen::Audible*>(&runEnd_),
          static_cast<screen::Audible*>(&journalScreen_),
          static_cast<screen::Audible*>(&settingsScreen_),
          static_cast<screen::Audible*>(&expeditionsScreen_),
          static_cast<screen::Audible*>(&log_),
          static_cast<screen::Audible*>(&dev_),
          static_cast<screen::Audible*>(&runCues_)})
    {
        screen->playThrough(*sound_);
    }
    fight_.playThrough(*sound_);
    practice_.playThrough(*sound_);
    followSettings();
}

void RunGame::changeSettings(const screen::run::Settings& settings)
{
    // From Chapter 30, the volumes and the pace the settings screen set;
    // full screen is as the window last said, as switchedFullScreen()
    // follows it
    settings_.volumes = settings.volumes;
    settings_.pace = settings.pace;
    followSettings();
    saveSettings();
}

void RunGame::followSettings()
{
    if (sound_)
    {
        sound_->setVolumes(settings_.volumes.effects,
                           settings_.volumes.music);
    }
    fight_.setPace(settings_.pace);
    practice_.setPace(settings_.pace);
}

bool RunGame::titleMusicReady() const
{
    for (int at = 0; at < sound::LAYER_COUNT; ++at)
    {
        const std::string file =
            std::string(ASSETS_DIR) + "/" +
            sound::musicFile(sound::Place::Title,
                             static_cast<sound::Layer>(at));
        if (!platform::assetReady(file))
        {
            return false;
        }
    }
    return true;
}

void RunGame::playSound()
{
    // From Part 4's review, the title says whether its music is still on
    // its way once the sound has started, as in a browser, where it comes
    // after the title shows, and may come after the first click
    info_.musicComing = sound_.has_value() && !titleMusicReady();

    // The practice fights set their own mood, from Part 4's review as they
    // carry on, and from Chapter 23, there's nothing to play until the
    // sound starts
    if (mode_ == Mode::Practice)
    {
        practice_.carryOn();
        return;
    }
    if (!sound_)
    {
        return;
    }

    // The title is in no run, and lights its lamp in full until Chapter 21,
    // and from Chapter 28 the Field Journal, which it opens, plays its mood,
    // as from Chapter 30 do the settings and the expedition log
    if (mode_ == Mode::Title || mode_ == Mode::Journal ||
        mode_ == Mode::Settings || mode_ == Mode::Expeditions ||
        !run_.has_value())
    {
        sound_->setMood(
            sound::moodAt(sound::Place::Title, sound::MAX_MOOD_LIGHT));
        return;
    }

    // In a fight, with its log or the dev screen over it, the mood follows
    // the Light the card table shows, and elsewhere the lamp's level; and
    // the run's own events play as the screen that shows them does
    // From Part 4's review, the fight on the card table plays on first,
    // drawn or not, so the Light it shows is the one it has played to
    const rules::RunView view = run_->view();
    const rules::Fight* fight = run_->fight();
    if (mode_ == Mode::Run && onTable_ && fight != nullptr)
    {
        fight_.playOn(*fight);
    }
    sound_->setMood(screen::run::runMood(
        view, onTable_ ? fight_.shownLight() : view.lamp));
    if (!onTable_)
    {
        runCues_.hear(*run_, catalog_);
    }
}

}
