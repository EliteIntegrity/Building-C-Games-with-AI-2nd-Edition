// The sounds tool: writes each of the game's sounds alone to a WAV file,
// so that someone can listen to them one by one without playing, and two
// minutes more: the cave's ambience, and a busy minute of a real run.
//
// Run it from the build's folder as
//
//     sounds
//     sounds <folder>
//
// The first writes into a folder named sounds beside the program, and the
// second into the folder given, making it if need be. Each sound alone is
// named after its place in the design's table and its label, such as
// 01_whoosh.wav, and plays as soundAlone makes it, in the middle, with its
// echo. ambience.wav is a minute under it all: the drone and the lamp's
// hiss, its oil running out over the minute, so that it sputters more and
// more, with drips mixed in every 1 to 4 seconds, as the design has them,
// since the rules don't report drips yet. busy_minute.wav is a minute of
// seed 7, lit and then skipped to 2:15 with two levels of Hot Wick, the
// caver walking in circles and taking the first card each time, heard
// just as the game hears it. The files are 16-bit stereo at 48,000
// samples a second. The tool prints each file it writes with its loudest
// sample, and ends with 1, saying why, if it can't write one.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "base/rng.h"
#include "flow/flow.h"
#include "sound/sound.h"

namespace {

// How many frames of sound a frame of the game at 60 a second takes.
constexpr int32_t kFrameOfSound = kSampleRate / 60;

// How long a frame of the game at 60 a second is, in nanoseconds.
constexpr int64_t kFrameNanoseconds = 1'000'000'000 / 60;

// How many seconds of a sound alone are written: long enough for each to
// end and its echo to die away, and ten seconds of the drone and hiss.
float secondsOf(SoundName name) {
    switch (name) {
    case SoundName::Rumble:
    case SoundName::Fall:
        return 4.0f;
    case SoundName::WinChord:
        return 4.5f;
    case SoundName::Drone:
    case SoundName::LampHiss:
        return 10.0f;
    default:
        return 2.5f;
    }
}

// Puts a whole number into a file's bytes, lowest byte first, as WAV files
// keep them.
void putNumber(std::ofstream& file, uint32_t value, int32_t bytes) {
    for (int32_t b = 0; b < bytes; ++b) {
        file.put(static_cast<char>((value >> (8 * b)) & 0xffu));
    }
}

// Writes samples, left and right taking turns, to a 16-bit stereo WAV
// file, prints its name and its loudest sample, and says whether it could.
bool writeWav(const std::filesystem::path& path,
              const std::vector<float>& samples) {
    std::ofstream file(path, std::ios::binary);
    if (!file) {
        std::fprintf(stderr, "Couldn't write %s\n", path.string().c_str());
        return false;
    }
    const auto bytes = static_cast<uint32_t>(samples.size() * 2);
    file.write("RIFF", 4);
    putNumber(file, 36 + bytes, 4);
    file.write("WAVEfmt ", 8);
    putNumber(file, 16, 4);
    putNumber(file, 1, 2);  // plain samples
    putNumber(file, kSpeakers, 2);
    putNumber(file, kSampleRate, 4);
    putNumber(file, kSampleRate * kSpeakers * 2, 4);
    putNumber(file, kSpeakers * 2, 2);
    putNumber(file, 16, 2);
    file.write("data", 4);
    putNumber(file, bytes, 4);
    float loudest = 0.0f;
    for (float sample : samples) {
        const float kept = std::clamp(sample, -1.0f, 1.0f);
        loudest = std::max(loudest, std::fabs(kept));
        const auto whole = static_cast<int16_t>(std::lround(kept * 32767.0f));
        putNumber(file, static_cast<uint16_t>(whole), 2);
    }
    if (!file) {
        std::fprintf(stderr, "Couldn't write %s\n", path.string().c_str());
        return false;
    }
    std::printf("%-22s loudest %.3f\n", path.filename().string().c_str(),
                loudest);
    return true;
}

// Adds one sound alone into a mix, placed left or right as the game
// places a sound, from -1 to 1, at a loudness, starting at a frame.
void mixIn(std::vector<float>& mix, const std::vector<float>& alone,
           size_t frame, float pan, float volume) {
    const float angle = (pan + 1.0f) * 3.14159265f * 0.25f;
    const float middle = std::cos(3.14159265f * 0.25f);
    const float left = std::cos(angle) / middle * volume;
    const float right = std::sin(angle) / middle * volume;
    for (size_t at = 0; at + 1 < alone.size(); at += 2) {
        const size_t to = 2 * frame + at;
        if (to + 1 >= mix.size()) {
            break;
        }
        mix[to] += alone[at] * left;
        mix[to + 1] += alone[at + 1] * right;
    }
}

// Returns a minute of the cave under it all: the drone and the lamp's
// hiss, its oil running out over the minute, with drips mixed in.
std::vector<float> ambience() {
    constexpr int32_t kFrames = 60 * 60;
    Sound sound;
    Hearing hearing;
    hearing.phase = Phase::Playing;
    hearing.health = 50.0f;
    hearing.maxHealth = 50.0f;
    std::vector<float> mix;
    std::vector<float> buffer(static_cast<size_t>(kSpeakers * kFrameOfSound));
    for (int32_t frame = 0; frame < kFrames; ++frame) {
        hearing.oil = 1.0f - static_cast<float>(frame) / kFrames;
        sound.hear(hearing);
        sound.render(buffer.data(), kFrameOfSound);
        mix.insert(mix.end(), buffer.begin(), buffer.end());
    }
    const std::vector<float> drip = soundAlone(SoundName::Drip, 1.5f);
    Rng rng(20, 3);
    for (float at = rng.range(1.0f, 4.0f); at < 59.0f;
         at += rng.range(1.0f, 4.0f)) {
        const float pan = rng.range(-1.0f, 1.0f);
        const float volume = rng.range(0.3f, 1.0f);
        const float start = at * static_cast<float>(kSampleRate);
        mixIn(mix, drip, static_cast<size_t>(start), pan, volume);
    }
    return mix;
}

// Returns the walk for a frame: round in a circle every eight seconds.
Steer circling(int32_t frame) {
    const double turn = frame * (2.0 * 3.14159265358979 / (8.0 * 60.0));
    return Steer{static_cast<int32_t>(std::lround(std::cos(turn) * 100.0)),
                 static_cast<int32_t>(std::lround(std::sin(turn) * 100.0))};
}

// Returns a busy minute of seed 7, lit and then skipped to 2:15 with two
// levels of Hot Wick, heard just as the game hears it.
std::vector<float> busyMinute() {
    constexpr int32_t kLighting = 90;  // a second and a half, to light up
    Flow flow(7, Device{});
    Sound sound;
    std::vector<float> mix;
    std::vector<float> buffer(static_cast<size_t>(kSpeakers * kFrameOfSound));
    flow.press(Command::Confirm);
    for (int32_t frame = 0; frame < 60 * 60; ++frame) {
        if (frame == kLighting) {
            // Once the run is played, the dev screen gives two levels of
            // Hot Wick and skips to 2:15, a notch before the first ring.
            flow.press(Command::Dev);
            flow.press(Command::Down);
            for (int32_t k = 0; k < static_cast<int32_t>(Upgrade::hot_wick);
                 ++k) {
                flow.press(Command::Right);
            }
            flow.press(Command::Confirm);
            flow.press(Command::Confirm);
            flow.press(Command::Down);
            flow.press(Command::Left);
            flow.press(Command::Confirm);
            flow.press(Command::Dev);
        }
        if (flow.choosing() && flow.cardsReady()) {
            flow.press(Command::Card1);
        }
        flow.advance(kFrameNanoseconds, circling(frame));
        sound.hear(hearingOf(flow));
        sound.render(buffer.data(), kFrameOfSound);
        mix.insert(mix.end(), buffer.begin(), buffer.end());
    }
    const int32_t seconds = flow.run().world().clock / kStepsPerSecond;
    std::printf("The busy minute ended at %d:%02d of the run, %s\n",
                static_cast<int>(seconds / 60),
                static_cast<int>(seconds % 60),
                flow.run().phase() == Phase::Playing ? "still playing"
                                                     : "the run over");
    return mix;
}

} // namespace

// Writes every sound alone, the ambience and the busy minute to WAV files.
int main(int argc, char** argv) {
    namespace fs = std::filesystem;
    fs::path folder = argc > 1 ? fs::path(argv[1])
                               : fs::absolute(argv[0]).parent_path() /
                                     "sounds";
    std::error_code error;
    fs::create_directories(folder, error);
    if (!fs::is_directory(folder)) {
        std::fprintf(stderr, "Couldn't make the folder %s\n",
                     folder.string().c_str());
        return 1;
    }
    std::printf("Writing the sounds to %s\n", folder.string().c_str());
    for (int32_t at = 0; at < kSoundNames; ++at) {
        const auto name = static_cast<SoundName>(at);
        char file[64];
        std::snprintf(file, sizeof file, "%02d_%s.wav", at + 1,
                      soundLabel(name));
        if (!writeWav(folder / file, soundAlone(name, secondsOf(name)))) {
            return 1;
        }
    }
    if (!writeWav(folder / "ambience.wav", ambience()) ||
        !writeWav(folder / "busy_minute.wav", busyMinute())) {
        return 1;
    }
    return 0;
}
