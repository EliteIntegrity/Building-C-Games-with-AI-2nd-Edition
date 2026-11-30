// Chapter 7's tests of records: a fight as its seed and its choices, written
// and read back, replayed to the same end, and proved by its hash; the
// simple player; and the golden record.
//
// The golden record is the first fight as playSimply() plays it, kept in
// tests/records: first_fight.txt holds its record, and first_fight.hash the
// fight's hash, as 16 hexadecimal digits. The record follows from the
// contract, so it comes with it. The hash depends on how describe() and the
// events are written out, which is the code's to choose, so it's saved once
// the code passes every other test, and from then on every build must
// replay the record to it. When the rules change on purpose, RULES_VERSION
// goes up, and both files are made again
#include <cstddef>   // std::size_t, for places in text
#include <cstdint>   // std::uint64_t, for hashes
#include <fstream>   // std::ifstream, to read tests/records
#include <optional>  // std::optional, for text that may not be a record
#include <sstream>   // std::ostringstream, to read a whole file
#include <string>    // std::string, for records as text
#include <vector>    // std::vector, for choices
#include "doctest/doctest.h"
#include "rules/Hash.h"
#include "TestHelpers.h"

using namespace rules;

// The text of a file in tests/records, or "" if there's no such file
static std::string readRecordFile(const std::string& name)
{
    std::ifstream file(std::string(RECORDS_DIR) + "/" + name,
                       std::ios::binary);
    std::ostringstream text;
    text << file.rdbuf();
    return text.str();
}

// A hash as tests/records keeps it: 16 hexadecimal digits, in lower case
static std::string hexHash(std::uint64_t hash)
{
    const char* digits = "0123456789abcdef";
    std::string text(16, '0');
    for (auto place = text.rbegin(); place != text.rend(); ++place)
    {
        *place = digits[hash % 16];
        hash /= 16;
    }
    return text;
}

// The text without the spaces and line endings at its ends
static std::string trimmed(const std::string& text)
{
    const std::size_t first = text.find_first_not_of(" \t\r\n");
    if (first == std::string::npos)
    {
        return "";
    }
    const std::size_t last = text.find_last_not_of(" \t\r\n");
    return text.substr(first, last - first + 1);
}

TEST_CASE("toText() writes the version, the seed and a line for each choice")
{
    Record record;
    CHECK(record.version == RULES_VERSION);
    const std::string version =
        "version " + std::to_string(RULES_VERSION) + "\n";
    CHECK(record.toText() == version + "seed 0\n");

    record.seed = 42;
    record.choices = {Choice::play(3, 0), Choice::play(1, NO_TARGET),
                      Choice::endTurn()};
    CHECK(record.toText() == version + "seed 42\nplay 3 0\nplay 1\nend\n");
}

TEST_CASE("fromText() reads back what toText() writes, with either line end")
{
    Record record;
    record.seed = 4294967295u;
    record.choices = {Choice::play(0, 0), Choice::play(2, NO_TARGET),
                      Choice::endTurn(), Choice::play(4, 1)};
    const std::optional<Record> back = Record::fromText(record.toText());
    REQUIRE(back.has_value());
    CHECK(*back == record);

    // Windows ends its lines with "\r\n"
    std::string windows;
    for (const char letter : record.toText())
    {
        if (letter == '\n')
        {
            windows += '\r';
        }
        windows += letter;
    }
    CHECK(Record::fromText(windows) == record);

    // A record from another version reads back as it is, so it can say so,
    // and so does one with no choices
    Record newer = record;
    newer.version = RULES_VERSION + 1;
    CHECK(Record::fromText(newer.toText()) == newer);
    Record none;
    none.seed = 9;
    CHECK(Record::fromText(none.toText()) == none);
}

