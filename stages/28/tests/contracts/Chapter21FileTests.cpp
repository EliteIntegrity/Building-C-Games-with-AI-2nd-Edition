// Chapter 21's tests of the pictures' files: every picture in the list has
// its file among the game's pictures, a PNG at the size the list gives it,
// that can be transparent if the list says it has no background; and
// nothing is there that the list doesn't name. Whether each file's pixels
// have their background, as the list says, needs SDL to read them, so the
// real canvas's harness checks that, in
// tests/canvas/CanvasPictureFileTests.cpp
#include <filesystem>    // std::filesystem, to look among the pictures
#include <ostream>       // std::ostream, so doctest can show a string_view
#include <set>           // std::set, for the files found
#include <string>        // std::string, for names and paths
#include "doctest/doctest.h"
#include "PictureFiles.h"
#include "screen/Pictures.h"

using namespace screen;
namespace fs = std::filesystem;

TEST_CASE("Every picture in the list has its file, a PNG at its size")
{
    for (const Picture& picture : PICTURES)
    {
        CAPTURE(picture.name);
        const PngHeader header = readPngHeader(picturePath(picture.name));
        REQUIRE(header.png);
        CHECK(header.width == picture.width);
        CHECK(header.height == picture.height);

        // A figure cut out of its background needs pixels that can be
        // transparent
        if (picture.background == Background::Transparent)
        {
            CHECK(canBeTransparent(header));
        }
    }
}

TEST_CASE("Nothing is among the game's pictures that the list doesn't name")
{
    std::set<std::string> listed;
    for (const Picture& picture : PICTURES)
    {
        listed.insert(std::string(picture.name) + ".png");
    }
    const fs::path folder = PICTURES_DIR;
    REQUIRE(fs::is_directory(folder));
    std::set<std::string> found;
    for (const fs::directory_entry& entry :
         fs::recursive_directory_iterator(folder))
    {
        if (entry.is_regular_file())
        {
            found.insert(entry.path().lexically_relative(folder)
                             .generic_string());
        }
    }
    for (const std::string& file : found)
    {
        CAPTURE(file);
        CHECK(listed.count(file) == 1);
    }
    CHECK(found.size() == listed.size());
}

TEST_CASE("A PNG's header is read as it is, and what isn't a PNG is not "
          "one")
{
    // A card's picture is painted to its edges, and an enemy is cut out
    const PngHeader card = readPngHeader(picturePath("cards/pick_swing"));
    CHECK(card.png);
    CHECK(card.width == 1024);
    CHECK(card.height == 768);
    const PngHeader enemy =
        readPngHeader(picturePath("enemies/pale_crawler"));
    CHECK(enemy.png);
    CHECK(enemy.colorType == 6);
    CHECK(canBeTransparent(enemy));

    // A file that isn't there, and one that isn't a PNG, aren't PNGs
    CHECK_FALSE(readPngHeader(picturePath("cards/no_such_card")).png);
    CHECK_FALSE(readPngHeader(std::string(DATA_DIR) + "/cards.json").png);
}
