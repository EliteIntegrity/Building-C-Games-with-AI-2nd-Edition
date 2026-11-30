// Chapter 24's tests of the browser's build, as docs/WEB.md says: the
// pictures' copies for the browser, each in a form the browser decodes
// itself, at its size, with its background, and nothing else among them;
// and the measuring script's own cases, tests/CheckDownload.cmake run on
// small pages of their own, each planted to catch a mistake it could make.
// What only a browser can show, docs/WEB.md says how it's shown
#include <filesystem>    // std::filesystem, to look among the copies
#include <ostream>       // std::ostream, so doctest can show a string_view
#include <set>           // std::set, for the files found and named
#include <string>        // std::string, for names, paths and what's said
#include <vector>        // std::vector, for a picture's copies
#include "doctest/doctest.h"
#include "Chapter24Helpers.h"
#include "screen/Pictures.h"

using namespace screen;
namespace fs = std::filesystem;

// The limit the title's download is held to unless the script is given
// another: 15 MB, of 1,048,576 bytes each, as docs/WEB.md counts them
constexpr long long FIFTEEN_MB = 15LL * 1024 * 1024;

TEST_CASE("Every picture has one copy for the browser, in a form the "
          "browser decodes itself, at its size, with its background")
{
    for (const Picture& picture : PICTURES)
    {
        CAPTURE(picture.name);
        const std::vector<std::string> copies = copiesOf(picture.name);
        REQUIRE(copies.size() == 1);
        const CopyHeader header = readCopyHeader(copies[0]);
        CAPTURE(copies[0]);

        // Its ending says its form, which its first bytes bear out
        const std::string ending = fs::path(copies[0]).extension().string();
        CHECK(header.form != "");
        CHECK("." + header.form == ending);

        // Half its picture's size, or the screen's for the title and caves,
        // which keeps its shape, as the table in docs/WEB.md has it
        const Size size = copySize(picture);
        CHECK(header.size.width == size.width);
        CHECK(header.size.height == size.height);
        CHECK(header.size.width * picture.height ==
              header.size.height * picture.width);

        // A figure cut out of its background can still be transparent, and
        // a picture painted to its edges can't be
        if (picture.background == Background::Transparent)
        {
            CHECK(header.alpha);
            CHECK(header.form != "jpg");
        }
        else
        {
            CHECK_FALSE(header.alpha);
        }
    }
}

TEST_CASE("Nothing is among the browser's copies but a picture's copy")
{
    std::set<std::string> named;
    for (const Picture& picture : PICTURES)
    {
        for (const std::string_view ending : COPY_ENDINGS)
        {
            named.insert(std::string(picture.name) + std::string(ending));
        }
    }
    const fs::path folder = copiesFolder();
    REQUIRE(fs::is_directory(folder));
    int found = 0;
    for (const fs::directory_entry& entry :
         fs::recursive_directory_iterator(folder))
    {
        if (entry.is_regular_file())
        {
            const std::string file =
                entry.path().lexically_relative(folder).generic_string();
            CAPTURE(file);
            CHECK(named.count(file) == 1);
            ++found;
        }
    }
    CHECK(found == static_cast<int>(PICTURES.size()));
}

TEST_CASE("The download check passes a page at its limit, and says how big "
          "it is")
{
    // Files that don't shrink count at their own sizes, as a server sends
    // them as they are
    const std::string page = freshPage("at_the_limit");
    writeUnshrinkable(page, "index.html", 1000, 1);
    writeUnshrinkable(page, "Wickdown.js", 2000, 2);
    writeUnshrinkable(page, "Wickdown.wasm", 3000, 3);
    const Measured measured = measure(page, 6000);
    CAPTURE(measured.said);
    CHECK(passed(measured));
    CHECK(reportedBytes(measured) == 6000);
    CHECK(reportedLimit(measured) == 6000);
}

TEST_CASE("The download check fails a page a byte over its limit")
{
    const std::string page = freshPage("a_byte_over");
    writeUnshrinkable(page, "index.html", 1000, 1);
    writeUnshrinkable(page, "Wickdown.js", 2000, 2);
    writeUnshrinkable(page, "Wickdown.wasm", 3000, 3);
    const Measured measured = measure(page, 5999);
    CAPTURE(measured.said);
    CHECK(over(measured));
    CHECK(reportedBytes(measured) == 6000);
    CHECK(reportedLimit(measured) == 5999);
}

