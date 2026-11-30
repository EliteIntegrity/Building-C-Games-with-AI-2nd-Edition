// What the tests read from a sound file's own headers, as SoundFiles.h
// gives it.
#include "SoundFiles.h"
#include <cstddef>    // std::size_t, for places in a file
#include <fstream>    // std::ifstream, to read a file
#include <iterator>   // std::istreambuf_iterator, to read all of it
#include <vector>     // std::vector, for a file's bytes

namespace
{

// A file's bytes, all of them, or none if it can't be read
using Bytes = std::vector<unsigned char>;

// Reads the whole of the file at this path
Bytes readBytes(const std::string& path)
{
    std::ifstream file(path, std::ios::binary);
    if (!file)
    {
        return {};
    }
    return Bytes(std::istreambuf_iterator<char>(file),
                 std::istreambuf_iterator<char>());
}

// The whole number stored at this place, in this many bytes, the lowest
// first, as WAV and Ogg files store them, or 0 past the end
std::int64_t number(const Bytes& bytes, std::size_t at, std::size_t count)
{
    if (at + count > bytes.size())
    {
        return 0;
    }
    std::uint64_t value = 0;
    for (std::size_t n = count; n > 0; --n)
    {
        value = (value << 8) | bytes[at + n - 1];
    }
    return static_cast<std::int64_t>(value);
}

// Whether the bytes at this place spell the text
bool spells(const Bytes& bytes, std::size_t at, const std::string& text)
{
    if (at + text.size() > bytes.size())
    {
        return false;
    }
    for (std::size_t n = 0; n < text.size(); ++n)
    {
        if (bytes[at + n] != static_cast<unsigned char>(text[n]))
        {
            return false;
        }
    }
    return true;
}

// What a WAV file of whole numbers, PCM, says in its fmt and data chunks
SoundFormat readWav(const Bytes& bytes)
{
    SoundFormat found;
    int blockAlign = 0;
    std::int64_t dataBytes = -1;
    std::size_t at = 12;
    while (at + 8 <= bytes.size())
    {
        const auto size = static_cast<std::size_t>(number(bytes, at + 4, 4));
        if (spells(bytes, at, "fmt ") && number(bytes, at + 8, 2) == 1)
        {
            found.channels = static_cast<int>(number(bytes, at + 10, 2));
            found.rate = static_cast<int>(number(bytes, at + 12, 4));
            blockAlign = static_cast<int>(number(bytes, at + 20, 2));
            found.bits = static_cast<int>(number(bytes, at + 22, 2));
        }
        else if (spells(bytes, at, "data"))
        {
            dataBytes = static_cast<std::int64_t>(size);
        }
        at += 8 + size + size % 2;
    }
    if (blockAlign > 0 && dataBytes >= 0)
    {
        found.format = "wav";
        found.frames = dataBytes / blockAlign;
    }
    return found;
}

// What an Ogg Vorbis file says in its first page and its last
SoundFormat readOgg(const Bytes& bytes)
{
    SoundFormat found;
    const auto segments = static_cast<std::size_t>(number(bytes, 26, 1));
    const std::size_t packet = 27 + segments;
    if (number(bytes, packet, 1) != 1 || !spells(bytes, packet + 1, "vorbis"))
    {
        return found;
    }
    found.channels = static_cast<int>(number(bytes, packet + 11, 1));
    found.rate = static_cast<int>(number(bytes, packet + 12, 4));

    // The last page, which ends the stream, says how many frames it has
    for (std::size_t at = bytes.size() >= 27 ? bytes.size() - 27 : 0;
         at > 0; --at)
    {
        if (spells(bytes, at, "OggS") && (bytes[at + 5] & 4) != 0)
        {
            found.format = "ogg";
            found.frames = number(bytes, at + 6, 8);
            break;
        }
    }
    return found;
}

}

SoundFormat readSoundFormat(const std::string& path)
{
    const Bytes bytes = readBytes(path);
    if (spells(bytes, 0, "RIFF") && spells(bytes, 8, "WAVE"))
    {
        return readWav(bytes);
    }
    if (spells(bytes, 0, "OggS"))
    {
        return readOgg(bytes);
    }
    return {};
}
