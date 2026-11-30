// Our own tests of rules::SavedFight, which the game saves each fight as and
// the runner replays: its text says how the fight began, its foe, its deck
// and its finds, before the record, so every save the game makes can be
// begun the same way and replayed to the same end. From Part 5's review,
// its record says which data it was played with, as a run's does
#include <cstddef>   // std::size_t, for the choices a replay made
#include <cstdint>   // std::uint64_t, for the data's fingerprints and hashes
#include <cstdio>    // std::snprintf, for a hash as its file keeps it
#include <optional>  // std::optional, for text that may not be a save
#include <string>    // std::string, for saves as text
#include <vector>    // std::vector, for texts and starts
#include "content/Load.h"
#include "doctest/doctest.h"
#include "rules/SavedFight.h"
#include "rules/StarterFight.h"
#include "../contracts/TestHelpers.h"

using namespace rules;

// A save of a fight against the Drip Bats, with one of every card and the
// Glowstone, from seed 42, with three choices
static SavedFight batsSave()
{
    SavedFight saved;
    saved.start = FightStart{Foe::DripBats, Deck::EveryCard, {"glowstone"}};
    saved.record.seed = 42;
    saved.record.choices = {Choice::play(0, 1), Choice::play(2, NO_TARGET),
                            Choice::endTurn()};
    return saved;
}

// The version line every record of these rules starts with
static std::string versionLine()
{
    return "version " + std::to_string(RULES_VERSION) + "\n";
}

TEST_CASE("A save's text says how its fight began, then holds its record")
{
    CHECK(batsSave().toText() ==
          "foe bats\ndeck every_card\nfinds glowstone\n" + versionLine() +
              "seed 42\nplay 0 1\nplay 2\nend\n");

    // No finds is a finds line with none on it, and more are all on it
    SavedFight none = batsSave();
    none.start = FightStart{Foe::PaleCrawler, Deck::Starting, {}};
    none.record.choices.clear();
    CHECK(none.toText() == "foe crawler\ndeck starting\nfinds\n" +
                               versionLine() + "seed 42\n");
    none.start->finds = {"old_helmet", "spare_wick"};
    CHECK(none.toText() ==
          "foe crawler\ndeck starting\nfinds old_helmet spare_wick\n" +
              versionLine() + "seed 42\n");

    // With no start, it's the record's text alone
    SavedFight bare = batsSave();
    bare.start.reset();
    CHECK(bare.toText() == bare.record.toText());
}

TEST_CASE("fromText() reads back what toText() writes, or a record alone")
{
    const SavedFight saved = batsSave();
    CHECK(SavedFight::fromText(saved.toText()) == saved);

    // With Windows' line ends, blank lines, and no line end at the end
    std::string windows;
    for (const char letter : saved.toText())
    {
        if (letter == '\n')
        {
            windows += '\r';
        }
        windows += letter;
    }
    CHECK(SavedFight::fromText(windows) == saved);
    CHECK(SavedFight::fromText("\nfoe bats\n\ndeck every_card\nfinds "
                               "glowstone\n" +
                               saved.record.toText()) == saved);
    const std::string unended = saved.toText();
    CHECK(SavedFight::fromText(unended.substr(0, unended.size() - 1)) ==
          saved);

    // A record's text alone is a save that doesn't say how it began, as the
    // golden record is
    const std::optional<SavedFight> bare =
        SavedFight::fromText(saved.record.toText());
    REQUIRE(bare.has_value());
    CHECK_FALSE(bare->start.has_value());
    CHECK(bare->record == saved.record);
}

TEST_CASE("fromText() refuses text that isn't a save")
{
    const std::string record = batsSave().record.toText();
    const std::vector<std::string> wrong = {
        "",
        "foe bats\n",
        "foe crawler\ndeck starting\nfinds",
        "foe dragons\ndeck starting\nfinds\n" + record,
        "foe bats\ndeck all\nfinds\n" + record,
        "foe bats\nfinds\ndeck starting\n" + record,
        "foe bats\ndeck starting\n" + record,
        "foe bats crawler\ndeck starting\nfinds\n" + record,
        "deck starting\nfoe bats\nfinds\n" + record,
        "foe bats\ndeck starting\nfinds\nfinds\n" + record,
        "foe bats\ndeck starting\nfinds\nseed 42\n",
        "foe bats\ndeck starting\nfinds\n" + versionLine() + "seed 42\njump\n"};
    for (const std::string& text : wrong)
    {
        CAPTURE(text);
        CHECK_FALSE(SavedFight::fromText(text).has_value());
    }
}

TEST_CASE("Every fight the game can start, saved, replays to its own hash")
{
    // Each foe and each deck, with a find and without, from one seed, played
    // the simplest way and saved as the game saves it. Read back, the save
    // begins the same fight, which its record replays to the same end
    const content::Content& data = realData();
    REQUIRE(data.problems.empty());
    const std::vector<std::vector<std::string>> findSets = {
        {}, {"old_helmet"}, {"lucky_carabiner"}};
    for (const Foe foe : FOES)
    {
        for (const Deck deck : DECKS)
        {
            for (const std::vector<std::string>& finds : findSets)
            {
                const FightStart start{foe, deck, finds};
                const std::string foeIs = foeName(foe);
                const std::string deckIs = deckName(deck);
                const std::string findsAre =
                    finds.empty() ? "none" : finds[0];
                CAPTURE(foeIs);
                CAPTURE(deckIs);
                CAPTURE(findsAre);
                const FightSetup setup = starterFight(
                    start, data.catalog, data.tuning.startingDeck,
                    data.tuning.startingHealth, 31337);
                REQUIRE(checkSetup(data.catalog, setup).empty());
                Fight fight(data.catalog, setup);
                playSimply(fight);
                REQUIRE(fight.state().over);

                const SavedFight saved{start, recordOf(fight)};
                const std::optional<SavedFight> read =
                    SavedFight::fromText(saved.toText());
                REQUIRE(read.has_value());
                REQUIRE(read->start.has_value());
                Fight again(data.catalog,
                            starterFight(*read->start, data.catalog,
                                         data.tuning.startingDeck,
                                         data.tuning.startingHealth,
                                         read->record.seed));
                CHECK(replay(again, read->record));
                CHECK(again.state().over);
                CHECK(again.hash() == fight.hash());
            }
        }
    }
}