TEST_CASE("fromText() refuses text that isn't a record")
{
    const std::string head = "version " + std::to_string(RULES_VERSION) +
                             "\n";
    const std::vector<std::string> wrong = {
        "",
        "hello\n",
        head,                          // no seed
        "seed 1\n",                    // no version
        "version one\nseed 1\n",
        head + "seed -1\n",
        head + "seed 4294967296\n",    // more than 32 bits
        head + "seed 1\njump\n",
        head + "seed 1\nplay\n",
        head + "seed 1\nplay x 0\n",
        head + "seed 1\nplay 1 2 3\n",
        head + "seed 1\nend 1\n"};
    for (const std::string& text : wrong)
    {
        CAPTURE(text);
        CHECK_FALSE(Record::fromText(text).has_value());
    }
}

TEST_CASE("replay() makes the same fight again, to the same end and hash")
{
    // The first fight's first five choices: two Braces, a Pick Swing, the
    // end of the turn, and a Trim the Wick whose draw reshuffles
    const Catalog catalog = starterCatalog();
    Fight fight(catalog, firstFight());
    const std::vector<Choice> choices = {
        Choice::play(0, NO_TARGET), Choice::play(0, NO_TARGET),
        Choice::play(0, 0), Choice::endTurn(), Choice::play(0, NO_TARGET)};
    for (const Choice& choice : choices)
    {
        REQUIRE(fight.apply(choice));
    }
    REQUIRE(lastEvent(fight, EventKind::DrawPileRefilled) != nullptr);
    const Record record = recordOf(fight);
    CHECK(record.version == RULES_VERSION);
    CHECK(record.seed == FIRST_FIGHT_SEED);
    CHECK(record.choices == choices);

    Fight again(catalog, firstFight());
    CHECK(replay(again, record));
    CHECK(again.choices() == choices);
    CHECK(again.state().describe() == fight.state().describe());
    CHECK(again.events().size() == fight.events().size());
    CHECK(again.hash() == fight.hash());

    // and from its text, as a saved game would be
    const std::optional<Record> saved = Record::fromText(record.toText());
    REQUIRE(saved.has_value());
    Fight loaded(catalog, firstFight());
    CHECK(replay(loaded, *saved));
    CHECK(loaded.hash() == fight.hash());
}

TEST_CASE("replay() refuses another version, another seed or a used fight")
{
    const Catalog catalog = starterCatalog();
    Record record;
    record.seed = FIRST_FIGHT_SEED;
    record.choices = {Choice::endTurn()};

    // Each of these changes nothing
    Fight fight(catalog, firstFight());
    const std::string before = fight.state().describe();
    Record newer = record;
    newer.version = RULES_VERSION + 1;
    CHECK_FALSE(replay(fight, newer));
    Record other = record;
    other.seed = FIRST_FIGHT_SEED + 1;
    CHECK_FALSE(replay(fight, other));
    CHECK(fight.choices().empty());
    CHECK(fight.state().describe() == before);

    Fight used(catalog, firstFight());
    REQUIRE(used.apply(Choice::endTurn()));
    CHECK_FALSE(replay(used, record));
    CHECK(used.choices().size() == 1);

    // The right record in a fresh fight replays
    CHECK(replay(fight, record));
    CHECK(fight.choices() == record.choices);
}

TEST_CASE("replay() stops at the first choice the fight refuses")
{
    const Catalog catalog = starterCatalog();
    Record record;
    record.seed = FIRST_FIGHT_SEED;
    record.choices = {Choice::endTurn(), Choice::play(9, 0),
                      Choice::endTurn()};
    Fight fight(catalog, firstFight());
    CHECK_FALSE(replay(fight, record));
    CHECK(fight.choices() == std::vector<Choice>{Choice::endTurn()});
    CHECK(fight.state().turn == 2);
}

TEST_CASE("hash() is the same for the same fight, and tells others apart")
{
    // It's FNV-1a, from Hash.h
    CHECK(fnv1a("") == 14695981039346656037ull);
    CHECK(fnv1a("a") == 12638187200555641996ull);
    CHECK(fnv1a("foobar") == 9625390261332436968ull);

    const Catalog catalog = starterCatalog();
    Fight fight(catalog, firstFight());
    Fight same(catalog, firstFight());
    CHECK(same.hash() == fight.hash());

    // A choice changes it
    REQUIRE(same.apply(Choice::play(0, NO_TARGET)));
    CHECK(same.hash() != fight.hash());

    // and so does another seed
    FightSetup setup = firstFight();
    setup.seed = FIRST_FIGHT_SEED + 1;
    Fight other(catalog, setup);
    CHECK(other.hash() != fight.hash());
}