TEST_CASE("The download check counts a file as a server sends it, "
          "compressed, where that's smaller")
{
    // A megabyte of nothing gzips to a few hundred bytes at most, so the
    // page fits in 20,000 bytes only when it's counted compressed
    const std::string page = freshPage("compressed");
    writeUnshrinkable(page, "index.html", 1000, 4);
    writeZeros(page, "Wickdown.data", 1024 * 1024);
    const Measured measured = measure(page, 20000);
    CAPTURE(measured.said);
    CHECK(passed(measured));
    CHECK(reportedBytes(measured) > 1000);
    CHECK(reportedBytes(measured) < 20000);
}

TEST_CASE("The download check leaves out the page's own folder named "
          "later, and only that")
{
    const std::string page = freshPage("later");
    writeUnshrinkable(page, "index.html", 1000, 5);
    writeUnshrinkable(page, "later/music/title/base.ogg", 50000, 6);
    writeUnshrinkable(page, "later/cards/brace.webp", 7000, 7);

    // Files that only look as though they come later are the title's
    writeUnshrinkable(page, "pictures/later/title.webp", 300, 8);
    writeUnshrinkable(page, "later.txt", 200, 9);
    writeUnshrinkable(page, "laterish/sounds.bin", 100, 10);
    const Measured measured = measure(page, FIFTEEN_MB);
    CAPTURE(measured.said);
    CHECK(passed(measured));
    CHECK(reportedBytes(measured) == 1000 + 300 + 200 + 100);
}

TEST_CASE("The download check counts the page's files at any depth")
{
    const std::string page = freshPage("deep");
    writeUnshrinkable(page, "index.html", 1000, 11);
    writeUnshrinkable(page, "Wickdown.js", 100, 12);
    writeUnshrinkable(page, "files/data/cards.bin", 400, 13);
    writeUnshrinkable(page, "files/a/b/c/d.bin", 50, 14);
    const Measured measured = measure(page, FIFTEEN_MB);
    CAPTURE(measured.said);
    CHECK(passed(measured));
    CHECK(reportedBytes(measured) == 1000 + 100 + 400 + 50);
}

TEST_CASE("The download check holds a page to 15 MB unless it's given "
          "another limit")
{
    const std::string small = freshPage("default_limit");
    writeUnshrinkable(small, "index.html", 1000, 15);
    const Measured fits = measure(small);
    CAPTURE(fits.said);
    CHECK(passed(fits));
    CHECK(reportedBytes(fits) == 1000);
    CHECK(reportedLimit(fits) == FIFTEEN_MB);

    // A page a byte over 15 MB fails, so the limit is held to, not only
    // said
    const std::string big = freshPage("over_15_mb");
    writeUnshrinkable(big, "index.html", 1000, 16);
    writeUnshrinkable(big, "Wickdown.wasm",
                      static_cast<std::size_t>(FIFTEEN_MB) - 999, 17);
    const Measured tooBig = measure(big);
    CAPTURE(tooBig.said);
    CHECK(over(tooBig));
    CHECK(reportedBytes(tooBig) == FIFTEEN_MB + 1);
    CHECK(reportedLimit(tooBig) == FIFTEEN_MB);
}

TEST_CASE("The download check finds no page in a folder without its "
          "index.html, and fails rather than measure nothing")
{
    // A folder that isn't there, one that's empty, and one with only what
    // comes later and a page's program, but no page
    const std::string gone = freshPage("not_there") + "/gone";
    const std::string empty = freshPage("empty");
    const std::string noIndex = freshPage("no_index");
    writeUnshrinkable(noIndex, "Wickdown.js", 100, 18);
    writeUnshrinkable(noIndex, "later/title.webp", 100, 19);
    for (const std::string& folder : {gone, empty, noIndex})
    {
        CAPTURE(folder);
        const Measured measured = measure(folder, FIFTEEN_MB);
        CAPTURE(measured.said);
        CHECK(measured.code != 0);
        CHECK(measured.said.find(folder + " has no index.html to measure") !=
              std::string::npos);
        CHECK_FALSE(passed(measured));
    }
}
