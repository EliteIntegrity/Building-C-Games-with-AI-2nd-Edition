// Chapter 25's tests of the same game on Windows and in Node, as
// docs/SAME.md says, which run in tests in both builds: the no-decoder
// check's own cases, which CTest runs on the page as no_decoder; the runner
// check, with this build's runner, catching a run saved in a browser that
// replays to another hash, and one that isn't there; and bad data reported,
// with nothing thrown, whatever nlohmann/json would throw for if asked
// carelessly. The same-order check's cases are in Chapter25OrderTests.cpp
#include <optional>      // std::optional, for files the loader may leave out
#include <string>        // std::string, for files, texts and what's said
#include <utility>       // std::pair, for a file's name and its text
#include <vector>        // std::vector, for the problems found
#include "doctest/doctest.h"
#include "Chapter25Helpers.h"
#include "DataHelpers.h"
#include "content/Load.h"

namespace
{

// SDL's own words, when its reader of a PNG, SDL_LoadPNG(), or of a BMP,
// SDL_LoadBMP(), is given another kind of file, which no other part of SDL
// says, so a page's code that holds them holds the reader
const std::string PNG_READER = "File is not a PNG file";
const std::string BMP_READER = "File is not a Windows BMP file";

// What a .wasm holds around the words looked for: bytes of every kind, a
// zero among them, as code and data have
std::string codeAround(const std::string& words)
{
    std::string bytes;
    for (int at = 0; at < 600; ++at)
    {
        bytes += static_cast<char>((at * 37 + 11) % 256);
    }
    return bytes + std::string(3, '\0') + words + std::string(2, '\0') +
           bytes;
}

// stb_image's own words, which the page's code holds through SDL's
// conversion of a camera's frames, and which the check lets be
const std::string STB_WORDS =
    "Corrupt PNG" + std::string(1, '\0') + "Not a PNG" +
    std::string(1, '\0') + "Corrupt JPEG" + std::string(1, '\0') +
    "PNG not supported: unknown PNG chunk type";

// The six data files' text, from the real data, with one replaced
struct DataTexts
{
    std::string cards = dataText("cards.json");
    std::string enemies = dataText("enemies.json");
    std::string tuning = dataText("tuning.json");
    std::string finds = dataText("finds.json");
    std::string encounters = dataText("encounters.json");
    std::string discoveries = dataText("discoveries.json");
};

// The real data, with this file's text replaced, loaded as the game loads
// it, which must throw nothing
content::Content loadedWith(const std::string& file, const std::string& text)
{
    DataTexts texts;
    const std::vector<std::pair<std::string, std::string*>> files = {
        {"cards.json", &texts.cards},
        {"enemies.json", &texts.enemies},
        {"tuning.json", &texts.tuning},
        {"finds.json", &texts.finds},
        {"encounters.json", &texts.encounters},
        {"discoveries.json", &texts.discoveries}};
    for (const auto& [name, field] : files)
    {
        if (file == name)
        {
            *field = text;
        }
    }
    content::Content loaded;
    CHECK_NOTHROW(loaded = content::loadText(
                      texts.cards, texts.enemies, texts.tuning, texts.finds,
                      texts.encounters, texts.discoveries));
    return loaded;
}

// Whether any of the problems is in this file
bool hasProblemIn(const content::Content& loaded, const std::string& file)
{
    for (const content::Problem& problem : loaded.problems)
    {
        if (problem.file == file)
        {
            return true;
        }
    }
    return false;
}

// A records folder copied from tests/records, with a run as saved in a
// browser, browser-22.txt, whose hash file holds this hash
std::string recordsWithBrowserRun(const std::string& name,
                                  const std::string& hash)
{
    const std::string records = freshFolder(name);
    copyRecords(records);
    writeFile(records, "browser-22.txt", recordText("run-22.txt"));
    writeFile(records, "browser-22.hash", hash + "\n");
    return records;
}

// run-22.txt's hash, as tests/records keeps it, without its line's end
std::string run22Hash()
{
    std::string hash = recordText("run-22.hash");
    while (!hash.empty() && (hash.back() == '\n' || hash.back() == '\r'))
    {
        hash.pop_back();
    }
    return hash;
}

}

TEST_CASE("The no-decoder check passes a page's code with no reader of a "
          "picture's file, stb_image's words and all, and says so")
{
    const std::string folder = freshFolder("decoder_none");
    const std::string wasm = folder + "/Wickdown.wasm";
    writeFile(folder, "Wickdown.wasm", codeAround(STB_WORDS));
    const Checked checked = checkDecoders(wasm);
    CAPTURE(checked.said);
    CHECK(passedSaying(checked, "The no-decoder check passed"));
}

