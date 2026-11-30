// From Part 6's review: what RunGame does for the release check alone, as
// docs/SHIP.md says: names everything it loads after its title, for the
// platform's load check, and starts the practice fight the crash check
// knows.
#include "RunGame.h"
#include <string>    // std::string, for each file's path
#include "screen/Pictures.h"
#include "sound/Cues.h"
#include "sound/Mood.h"

namespace game
{

platform::App::CheckFiles RunGame::filesToLoad() const
{
    // Every picture, named as the canvas names it to the assets, and every
    // cue and every layer of every place's music, from the assets folder,
    // as the sound reads them
    CheckFiles files;
    for (const screen::Picture& picture : screen::PICTURES)
    {
        files.pictures.push_back(std::string(PICTURES_DIR) + "/" +
                                 std::string(picture.name));
    }
    for (const sound::CueFile& cue : sound::CUES)
    {
        files.sounds.push_back(std::string(ASSETS_DIR) + "/" +
                               std::string(cue.file));
    }
    for (int place = 0; place < sound::PLACE_COUNT; ++place)
    {
        for (int layer = 0; layer < sound::LAYER_COUNT; ++layer)
        {
            files.sounds.push_back(
                std::string(ASSETS_DIR) + "/" +
                sound::musicFile(static_cast<sound::Place>(place),
                                 static_cast<sound::Layer>(layer)));
        }
    }
    return files;
}

bool RunGame::startCheckFight()
{
    practice_.toChoice();
    show(Mode::Practice);
    return practice_.startCheckFight(platform::CHECK_FIGHT_SEED);
}

}
