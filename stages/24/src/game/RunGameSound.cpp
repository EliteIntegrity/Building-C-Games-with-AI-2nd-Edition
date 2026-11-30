// RunGame's sound, from Chapter 20: the real sound handed to every screen,
// the mood set every frame, and the volumes kept.
#include "RunGame.h"
#include <optional>   // std::optional, for volumes that weren't kept
#include "RunSave.h"
#include "platform/Saves.h"
#include "sound/Mood.h"

// From Chapter 20, how RunGame plays its sounds and music: it hands every
// screen the real sound, sets the mood every frame, and keeps the volumes.
// From Chapter 23, where the sound waits for the first click or key, it
// reads the volumes as it starts, but starts the sound only at LightLamp

namespace game
{

void RunGame::loadVolumes()
{
    // The volumes the title last set, or as the game starts the first time
    const std::optional<std::string> kept =
        platform::loadText(SETTINGS_SAVE);
    info_.volumes = kept.has_value() ? screen::run::volumesFrom(*kept)
                                     : screen::run::Volumes{};
}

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
          static_cast<screen::Audible*>(&log_),
          static_cast<screen::Audible*>(&dev_),
          static_cast<screen::Audible*>(&runCues_)})
    {
        screen->playThrough(*sound_);
    }
    fight_.playThrough(*sound_);
    practice_.playThrough(*sound_);
    sound_->setVolumes(info_.volumes.effects, info_.volumes.music);
}

void RunGame::setVolumes(const screen::run::Volumes& volumes)
{
    info_.volumes = volumes;
    if (sound_)
    {
        sound_->setVolumes(volumes.effects, volumes.music);
    }
    const std::string problem =
        platform::saveText(SETTINGS_SAVE, screen::run::volumesText(volumes));
    if (!problem.empty())
    {
        SDL_Log("Couldn't keep the volumes: %s", problem.c_str());
    }
}

void RunGame::playSound()
{
    // The practice fights set their own mood, as they draw, and from
    // Chapter 23, there's nothing to play until the sound starts
    if (mode_ == Mode::Practice || !sound_)
    {
        return;
    }

    // The title is in no run, and lights its lamp in full until Chapter 21
    if (mode_ == Mode::Title || !run_.has_value())
    {
        sound_->setMood(
            sound::moodAt(sound::Place::Title, sound::MAX_MOOD_LIGHT));
        return;
    }

    // In a fight, with its log or the dev screen over it, the mood follows
    // the Light the card table shows, and elsewhere the lamp's level; and
    // the run's own events play as the screen that shows them does
    const rules::RunView view = run_->view();
    sound_->setMood(screen::run::runMood(
        view, onTable_ ? fight_.shownLight() : view.lamp));
    if (!onTable_)
    {
        runCues_.hear(*run_, catalog_);
    }
}

}
