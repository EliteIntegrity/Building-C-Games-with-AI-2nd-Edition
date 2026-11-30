// Chapter 26's tests: the bot, as docs/BOT.md says. It picks only the
// Choices it's given, the same View always gives it the same Choice, and
// over the same seeds it gets deeper into the cave than the simplest
// players: one who picks by chance, and one who always takes the first
// legal Choice
#include <algorithm> // std::find, for a Choice among the legal ones
#include <cstddef>   // std::size_t, for a place among the legal Choices
#include <cstdint>   // std::uint32_t, for the seeds
#include <vector>    // std::vector, for the legal Choices
#include "doctest/doctest.h"
#include "TestHelpers.h"
#include "bot/Bot.h"
#include "content/Load.h"
#include "rules/Rng.h"
#include "rules/Run.h"

using namespace rules;

// Ours says these in other words. The book's legalChoices(), in its
// rules/Legal.h, is our fronts' allowed(), which lists the same Choices,
// every one canApply() allows but the dev screen's, in an order of its
// own: in a fight, ending the turn first, where the book's lists it last,
// and between fights, what takes nothing or changes least first, where the
// book's goes by ChoiceKind. So the player who always takes the first legal
// Choice is ours, who ends every turn, as docs/BOT.md has it. The book's
// RunSetup{seed, data.tuning, std::nullopt, {}}, a run on its seed's own
// map, is our newRun(), with the data's tuning, its starting deck and
// health, which the book's tuning holds, and its fingerprint. Our View
// says the level the hero is on, where the book's says the place, in the
// map's list. And our run ends Won or Lost, as over() says, where the
// book's ends Over

namespace
{

// The most Choices a run is given, far more than any run takes
constexpr int MOST_CHOICES = 20000;

// How many seeds the players are set beside each other on, from 1
constexpr std::uint32_t SEEDS = 20;

// The players: the bot, one who picks by chance, and one who always takes
// the first legal Choice
enum class Player
{
    Bot,
    Chance,
    First,
};

// The run the game starts from this seed, on its seed's own map, with the
// data's tuning, its starting deck and health, and its fingerprint
RunSetup seedsRun(const content::Content& data, std::uint32_t seed)
{
    return newRun(data.catalog, data.tuning.run, data.tuning.startingDeck,
                  data.tuning.startingHealth, seed, data.fingerprint);
}

// The level the run is on: the deepest it reached, since a run only goes
// down, or 0 if it never left the top
int levelOf(const RunView& view)
{
    return view.level;
}

// The bot's Choice in the run as it stands, in its fight or between fights
Choice botChoice(const Run& run, const std::vector<Choice>& legal,
                 const Catalog& catalog)
{
    if (run.view().phase == RunPhase::Fight)
    {
        return bot::chooseInFight(run.fight()->view(), legal, catalog);
    }
    return bot::chooseInRun(run.view(), legal, catalog);
}

// Plays the run with this seed to its end, with each Choice picked from the
// legal ones by the player, and gives the level it ended on
int play(const content::Content& data, std::uint32_t seed, Player player)
{
    Run run(data.catalog, seedsRun(data, seed));
    Rng chance(seed);
    for (int made = 0; made < MOST_CHOICES && !over(run.state()); ++made)
    {
        const std::vector<Choice> legal = run.allowed();
        REQUIRE_FALSE(legal.empty());
        Choice choice = legal.front();
        if (player == Player::Bot)
        {
            choice = botChoice(run, legal, data.catalog);
        }
        else if (player == Player::Chance)
        {
            const int last = static_cast<int>(legal.size()) - 1;
            choice = legal[static_cast<std::size_t>(chance.range(0, last))];
        }
        REQUIRE(run.apply(choice));
    }
    REQUIRE(over(run.state()));
    return levelOf(run.view());
}

}

TEST_CASE("The bot picks only the Choices it's given, and the same View "
          "always gives it the same Choice")
{
    const content::Content data = content::loadFolder(DATA_DIR);
    REQUIRE(data.problems.empty());
    Run run(data.catalog, seedsRun(data, 7));
    for (int made = 0; made < 300 && !over(run.state()); ++made)
    {
        const std::vector<Choice> legal = run.allowed();
        REQUIRE_FALSE(legal.empty());
        const Choice choice = botChoice(run, legal, data.catalog);
        CHECK(std::find(legal.begin(), legal.end(), choice) != legal.end());
        CHECK(botChoice(run, legal, data.catalog) == choice);

        // Given only one Choice, it picks that one
        const std::vector<Choice> one = {legal.back()};
        CHECK(botChoice(run, one, data.catalog) == legal.back());
        REQUIRE(run.apply(choice));
    }
}

TEST_CASE("Over the same seeds, the bot gets deeper into the cave than a "
          "player who picks by chance, or one who always takes the first "
          "legal Choice")
{
    const content::Content data = content::loadFolder(DATA_DIR);
    REQUIRE(data.problems.empty());
    int bot = 0;
    int chance = 0;
    int first = 0;
    for (std::uint32_t seed = 1; seed <= SEEDS; ++seed)
    {
        bot += play(data, seed, Player::Bot);
        chance += play(data, seed, Player::Chance);
        first += play(data, seed, Player::First);
    }
    CHECK(bot > chance);
    CHECK(bot > first);
}
