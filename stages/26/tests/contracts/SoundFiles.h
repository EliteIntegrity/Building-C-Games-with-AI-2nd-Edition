// What the tests read from a sound file's own headers, from Chapter 20,
// without decoding it.
#pragma once
#include <cstdint>   // std::int64_t, for a file's length in frames
#include <string>    // std::string, for paths and formats

// From Chapter 20: what the tests read from a sound file's own headers,
// without decoding it, as the delivery checks did: the format of a WAV
// file, from its fmt and data chunks, and of an Ogg Vorbis file, from its
// first page, which holds the Vorbis identification header, and its last,
// whose granule position is its length in frames.

// What a sound file's headers say: its format, "wav" or "ogg", or "" when
// it's neither, or can't be read; and how many channels, frames a second,
// bits a sample, for a WAV file of whole numbers, and frames it has
struct SoundFormat
{
    std::string format;
    int channels = 0;
    int rate = 0;
    int bits = 0;
    std::int64_t frames = 0;
};

// What the headers of the file at this path say, as SoundFormat says
SoundFormat readSoundFormat(const std::string& path);
