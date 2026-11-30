// Chapter 16's tests of a run's record: it says it's a run's on its first
// line, and holds the data's fingerprint, and a line for each of the run's
// choices, which read back. A whole run replays from it to the same end and
// hash, as the game's save after every choice does, and a record from
// another version, seed or data, or a fight's, won't replay in a run
#include <cstddef>   // std::size_t, for counting choices
#include <cstdint>   // std::uint32_t and std::uint64_t, for seeds and data
#include <optional>  // std::optional, for text that may not be a record
#include <string>    // std::string, for records as text
#include <vector>    // std::vector, for choices
#include "doctest/doctest.h"
#include "Chapter16Helpers.h"

using namespace rules;
using P = PlaceKind;

// The first four lines of a run's record of this version of the rules,
// with the fingerprint 0123456789abcdef and the seed 42
static std::string runHead()
{
    return "run\nversion " + std::to_string(RULES_VERSION) +
           "\ndata 0123456789abcdef\nseed 42\n";
}

// The text with "\r\n" for every "\n", as Windows ends its lines
static std::string windowsText(const std::string& text)
{
    std::string windows;
    for (const char letter : text)
    {
        if (letter == '\n')
        {
            windows += '\r';
        }
        windows += letter;
    }
    return windows;
}

// A run's record with one choice of every kind, the fight's among them
static Record everyChoice()
{
    Record record;
    record.run = true;
    record.fingerprint = 0x0123456789abcdefull;
    record.seed = 42;
    record.choices = {
        Choice::path(2),         Choice::play(0, 0),
        Choice::endTurn(),       Choice::takeCard(1),
        Choice::skipCards(),     Choice::rest(),
        Choice::mend(3),         Choice::trim(),
        Choice::buyCard(2),      Choice::buyFind(1),
        Choice::leaveCard(4),    Choice::moveOn(),
        Choice::option(1),       Choice::option(1, 4),
        Choice::giveCard("brace"), Choice::setHealth(20, NO_TARGET),
        Choice::play(2, NO_TARGET)};
    return record;
}

TEST_CASE("A run's record says so, and its data, then each choice, a line each")
{
    CHECK(everyChoice().toText() ==
          runHead() +
              "path 2\nplay 0 0\nend\ntake 1\nskip\ncamp rest\n"
              "camp mend 3\ncamp trim\nbuy card 2\nbuy find 1\nleave 4\n"
              "move on\noption 1\noption 1 4\ngive brace\nhealth 20\n"
              "play 2\n");

    // The fingerprint is always 16 digits, and a fight's record is as it was,
    // with no "run" or "data" line, whatever its choices
    Record small;
    small.run = true;
    small.fingerprint = 255;
    small.seed = 7;
    CHECK(small.toText() == "run\nversion " + std::to_string(RULES_VERSION) +
                                "\ndata 00000000000000ff\nseed 7\n");
    Record fight;
    fight.seed = 7;
    fight.choices = {Choice::path(2), Choice::rest()};
    CHECK_FALSE(fight.run);
    CHECK(fight.fingerprint == 0);
    CHECK(fight.toText() == "version " + std::to_string(RULES_VERSION) +
                                "\nseed 7\npath 2\ncamp rest\n");

    // From Part 5's review, a fight's record with the data's fingerprint has
    // its "data" line after its version too, and still no "run" line
    fight.fingerprint = 255;
    CHECK(fight.toText() == "version " + std::to_string(RULES_VERSION) +
                                "\ndata 00000000000000ff\nseed 7\npath 2\n"
                                "camp rest\n");
}

TEST_CASE("fromText() reads a run's record back, with either line end")
{
    const Record record = everyChoice();
    const std::optional<Record> back = Record::fromText(record.toText());
    REQUIRE(back.has_value());
    CHECK(*back == record);
    CHECK(Record::fromText(windowsText(record.toText())) == record);

    // with its fingerprint's digits in either case, and with no choices
    std::string upper = record.toText();
    const std::size_t data = upper.find("0123456789abcdef");
    REQUIRE(data != std::string::npos);
    upper.replace(data, 16, "0123456789ABCDEF");
    CHECK(Record::fromText(upper) == record);
    Record none;
    none.run = true;
    none.fingerprint = 18446744073709551615ull;
    none.seed = 4294967295u;
    CHECK(Record::fromText(none.toText()) == none);

    // and a fight's record with a run's choices, which a fight would refuse
    Record fight;
    fight.seed = 9;
    fight.choices = {Choice::option(0, 2), Choice::moveOn()};
    CHECK(Record::fromText(fight.toText()) == fight);

    // From Part 5's review, with its data's fingerprint too
    fight.fingerprint = 0x0123456789abcdefull;
    CHECK(Record::fromText(fight.toText()) == fight);
    CHECK(Record::fromText(windowsText(fight.toText())) == fight);
}

