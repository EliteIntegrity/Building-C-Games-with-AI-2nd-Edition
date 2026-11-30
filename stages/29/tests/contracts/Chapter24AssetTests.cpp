// Chapter 24's tests of the assets on Windows, platform/Assets.h, as
// docs/WEB.md says: every asset ready, the pictures', the sounds' and the
// music's, asking for one changing nothing, and no picture given for one with
// no PNG, or a file that isn't one. A picture that's given needs SDL to free,
// so the real canvas's harness checks that, in
// tests/canvas/CanvasAssetTests.cpp, with what the canvas does with it. In a
// browser, what's ready and what's asked for only the browser can show
#include <cstddef>       // std::size_t, for places among the files
#include <filesystem>    // std::filesystem, for a folder of the test's own
#include <fstream>       // std::ofstream, for a file that isn't a PNG
#include <string>        // std::string, for paths
#include <vector>        // std::vector, for every asset's path
#include "doctest/doctest.h"
#include "platform/Assets.h"
#include "screen/Pictures.h"
#include "sound/Cues.h"
#include "sound/Mood.h"

namespace fs = std::filesystem;

namespace
{

// The path of every asset the game opens on Windows: every cue's file and
// every layer of every place's music, in the assets folder, and every
// picture's PNG, in the pictures' folder
std::vector<std::string> everyAsset()
{
    std::vector<std::string> paths;
    for (const sound::CueFile& cue : sound::CUES)
    {
        paths.push_back(std::string(ASSETS_DIR) + "/" + std::string(cue.file));
    }
    for (int place = 0; place < sound::PLACE_COUNT; ++place)
    {
        for (int layer = 0; layer < sound::LAYER_COUNT; ++layer)
        {
            paths.push_back(std::string(ASSETS_DIR) + "/" +
                            sound::musicFile(static_cast<sound::Place>(place),
                                             static_cast<sound::Layer>(layer)));
        }
    }
    for (const screen::Picture& picture : screen::PICTURES)
    {
        paths.push_back(std::string(PICTURES_DIR) + "/" +
                        std::string(picture.name) + ".png");
    }
    return paths;
}

}

TEST_CASE("On Windows every asset is ready, and asking for one changes "
          "nothing")
{
    std::vector<std::string> paths = everyAsset();
    const auto music =
        static_cast<std::size_t>(sound::PLACE_COUNT * sound::LAYER_COUNT);
    REQUIRE(paths.size() == static_cast<std::size_t>(sound::CUE_COUNT) +
                                music + screen::PICTURE_COUNT);

    // A file that isn't there is ready too: opening it finds it missing,
    // as it always has on Windows
    paths.push_back(std::string(ASSETS_DIR) + "/music/nowhere/base.ogg");
    for (const std::string& path : paths)
    {
        CAPTURE(path);
        CHECK(platform::assetReady(path));
        platform::wantAsset(path);
        platform::wantAsset(path);
        CHECK(platform::assetReady(path));
    }
}

TEST_CASE("On Windows no picture is given for a name with no PNG, or for a "
          "file that isn't a PNG")
{
    // No picture has this name, and a name is matched whole, so the PNG's
    // own path, with its ending, names none
    const std::string pictures = PICTURES_DIR;
    CHECK(platform::loadPicture(pictures + "/cards/not_a_card") == nullptr);
    CHECK(platform::loadPicture(pictures + "/title.png") == nullptr);

    // Words, in a file named as a PNG, in a folder of the test's own
    const fs::path folder = fs::path(ASSETS_WORK_DIR) / "test";
    fs::create_directories(folder);
    std::ofstream(folder / "words.png", std::ios::binary)
        << "These are words, not a picture";
    CHECK(platform::loadPicture((folder / "words").generic_string()) ==
          nullptr);
}