TEST_CASE("playSimply() plays the first card it can, at the first enemy alive")
{
    // Heavy Hit kills the husk, and a Brace leaves no Stamina for Pick
    // Swing, but enough for Trim the Wick. Then it ends the turn. From then
    // on its Pick Swings go to the dummy, the first enemy still alive
    const Catalog catalog = testCatalog();
    std::vector<std::string> deck = {"heavy_hit", "brace", "pick_swing",
                                     "trim_the_wick"};
    for (const std::string& id : copies("pick_swing", 6))
    {
        deck.push_back(id);
    }
    const FightSetup setup = setupWith(deck, {"husk", "dummy"});
    Fight fight(catalog, setup);
    playSimply(fight);
    CHECK(fight.choices() ==
          std::vector<Choice>{Choice::play(0, 0), Choice::play(0, NO_TARGET),
                              Choice::play(1, NO_TARGET), Choice::endTurn(),
                              Choice::play(0, 1), Choice::play(0, 1),
                              Choice::play(0, 1), Choice::endTurn(),
                              Choice::play(0, NO_TARGET),
                              Choice::play(0, NO_TARGET),
                              Choice::play(0, 1)});
    CHECK(fight.state().won);
    CHECK(fight.state().turn == 3);
    checkEventsAddUp(fight, setup);
}

TEST_CASE("The golden record is the first fight, as playSimply() plays it")
{
    const Catalog catalog = starterCatalog();
    const FightSetup setup = firstFight();
    Fight fight(catalog, setup);
    playSimply(fight);

    // Won on turn 5, in the Bright, after the deck was shuffled as the fight
    // started and four times more
    const FightState& state = fight.state();
    CHECK(state.over);
    CHECK(state.won);
    CHECK(state.turn == 5);
    CHECK(state.health == 46);
    CHECK(state.guard == 8);
    CHECK(state.stamina == 0);
    CHECK(state.light == 6);
    CHECK(state.enemies[0].health == 0);
    CHECK(fight.choices().size() == 23);
    CHECK(amountsOf(fight.events(), EventKind::Shuffled) ==
          std::vector<int>{10, 5, 7, 6, 6});
    CHECK(amountsOf(fight.events(), EventKind::EnemyMoved).size() == 4);
    CHECK(state.shuffleStream.used() == 29);
    CHECK(state.fightStream.used() == 0);
    checkEventsAddUp(fight, setup);

    const std::optional<Record> golden =
        Record::fromText(readRecordFile("first_fight.txt"));
    REQUIRE_MESSAGE(golden.has_value(),
                    "tests/records/first_fight.txt is missing, or isn't a "
                    "record");
    CHECK(golden->seed == FIRST_FIGHT_SEED);
    CHECK(golden->choices == fight.choices());
}

TEST_CASE("The golden record replays to its hash in every build")
{
    const std::optional<Record> golden =
        Record::fromText(readRecordFile("first_fight.txt"));
    REQUIRE(golden.has_value());
    REQUIRE_MESSAGE(golden->version == RULES_VERSION,
                    "The rules version has changed since the golden record "
                    "was made. If that's meant, make it again");

    const Catalog catalog = starterCatalog();
    Fight fight(catalog, firstFight());
    REQUIRE(replay(fight, *golden));
    CHECK(fight.state().won);

    const std::string hash = hexHash(fight.hash());
    const std::string saved = trimmed(readRecordFile("first_fight.hash"));
    REQUIRE_MESSAGE(!saved.empty(),
                    "tests/records/first_fight.hash is missing. Once every "
                    "other test passes, save this build's hash in it: ",
                    hash);
    CHECK(saved == hash);
}
