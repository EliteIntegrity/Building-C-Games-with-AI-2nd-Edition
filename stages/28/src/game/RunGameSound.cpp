// RunGame's sound, from Chapter 20: the real sound handed to every screen,
// the mood set every frame, and the volumes kept, from Chapter 28 with the
// Field Journal in the same settings' save.
#include "RunGame.h"
#include <optional>   // std::optional, for volumes that weren't kept
#include "RunSave.h"
#include "platform/Assets.h"
#include "platform/Saves.h"
#include "sound/Mood.h"

// From Chapter 20, how RunGame plays its sounds and music: it hands every
// screen the real sound, sets the mood every frame, and keeps the volumes.
// From Chapter 23, where the sound waits for the first click or key, it
// reads the volumes as it starts, but starts the sound only at LightLamp.
// From Chapter 28, the settings' save holds the Field Journal after the
// volumes, and the game keeps both whenever either changes

namespace game
{

void RunGame::loadSettings()
{
    // The volumes the title last set, or as the game starts the first time,
    // and from Chapter 28 the Field Journal, which a save from before it,
    // or none at all, holds empty
    const std::optional<std::string> kept =
        platform::loadText(SETTINGS_SAVE);
    info_.volumes = kept.has_value() ? screen::run::volumesFrom(*kept)
                                     : screen::run::Volumes{};
    journal_ = kept.has_value() ? words::journalFrom(*kept)
                                : words::Journal{};
}

void RunGame::saveSettings()
{
    const std::string problem = platform::saveText(
        SETTINGS_SAVE, screen::run::settingsText(info_.volumes, journal_));

    // From Part 4's review, the title says so until a keeping works, since
    // the next start would play at the volumes kept before, and from
    // Chapter 28, open the journal as it was kept before
    info_.volumesProblem =
        problem.empty()
            ? ""
            : "Couldn't keep the volumes and the Field Journal: " + problem;
    if (!problem.empty())
    {
        SDL_Log("%s", info_.volumesProblem.c_str());
    }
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
          static_cast<screen::Audible*>(&journalScreen_),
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
    saveSettings();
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
    // and from Chapter 28 the Field Journal, which it opens, plays its mood
    if (mode_ == Mode::Title || mode_ == Mode::Journal || !run_.has_value())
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
