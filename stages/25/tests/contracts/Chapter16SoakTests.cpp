// Chapter 16's soak test, and the numbers of the run's choices and events.
// Runs of choices picked at random from those allowed, the dev screen's
// commands apart, all end, keep their numbers in range, add up and replay
// to their hashes. The run's choices and events come after the earlier
// ones, so those keep the numbers the golden records were made with
#include <cstddef>   // std::size_t, for places in lists
#include <cstdint>   // std::uint32_t, for seeds
#include <vector>    // std::vector, for choices
#include "doctest/doctest.h"
#include "Chapter16Helpers.h"

using namespace rules;

// Every choice a run might allow now, but the dev screen's commands: each
// kind, at every place it could be at among the columns, the hand and the
// enemies, the offer, the deck, the wares and the options
static std::vector<Choice> candidates(const Run& run)
{
    const RunState& state = run.state();
    const int deck = static_cast<int>(state.deck.size());
    std::vector<Choice> all = {Choice::skipCards(), Choice::rest(),
                               Choice::trim(), Choice::moveOn()};
    for (int column = 0; column < COLUMNS; ++column)
    {
        all.push_back(Choice::path(column));
    }
    if (run.fight() != nullptr)
    {
        const FightState& fight = run.fight()->state();
        all.push_back(Choice::endTurn());
        for (int card = 0; card < static_cast<int>(fight.hand.size()); ++card)
        {
            all.push_back(Choice::play(card, NO_TARGET));
            for (int enemy = 0; enemy < static_cast<int>(fight.enemies.size());
                 ++enemy)
            {
                all.push_back(Choice::play(card, enemy));
            }
        }
    }
    for (int place = 0; place < static_cast<int>(state.offer.size()); ++place)
    {
        all.push_back(Choice::takeCard(place));
    }
    for (int place = 0; place < 10; ++place)
    {
        all.push_back(Choice::buyCard(place));
        all.push_back(Choice::buyFind(place));
    }
    for (int card = NO_CARD; card < deck; ++card)
    {
        all.push_back(Choice::mend(card));
        all.push_back(Choice::leaveCard(card));
        for (int option = 0; option < 3; ++option)
        {
            all.push_back(Choice::option(option, card));
        }
    }
    return all;
}

// Checks that the run's numbers are in their ranges, and its fight's Light
static void checkRanges(const Run& run)
{
    const RunState& state = run.state();
    CHECK(state.health >= 0);
    CHECK(state.health <= state.maxHealth);
    CHECK(state.silver >= 0);
    CHECK(state.lamp >= 0);
    CHECK(state.lamp <= MAX_LIGHT);
    if (state.phase == RunPhase::Fight)
    {
        REQUIRE(run.fight() != nullptr);
        CHECK(run.fight()->state().light >= 0);
        CHECK(run.fight()->state().light <= MAX_LIGHT);
        CHECK_FALSE(run.fight()->state().over);
    }
}

TEST_CASE("The run's choices and events come last, so the others keep theirs")
{
    CHECK(static_cast<int>(ChoiceKind::SetHealth) == 3);
    CHECK(static_cast<int>(ChoiceKind::Path) == 4);
    CHECK(static_cast<int>(ChoiceKind::Option) == 14);
    CHECK(static_cast<int>(EventKind::HealthSet) == 25);
    CHECK(static_cast<int>(EventKind::RunStarted) == 26);
    CHECK(static_cast<int>(EventKind::RunLost) == 38);
    CHECK(static_cast<int>(Rarity::Rare) == 3);
    CHECK(static_cast<int>(Rarity::Mended) == 4);
}

TEST_CASE("Runs of choices at random all end, add up and replay to their hash")
{
    const Catalog catalog = chapter16Catalog();
    int won = 0;
    for (std::uint32_t seed = 1; seed <= 60; ++seed)
    {
        CAPTURE(seed);
        const RunSetup setup =
            newRun(catalog, RunTuning{}, starterDeck(), 50, seed, 99);
        REQUIRE(checkRunSetup(catalog, setup) == "");
        Run run(catalog, setup);
        Rng dice(seed);
        int made = 0;
        for (; made < 5000; ++made)
        {
            const RunPhase phase = run.state().phase;
            if (phase == RunPhase::Won || phase == RunPhase::Lost)
            {
                break;
            }
            std::vector<Choice> allowed;
            for (const Choice& choice : candidates(run))
            {
                if (run.canApply(choice))
                {
                    allowed.push_back(choice);
                }
            }
            REQUIRE_FALSE(allowed.empty());
            const int pick =
                dice.range(0, static_cast<int>(allowed.size()) - 1);
            REQUIRE(run.apply(allowed[static_cast<std::size_t>(pick)]));
            checkRanges(run);
        }
        REQUIRE(made < 5000);
        won += run.state().phase == RunPhase::Won ? 1 : 0;
        checkRunEventsAddUp(run, setup);

        Run again(catalog, setup);
        REQUIRE(replay(again, run.record()));
        CHECK(again.state().describe() == run.state().describe());
        CHECK(again.hash() == run.hash());
    }

    // The enemies here are weak, so most of them are won
    CHECK(won > 30);
}