TEST_CASE("The no-decoder check fails a page's code that holds SDL's reader "
          "of a PNG, or of a BMP, naming each")
{
    const std::string folder = freshFolder("decoder_found");
    const std::string png = folder + "/png.wasm";
    const std::string bmp = folder + "/bmp.wasm";
    const std::string both = folder + "/both.wasm";
    writeFile(folder, "png.wasm", codeAround(STB_WORDS + PNG_READER));
    writeFile(folder, "bmp.wasm", codeAround(BMP_READER));
    writeFile(folder, "both.wasm",
              codeAround(BMP_READER) + codeAround(PNG_READER));

    const Checked byPng = checkDecoders(png);
    CAPTURE(byPng.said);
    CHECK(failed(byPng));
    CHECK(saidLine(byPng, png + " holds SDL's reader of PNG"));
    CHECK_FALSE(saidLine(byPng, png + " holds SDL's reader of BMP"));

    const Checked byBmp = checkDecoders(bmp);
    CAPTURE(byBmp.said);
    CHECK(failed(byBmp));
    CHECK(saidLine(byBmp, bmp + " holds SDL's reader of BMP"));
    CHECK_FALSE(saidLine(byBmp, bmp + " holds SDL's reader of PNG"));

    const Checked byBoth = checkDecoders(both);
    CAPTURE(byBoth.said);
    CHECK(failed(byBoth));
    CHECK(saidLine(byBoth, both + " holds SDL's reader of PNG"));
    CHECK(saidLine(byBoth, both + " holds SDL's reader of BMP"));
}

TEST_CASE("The no-decoder check fails a page's code that isn't there, rather "
          "than find nothing in it")
{
    const std::string gone = freshFolder("decoder_gone") + "/Wickdown.wasm";
    const Checked checked = checkDecoders(gone);
    CAPTURE(checked.said);
    CHECK(failed(checked));
    CHECK(saidLine(checked, gone + " isn't there to look in"));
}

TEST_CASE("The runner check passes a run saved in a browser that this "
          "build's runner replays to the hash the browser had")
{
    const std::string records =
        recordsWithBrowserRun("records_same", run22Hash());
    const Checked checked = checkRecords(records);
    CAPTURE(checked.said);
    CHECK(passedSaying(checked, "The runner check passed"));
}

TEST_CASE("The runner check catches a run saved in a browser that this "
          "build's runner replays to another hash, naming it")
{
    // One digit changed, as a browser, or a build, that played the run
    // differently would have it
    std::string other = run22Hash();
    REQUIRE(other.size() == 16);
    other.back() = other.back() == '0' ? '1' : '0';
    const std::string records = recordsWithBrowserRun("records_other", other);
    const Checked checked = checkRecords(records);
    CAPTURE(checked.said);
    CHECK(failed(checked));
    CHECK(checked.said.find("browser-22.txt") != std::string::npos);
    CHECK(checked.said.find(other) != std::string::npos);
}

TEST_CASE("The runner check fails a records folder with no run saved in a "
          "browser, saying so")
{
    const std::string records = freshFolder("records_no_browser");
    copyRecords(records);
    const Checked checked = checkRecords(records);
    CAPTURE(checked.said);
    CHECK(failed(checked));
    CHECK(checked.said.find(records + " has no run saved in a browser") !=
          std::string::npos);
}

TEST_CASE("Bad data is reported as a problem in its file, with nothing "
          "thrown, whatever nlohmann/json would throw for")
{
    const std::string health = "\"startingHealth\": 50";
    const std::string realTuning = dataText("tuning.json");
    REQUIRE(realTuning.find(health) != std::string::npos);
    const std::string cards = dataText("cards.json");
    REQUIRE(cards.find("\"name\": \"") != std::string::npos);

    // A file that isn't JSON at all, and one cut short
    CHECK(hasProblemIn(loadedWith("cards.json", "these aren't cards"),
                       "cards.json"));
    const std::string enemies = dataText("enemies.json");
    CHECK(hasProblemIn(
        loadedWith("enemies.json", enemies.substr(0, enemies.size() / 2)),
        "enemies.json"));

    // Bytes that aren't UTF-8, inside a card's name
    std::string notUtf8 = cards;
    notUtf8.insert(notUtf8.find("\"name\": \"") + 9, "\xff\xfe");
    CHECK(hasProblemIn(loadedWith("cards.json", notUtf8), "cards.json"));

    // A number too big for any whole number, a word where a number belongs,
    // and a number where a word does
    std::string tooBig = realTuning;
    tooBig.replace(tooBig.find(health), health.size(),
                   "\"startingHealth\": 99999999999999999999999999");
    CHECK(hasProblemIn(loadedWith("tuning.json", tooBig), "tuning.json"));
    std::string word = realTuning;
    word.replace(word.find(health), health.size(),
                 "\"startingHealth\": \"fifty\"");
    CHECK(hasProblemIn(loadedWith("tuning.json", word), "tuning.json"));
    std::string number = cards;
    const std::size_t name = number.find("\"name\": \"") + 8;
    number.replace(name, number.find('"', name + 1) + 1 - name, "7");
    CHECK(hasProblemIn(loadedWith("cards.json", number), "cards.json"));

    // A list where the file's object belongs, and an object where its list
    // of entries does
    CHECK(hasProblemIn(loadedWith("tuning.json", "[1, 2, 3]"),
                       "tuning.json"));
    CHECK(hasProblemIn(loadedWith("finds.json", "{\"id\": \"x\"}"),
                       "finds.json"));

    // Lists nested 10,000 deep, as an entry of the cards
    const std::string deep =
        "[" + std::string(10000, '[') + std::string(10000, ']') + "]";
    CHECK(hasProblemIn(loadedWith("cards.json", deep), "cards.json"));
}