TEST_CASE("fromText() refuses a run's record that isn't one")
{
    const std::string version = "version " + std::to_string(RULES_VERSION);
    const std::vector<std::string> wrong = {
        "run\n",
        "run\n" + version + "\nseed 42\n",                    // no data
        "run\n" + version + "\ndata 0123456789abcde\nseed 42\n",
        "run\n" + version + "\ndata 0123456789abcdef0\nseed 42\n",
        "run\n" + version + "\ndata 0123456789abcdeg\nseed 42\n",
        "run\n" + version + "\ndata\nseed 42\n",
        "run\n" + version + "\ndata 01234567 89abcdef\nseed 42\n",
        "run\ndata 0123456789abcdef\n" + version + "\nseed 42\n",
        "run\n" + version + "\nseed 42\ndata 0123456789abcdef\n",
        version + "\nrun\ndata 0123456789abcdef\nseed 42\n",
        // From Part 5's review, a fight's may have a "data" line, but only
        // a whole one, between its version and its seed
        version + "\ndata 0123456789abcde\nseed 42\n",
        version + "\ndata\nseed 42\n",
        version + "\nseed 42\ndata 0123456789abcdef\n",
        version + "\ndata 0123456789abcdef\n",
        "run 1\n" + version + "\ndata 0123456789abcdef\nseed 42\n",
        runHead() + "run\n",
        runHead() + "path\n",
        runHead() + "path 1 2\n",
        runHead() + "path x\n",
        runHead() + "take\n",
        runHead() + "take 1 2\n",
        runHead() + "skip 1\n",
        runHead() + "camp\n",
        runHead() + "camp sleep\n",
        runHead() + "camp mend\n",
        runHead() + "camp mend x\n",
        runHead() + "camp rest 1\n",
        runHead() + "camp trim 2\n",
        runHead() + "rest\n",
        runHead() + "buy\n",
        runHead() + "buy card\n",
        runHead() + "buy gem 1\n",
        runHead() + "buy card 1 2\n",
        runHead() + "leave\n",
        runHead() + "leave x\n",
        runHead() + "move\n",
        runHead() + "move off\n",
        runHead() + "move on 1\n",
        runHead() + "option\n",
        runHead() + "option x\n",
        runHead() + "option 1 2 3\n"};
    for (const std::string& text : wrong)
    {
        CAPTURE(text);
        CHECK_FALSE(Record::fromText(text).has_value());
    }
}

TEST_CASE("A run's record is its seed, its data's fingerprint and its choices")
{
    const Catalog catalog = chapter16Catalog();
    RunSetup setup = runSetupWith(lineMap({P::Camp}));
    setup.fingerprint = 77;
    Run run(catalog, setup);
    Record record = run.record();
    CHECK(record.run);
    CHECK(record.version == RULES_VERSION);
    CHECK(record.seed == RUN_SEED);
    CHECK(record.fingerprint == 77);
    CHECK(record.choices.empty());

    choose(run, Choice::path(BOSS_COLUMN));
    choose(run, Choice::mend(0));
    choose(run, Choice::path(BOSS_COLUMN));
    choose(run, Choice::play(0, 0));
    record = run.record();
    CHECK(record.choices == run.choices());
    CHECK(record.choices ==
          std::vector<Choice>{Choice::path(BOSS_COLUMN), Choice::mend(0),
                              Choice::path(BOSS_COLUMN), Choice::play(0, 0)});
}

TEST_CASE("A whole run replays to the same end and hash, from its text too")
{
    const Catalog catalog = chapter16Catalog();
    for (std::uint32_t seed = 1; seed <= 10; ++seed)
    {
        CAPTURE(seed);
        const RunSetup setup =
            newRun(catalog, RunTuning{}, starterDeck(), 50, seed, 1234);
        Run run(catalog, setup);
        playRunSimply(run);
        const RunPhase phase = run.state().phase;
        CHECK((phase == RunPhase::Won || phase == RunPhase::Lost));
        checkRunEventsAddUp(run, setup);

        const Record record = run.record();
        Run again(catalog, setup);
        CHECK(replay(again, record));
        CHECK(again.choices() == run.choices());
        CHECK(again.state().describe() == run.state().describe());
        CHECK(again.events().size() == run.events().size());
        CHECK(again.view() == run.view());
        CHECK(again.hash() == run.hash());

        // as a saved game's text would
        const std::optional<Record> saved = Record::fromText(record.toText());
        REQUIRE(saved.has_value());
        CHECK(*saved == record);
        Run loaded(catalog, setup);
        CHECK(replay(loaded, *saved));
        CHECK(loaded.hash() == run.hash());
    }
}

