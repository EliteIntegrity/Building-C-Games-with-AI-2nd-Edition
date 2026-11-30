// Our own tests of rules::SavedFight, which the game saves each fight as and
// the runner replays: its text says how the fight began, its foe, its deck
// and its finds, before the record, so every save the game makes can be
// begun the same way and replayed to the same end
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
