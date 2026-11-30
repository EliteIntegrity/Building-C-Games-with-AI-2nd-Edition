// Chapter 14's tests of the dev screen's commands in records and replays:
// each is a line of its own, which reads back, and a fight they changed
// replays to the same end and hash, so a bug found with them comes with its
// replay. The golden records, which have none, keep their hashes, as
// Chapter07RecordTests.cpp and the runner check say
#include <optional>  // std::optional, for text that may not be a record
#include <string>    // std::string, for records as text
#include <vector>    // std::vector, for choices
#include "doctest/doctest.h"
#include "Chapter14Helpers.h"

using namespace rules;

// The first two lines of a record of this version of the rules, with the
// seed 1
static std::string recordHead()
{
    return "version " + std::to_string(RULES_VERSION) + "\nseed 1\n";
}

TEST_CASE("toText() writes each dev command as a line of its own")
{
    Record record;
    record.seed = 42;
    record.choices = {Choice::giveCard("heavy_hammer"),
                      Choice::setHealth(20, NO_TARGET),
                      Choice::setHealth(5, 0), Choice::play(5, 0),
                      Choice::endTurn()};
    CHECK(record.toText() ==
          "version " + std::to_string(RULES_VERSION) + "\nseed 42\n" +
              "give heavy_hammer\nhealth 20\nhealth 5 0\nplay 5 0\nend\n");
}

TEST_CASE("fromText() reads the dev commands back, with either line end")
{
    // Among the other choices, and with healths a fight would refuse, which
    // a record still holds as they were made
    Record record;
    record.seed = 7;
    record.choices = {Choice::giveCard("trim_the_wick"),
                      Choice::play(0, NO_TARGET),
                      Choice::setHealth(1, NO_TARGET),
                      Choice::setHealth(30, 2),
                      Choice::endTurn(),
                      Choice::setHealth(-5, NO_TARGET),
                      Choice::setHealth(0, 4),
                      Choice::giveCard("brace")};
    const std::optional<Record> back = Record::fromText(record.toText());
    REQUIRE(back.has_value());
    CHECK(*back == record);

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
}

TEST_CASE("fromText() refuses a dev command's line that isn't one")
{
    const std::vector<std::string> wrong = {
        "give\n",               // no card
        "give brace 2\n",       // more than one word after it
        "Give brace\n",
        "health\n",             // no health
        "health twenty\n",
        "health 2.5\n",
        "health 20 one\n",
        "health 20 1 2\n",
        "sethealth 20\n"};
    for (const std::string& line : wrong)
    {
        CAPTURE(line);
        CHECK_FALSE(Record::fromText(recordHead() + line).has_value());
    }
}

TEST_CASE("A fight the dev commands changed replays to the same end and hash")
{
    // The first fight, with a Heavy Hammer given and played, the hero's
    // health set to 30, and the Crawler's to 3, then played to its end
    const Catalog catalog = starterCatalog();
    const FightSetup setup = firstFight();
    Fight fight(catalog, setup);
    const std::vector<Choice> made = {
        Choice::giveCard("heavy_hammer"), Choice::setHealth(30, NO_TARGET),
        Choice::play(5, 0), Choice::endTurn(), Choice::setHealth(3, 0)};
    for (const Choice& choice : made)
    {
        REQUIRE(fight.apply(choice));
    }
    CHECK(fight.state().enemies[0].health == 3);
    playSimply(fight);
    REQUIRE(fight.state().over);
    CHECK(fight.state().won);
    checkEventsAddUp(fight, setup);

    // The commands are in its record, just as they were made
    const Record record = recordOf(fight);
    REQUIRE(record.choices.size() > made.size());
    CHECK(std::vector<Choice>(record.choices.begin(),
                              record.choices.begin() + 5) == made);

    Fight again(catalog, setup);
    CHECK(replay(again, record));
    CHECK(again.choices() == record.choices);
    CHECK(again.state().describe() == fight.state().describe());
    CHECK(again.events().size() == fight.events().size());
    CHECK(again.hash() == fight.hash());

    // and from its text, as a saved fight or a bug report would be
    const std::optional<Record> saved = Record::fromText(record.toText());
    REQUIRE(saved.has_value());
    CHECK(*saved == record);
    Fight loaded(catalog, setup);
    CHECK(replay(loaded, *saved));
    CHECK(loaded.hash() == fight.hash());
}

TEST_CASE("replay() stops at a dev command the fight refuses")
{
    const Catalog catalog = starterCatalog();
    Record record;
    record.seed = FIRST_FIGHT_SEED;
    record.choices = {Choice::endTurn(), Choice::giveCard("no_such_card"),
                      Choice::endTurn()};
    Fight fight(catalog, firstFight());
    CHECK_FALSE(replay(fight, record));
    CHECK(fight.choices() == std::vector<Choice>{Choice::endTurn()});
    CHECK(fight.state().turn == 2);

    record.choices = {Choice::setHealth(51, NO_TARGET), Choice::endTurn()};
    Fight other(catalog, firstFight());
    CHECK_FALSE(replay(other, record));
    CHECK(other.choices().empty());
}

TEST_CASE("A dev command is in the fight's hash, even one that changes nothing")
{
    // Setting the hero's health to the 50 it has leaves the state as it was,
    // but not the events or the choices, so not the hash
    const Catalog catalog = starterCatalog();
    Fight plain(catalog, firstFight());
    Fight set(catalog, firstFight());
    REQUIRE(set.apply(Choice::setHealth(50, NO_TARGET)));
    CHECK(set.state().describe() == plain.state().describe());
    CHECK(set.choices() != plain.choices());
    CHECK(set.hash() != plain.hash());

    // The same commands make the same fight, and the same hash
    Fight same(catalog, firstFight());
    REQUIRE(same.apply(Choice::setHealth(50, NO_TARGET)));
    CHECK(same.hash() == set.hash());
}
