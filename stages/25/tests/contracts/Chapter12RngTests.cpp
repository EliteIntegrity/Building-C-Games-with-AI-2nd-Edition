// Chapter 12's tests of Rng::pick(), the book's own, which picks a place in
// a list of weights. These are the exact places it gives from a seed, which
// every reader's copy must give, so that every reader's enemies choose the
// same moves from the same seed, on every computer
#include <cstddef>   // std::size_t, for counting places
#include <cstdint>   // std::uint32_t, for seeds
#include <vector>    // std::vector, for weights, places and counts
#include "doctest/doctest.h"
#include "rules/Rng.h"
#include "Chapter12Helpers.h"

using namespace rules;
using Places = std::vector<int>;

// How often each place comes up in this many picks with these weights, from
// a new Rng with this seed
static std::vector<int> countsFrom(std::uint32_t seed,
                                   const std::vector<int>& weights, int picks)
{
    std::vector<int> counts(weights.size(), 0);
    Rng rng(seed);
    for (int made = 0; made < picks; ++made)
    {
        counts.at(static_cast<std::size_t>(rng.pick(weights))) += 1;
    }
    return counts;
}

TEST_CASE("pick() gives these places from seed 42, on every computer")
{
    CHECK(picksFrom(42, {2, 1}, 12) ==
          Places{0, 1, 0, 0, 0, 1, 0, 1, 0, 1, 0, 0});
    CHECK(picksFrom(42, {1, 1, 1}, 12) ==
          Places{0, 2, 1, 1, 0, 2, 1, 2, 1, 2, 1, 1});
    CHECK(picksFrom(42, {1, 2, 3, 4}, 12) ==
          Places{1, 3, 3, 2, 3, 2, 0, 2, 0, 2, 3, 2});

    // Each pick draws one raw number, as range() does
    Rng rng(42);
    for (int made = 0; made < 12; ++made)
    {
        rng.pick({2, 1});
    }
    CHECK(rng.used() == 12);
}

TEST_CASE("A fight's chances give these places, from its Fights stream")
{
    // From the first fight's seed, 7, and from 0, the made-up fights' seed,
    // and 42, with the Tunnel Worm's weights, 2 and 1
    CHECK(picksFrom(streamSeed(7, Stream::Fights), {2, 1}, 12) ==
          Places{0, 0, 0, 1, 0, 0, 1, 1, 0, 0, 1, 1});
    CHECK(picksFrom(streamSeed(0, Stream::Fights), {2, 1}, 12) ==
          Places{0, 0, 1, 0, 0, 0, 1, 1, 1, 0, 1, 1});
    CHECK(picksFrom(streamSeed(42, Stream::Fights), {2, 1}, 12) ==
          Places{1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1});

    // With the Gambler's, 2, 1 and 1, and the Brooder's Tantrum's, 1 and 1
    CHECK(picksFrom(streamSeed(0, Stream::Fights), {2, 1, 1}, 8) ==
          Places{1, 0, 1, 2, 0, 1, 2, 1});
    CHECK(picksFrom(streamSeed(7, Stream::Fights), {2, 1, 1}, 8) ==
          Places{0, 1, 0, 0, 0, 1, 1, 0});
    CHECK(picksFrom(streamSeed(0, Stream::Fights), {1, 1}, 4) ==
          Places{0, 1, 0, 1});
}

TEST_CASE("pick() is range() over the weights' total, counted from the first")
{
    // A pick draws a number below the weights' total, as range() would from
    // the same seed, and gives the place whose share that number is in,
    // counting the shares from the first place
    Rng picking(42);
    Rng ranging(42);
    const std::vector<int> weights = {1, 2, 3, 4};
    for (int made = 0; made < 50; ++made)
    {
        CAPTURE(made);
        const int roll = ranging.range(0, 9);
        const int place = roll < 1 ? 0 : roll < 3 ? 1 : roll < 6 ? 2 : 3;
        CHECK(picking.pick(weights) == place);
    }
    CHECK(picking.used() == ranging.used());
}

TEST_CASE("One weight always gives place 0, and still draws a number")
{
    // So the pick after two of them is the third that seed 42 gives
    Rng rng(42);
    CHECK(rng.pick({5}) == 0);
    CHECK(rng.pick({1}) == 0);
    CHECK(rng.used() == 2);
    CHECK(rng.pick({2, 1}) == picksFrom(42, {2, 1}, 3)[2]);
}

TEST_CASE("Each place comes up as often as its weight says, from a seed")
{
    // Seed 42's exact counts, near two thirds and one third, and near a
    // tenth, two, three and four
    CHECK(countsFrom(42, {2, 1}, 3000) == std::vector<int>{2046, 954});
    CHECK(countsFrom(42, {1, 2, 3, 4}, 10000) ==
          std::vector<int>{1053, 1881, 2973, 4093});
}
