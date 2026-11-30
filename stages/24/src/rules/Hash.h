// The hash: the FNV-1a hash of text, which proves that a replay reached
// the same end, and takes the data's fingerprint.
#pragma once
#include <cstdint>   // std::uint64_t, for the hash
#include <string>    // std::string, for the text being hashed

namespace rules
{

// The 64-bit FNV-1a hash of some text: a short number that changes if any
// character of the text does
inline std::uint64_t fnv1a(const std::string& text)
{
    std::uint64_t hash = 14695981039346656037ull;
    for (unsigned char c : text)
    {
        hash ^= c;
        hash *= 1099511628211ull;
    }
    return hash;
}

}