// From Part 5's review: the hash as a .hash file keeps it, 16 hexadecimal
// digits in lower case
static std::string hexOf(std::uint64_t hash)
{
    char text[17] = {};
    std::snprintf(text, sizeof text, "%016llx",
                  static_cast<unsigned long long>(hash));
    return text;
}

// From Part 5's review: the saved fight in a file in tests/records, read
static SavedFight savedIn(const std::string& name)
{
    const std::optional<SavedFight> saved = SavedFight::fromText(
        readText(std::string(RECORDS_DIR) + "/" + name));
    REQUIRE_MESSAGE(saved.has_value(), name, " isn't a saved fight");
    return *saved;
}

namespace
{

// From Part 5's review: how a save's fight went, replayed with some data
struct Replayed
{
    bool allowed = false;    // whether it allowed every choice
    bool over = false;       // whether it was over at the end
    std::size_t made = 0;    // how many choices it made
    std::uint64_t hash = 0;  // its hash at the end
};

}

// From Part 5's review: the fight a save begins, with this data, and its
// record's choices made in it as far as they're allowed
static Replayed replayedWith(const content::Content& data,
                             const SavedFight& saved)
{
    const FightStart start = saved.start.value_or(FightStart{});
    const FightSetup setup =
        starterFight(start, data.catalog, data.tuning.startingDeck,
                     data.tuning.startingHealth, saved.record.seed);
    REQUIRE(checkSetup(data.catalog, setup).empty());
    Fight fight(data.catalog, setup);
    Replayed replayed;
    replayed.allowed = replay(fight, saved.record);
    replayed.over = fight.view().over;
    replayed.made = fight.choices().size();
    replayed.hash = fight.hash();
    return replayed;
}

TEST_CASE("A fight's record says which data it was played with")
{
    // From Part 5's review, a fight's record holds the data's fingerprint,
    // as a run's does, after its version, and a save keeps it in its record
    SavedFight saved = batsSave();
    saved.record.fingerprint = 0x0123456789abcdefull;
    CHECK(saved.record.toText() ==
          versionLine() + "data 0123456789abcdef\nseed 42\nplay 0 1\n"
                          "play 2\nend\n");
    CHECK(saved.toText() == "foe bats\ndeck every_card\nfinds glowstone\n" +
                                saved.record.toText());
    CHECK(SavedFight::fromText(saved.toText()) == saved);
    const std::optional<Record> back = Record::fromText(saved.record.toText());
    REQUIRE(back.has_value());
    CHECK_FALSE(back->run);
    CHECK(*back == saved.record);

    // One made before then has no data line, and so says nothing of its
    // data, which a fingerprint of 0 means
    const std::optional<Record> older =
        Record::fromText(versionLine() + "seed 42\nplay 0 1\n");
    REQUIRE(older.has_value());
    CHECK(older->fingerprint == 0);
}

TEST_CASE("Every golden fight record says it was played with the data")
{
    // So a retune of the data makes each say so, as run-22.txt does
    const content::Content& data = realData();
    REQUIRE(data.problems.empty());
    for (const char* name :
         {"first_fight.txt", "bats-1.txt", "worm-1.txt", "mother-10.txt"})
    {
        CAPTURE(name);
        const SavedFight saved = savedIn(name);
        CHECK_FALSE(saved.record.run);
        CHECK(saved.record.fingerprint == data.fingerprint);
    }
}

TEST_CASE("A practice fight from before a retune replays with its own data")
{
    // tests/records/old keeps a practice fight saved with the data as it
    // was before Round 3's changes, which gave Double Jack 7 damage twice
    // where it had 6, with that data beside it. Its record says which data
    // it was played with
    const std::string old = std::string(RECORDS_DIR) + "/old/";
    const SavedFight saved = savedIn("old/crawler-3-before-round-3.txt");
    const content::Content before =
        content::loadFolder(old + "data-before-round-3");
    REQUIRE(before.problems.empty());
    const content::Content& now = realData();
    CHECK(saved.record.fingerprint == before.fingerprint);
    CHECK(saved.record.fingerprint != now.fingerprint);

    // With its own data, its choices replay to the end, and to its hash
    const Replayed then = replayedWith(before, saved);
    CHECK(then.allowed);
    CHECK(then.over);
    CHECK(hexOf(then.hash) ==
          readText(old + "crawler-3-before-round-3.hash").substr(0, 16));

    // With the data as it is, Double Jack kills the Crawler a choice early,
    // so the same choices make another fight, which refuses the next one.
    // That's why the runner refuses to replay it, saying so
    const Replayed retuned = replayedWith(now, saved);
    CHECK_FALSE(retuned.allowed);
    CHECK(retuned.made == 3);
}
