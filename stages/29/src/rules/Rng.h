// Our own random numbers, which come out the same on every computer and in
// every browser, and the run's streams of them.
#pragma once
#include <cstdint>   // std::uint32_t and std::uint64_t, for seeds and counts
#include <random>    // std::mt19937, the generator the standard fixes
#include <utility>   // std::swap, for shuffle()
#include <vector>    // std::vector, for shuffle()

namespace rules
{

// Random numbers that come out the same on every computer and in every
// browser. The C++ standard fixes std::mt19937's output exactly, but not
// std::uniform_int_distribution's or std::shuffle's, so this class does
// those jobs itself
class Rng
{
public:
    explicit Rng(std::uint32_t seed);

    // A raw 32-bit number, for seeding something else
    std::uint32_t next();

    // A whole number from low to high, including both. High must not be
    // less than low
    int range(int low, int high);

    // A place in a list of weights, each place as likely as its weight
    // says: with the weights 2 and 1, place 0 comes up twice as often as
    // place 1. There must be at least one weight, and each must be at
    // least 1
    int pick(const std::vector<int>& weights);

    // Puts the items in a random order. Each one, from the last to the
    // second, swaps places with one at or before it
    template <typename T>
    void shuffle(std::vector<T>& items)
    {
        for (int i = static_cast<int>(items.size()) - 1; i > 0; --i)
        {
            std::swap(items[i], items[range(0, i)]);
        }
    }

    // How many raw numbers this Rng has given out, so describe() can show
    // where two computers used their numbers differently
    std::uint64_t used() const;

private:
    std::mt19937 engine_;
    std::uint64_t used_ = 0;
};

// The streams a run draws its random numbers from. Each has its own seed,
// so using more numbers from one never changes another
enum class Stream
{
    Map,
    Rewards,
    Shuffles,
    Fights,        // random targets, and enemies' chances
    Discoveries,
};

// Makes a stream's seed from the run's seed
std::uint32_t streamSeed(std::uint32_t runSeed, Stream stream);

}