TEST_CASE("The record saved after any choice replays to the run as it was")
{
    // The game saves after every choice, so each record so far is a save
    const Catalog catalog = chapter16Catalog();
    const RunSetup setup =
        newRun(catalog, RunTuning{}, starterDeck(), 50, RUN_SEED, 1234);
    Run full(catalog, setup);
    playRunSimply(full);
    Run run(catalog, setup);
    std::vector<std::uint64_t> hashes = {run.hash()};
    std::vector<std::string> saves = {run.record().toText()};
    for (const Choice& choice : full.choices())
    {
        choose(run, choice);
        hashes.push_back(run.hash());
        saves.push_back(run.record().toText());
    }
    CHECK(hashes.back() == full.hash());
    for (std::size_t save = 0; save < saves.size(); ++save)
    {
        CAPTURE(save);
        const std::optional<Record> record = Record::fromText(saves[save]);
        REQUIRE(record.has_value());
        Run loaded(catalog, setup);
        CHECK(replay(loaded, *record));
        CHECK(loaded.choices().size() == save);
        CHECK(loaded.hash() == hashes[save]);
    }
}

TEST_CASE("replay() refuses another version, seed or data, or a fight's record")
{
    const Catalog catalog = chapter16Catalog();
    RunSetup setup = runSetupWith(lineMap());
    setup.fingerprint = 77;
    Run played(catalog, setup);
    choose(played, Choice::path(BOSS_COLUMN));
    choose(played, Choice::play(0, 0));
    const Record record = played.record();

    std::vector<Record> others(4, record);
    ++others[0].version;
    ++others[1].seed;
    ++others[2].fingerprint;
    others[3].run = false;
    others[3].fingerprint = 0;
    for (std::size_t other = 0; other < others.size(); ++other)
    {
        CAPTURE(other);
        Run run(catalog, setup);
        const std::string before = run.state().describe();
        CHECK_FALSE(replay(run, others[other]));
        CHECK(run.choices().empty());
        CHECK(run.events().size() == 1);
        CHECK(run.state().describe() == before);
    }

    // nor in a run that has made a choice already
    Run used(catalog, setup);
    choose(used, Choice::path(BOSS_COLUMN));
    CHECK_FALSE(replay(used, record));
    CHECK(used.choices().size() == 1);

    // The right record in a fresh run replays
    Run fresh(catalog, setup);
    CHECK(replay(fresh, record));
    CHECK(fresh.hash() == played.hash());
}

TEST_CASE("replay() stops at the first choice the run refuses")
{
    const Catalog catalog = chapter16Catalog();
    const RunSetup setup = runSetupWith(lineMap());
    Record record;
    record.run = true;
    record.seed = RUN_SEED;
    record.choices = {Choice::path(BOSS_COLUMN), Choice::path(BOSS_COLUMN),
                      Choice::play(0, 0)};
    Run run(catalog, setup);
    CHECK_FALSE(replay(run, record));
    CHECK(run.choices() ==
          std::vector<Choice>{Choice::path(BOSS_COLUMN)});
    CHECK(run.state().phase == RunPhase::Fight);
}

TEST_CASE("A fight refuses a run's record")
{
    const Catalog catalog = starterCatalog();
    Record record;
    record.run = true;
    record.seed = FIRST_FIGHT_SEED;
    record.choices = {Choice::endTurn()};
    Fight fight(catalog, firstFight());
    CHECK_FALSE(replay(fight, record));
    CHECK(fight.choices().empty());

    record.run = false;
    CHECK(replay(fight, record));
}

TEST_CASE("hash() is the same for the same run, and tells runs apart")
{
    const Catalog catalog = chapter16Catalog();
    const RunSetup setup = runSetupWith(lineMap());
    Run run(catalog, setup);
    Run same(catalog, setup);
    CHECK(run.hash() == same.hash());
    choose(run, Choice::path(BOSS_COLUMN));
    CHECK(run.hash() != same.hash());
    choose(same, Choice::path(BOSS_COLUMN));
    CHECK(run.hash() == same.hash());

    // A choice in its fight changes it too
    choose(run, Choice::endTurn());
    CHECK(run.hash() != same.hash());
    choose(same, Choice::play(0, 0));
    CHECK(run.hash() != same.hash());

    // and so does another seed
    RunSetup other = setup;
    other.seed = RUN_SEED + 1;
    CHECK(Run(catalog, other).hash() != Run(catalog, setup).hash());
}
