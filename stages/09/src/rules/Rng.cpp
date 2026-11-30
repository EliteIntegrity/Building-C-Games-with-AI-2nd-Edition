#include "Rng.h"
#include <limits>    // std::numeric_limits, for the largest raw number

namespace rules
{

Rng::Rng(std::uint32_t seed) : engine_(seed)
{
}

std::uint32_t Rng::next()
{
    ++used_;
    return static_cast<std::uint32_t>(engine_());
}

int Rng::range(int low, int high)
{
    // How many different results there can be
    std::uint32_t span = static_cast<std::uint32_t>(high - low) + 1;

    // Raw numbers from limit up would make the first few results a little
    // more likely than the rest, so they're thrown away and drawn again
    std::uint32_t largest = std::numeric_limits<std::uint32_t>::max();
    std::uint32_t limit = largest - largest % span;
    std::uint32_t raw = next();
    while (raw >= limit)
    {
        raw = next();
    }
    return low + static_cast<int>(raw % span);
}

std::uint64_t Rng::used() const
{
    return used_;
}

std::uint32_t streamSeed(std::uint32_t runSeed, Stream stream)
{
    // Moves each stream far from the others, then mixes the bits, so that
    // nearby run seeds give unrelated streams. The mixing steps are the
    // end of the MurmurHash3 hash
    std::uint32_t number = static_cast<std::uint32_t>(stream) + 1;
    std::uint32_t x = runSeed + 0x9E3779B9u * number;
    x ^= x >> 16;
    x *= 0x85EBCA6Bu;
    x ^= x >> 13;
    x *= 0xC2B2AE35u;
    x ^= x >> 16;
    return x;
}

}
