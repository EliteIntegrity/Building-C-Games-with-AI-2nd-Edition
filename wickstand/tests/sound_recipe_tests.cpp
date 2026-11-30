// Tests of the sound's own: that the pick's whoosh is still the
// prototype's, to the bit where the math library is the one it was taken
// with, and to within a hair on any, that every sound plays, isn't silent
// and doesn't clip, that Hot Wick's sizzle is thinned out, that no more
// than three of one sound start together and no more than 48 play at once,
// that the heartbeat keeps time, that a busy stretch of play never clips,
// and that a paused run is heard as held.
#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

#include "base/angles.h"
#include "flow_scripts.h"
#include "rules/events.h"
#include "sound/desk.h"
#include "sound/recipes.h"
#include "sound/scape.h"
#include "sound/sound.h"
#include "sound/synth.h"

namespace {

// How many frames of sound a frame of the game at 60 a second takes.
constexpr int32_t kFrameOfSound = kSampleRate / 60;

// Returns the FNV-1a hash of a list of samples' bits, as the fingerprint
// of the prototype's whoosh was taken.
uint64_t fingerprintOf(const std::vector<float>& samples) {
    uint64_t hash = 1469598103934665603ull;
    for (float sample : samples) {
        uint32_t bits = 0;
        std::memcpy(&bits, &sample, sizeof bits);
        for (int32_t b = 0; b < 4; ++b) {
            hash ^= (bits >> (8 * b)) & 0xffu;
            hash *= 1099511628211ull;
        }
    }
    return hash;
}

// The fingerprint of the sines and powers Microsoft's math library gave when
// the prototype's whoosh was taken, as libraryPrint takes it.
constexpr uint64_t kPrototypesLibrary = 0x3a27654a6f98d3b7ull;

// Returns the fingerprint of the sines and powers this build's math library
// gives, of the kinds the whoosh takes: a cycle of sines, as its table
// holds, and powers across a grid, as its envelope and sweeps take them.
uint64_t libraryPrint() {
    std::vector<float> answers;
    for (int32_t i = 0; i <= 1024; ++i) {
        answers.push_back(
            std::sin(2.0f * kPi * static_cast<float>(i) / 1024.0f));
    }
    for (int32_t base = 1; base <= 64; ++base) {
        for (int32_t power = 0; power <= 64; ++power) {
            answers.push_back(std::pow(static_cast<float>(base) / 32.0f,
                                       static_cast<float>(power) / 16.0f));
        }
    }
    return fingerprintOf(answers);
}

// Says whether this build's math library gives the sines and powers that
// Microsoft's gave when the prototype's whoosh was taken, to the bit, so
// that its samples can be the prototype's to the bit too. Another library,
// as Node's build has, may differ in the last bit.
bool mathLikeThePrototypes() {
    return libraryPrint() == kPrototypesLibrary;
}

// Returns the whoosh's voice played dry, before it's placed left or right,
// at a pitch, from the noise the prototype's mixer began with.
std::vector<float> dryWhoosh(float pitch) {
    synth::Cue cue;
    cue.pitch = pitch;
    synth::Recipe recipe = synth::recipeFor(SoundName::Whoosh, cue);
    REQUIRE(recipe.count == 1);
    synth::Voice v = recipe.voices[0];
    v.seed = 0x1234567u;
    v.panL = 1.0f;
    v.panR = 1.0f;
    const auto size = static_cast<size_t>(v.len);
    std::vector<float> left(size, 0.0f);
    std::vector<float> right(size, 0.0f);
    std::vector<float> send(size, 0.0f);
    CHECK_FALSE(synth::mixVoice(v, left.data(), right.data(), send.data(),
                                v.len));
    return left;
}

// Returns how loud a stretch of sound is in each of its eighths, as the
// root of the mean of its samples' squares.
std::vector<float> loudnessByEighths(const std::vector<float>& samples) {
    std::vector<float> loudness;
    const size_t eighth = samples.size() / 8;
    for (size_t part = 0; part < 8; ++part) {
        double squares = 0.0;
        for (size_t i = part * eighth; i < (part + 1) * eighth; ++i) {
            squares += static_cast<double>(samples[i]) * samples[i];
        }
        loudness.push_back(static_cast<float>(
            std::sqrt(squares / static_cast<double>(eighth))));
    }
    return loudness;
}

// Returns how long a sound alone is heard for: long enough for it to end
// and its echo to die away, and two seconds of the drone and the hiss.
float secondsOf(SoundName name) {
    switch (name) {
    case SoundName::Rumble:
    case SoundName::Fall:
    case SoundName::WinChord:
        return 4.5f;
    case SoundName::Drone:
    case SoundName::LampHiss:
        return 2.0f;
    default:
        return 3.0f;
    }
}

// Returns the loudest sample in a list.
float peakOf(const std::vector<float>& samples, size_t from = 0) {
    float peak = 0.0f;
    for (size_t at = from; at < samples.size(); ++at) {
        peak = std::max(peak, std::fabs(samples[at]));
    }
    return peak;
}

// Returns an event of a kind, at a place.
Event eventOf(EventKind kind, Vec2 at = {}) {
    Event event;
    event.kind = kind;
    event.at = at;
    return event;
}

// Returns a hearing of play, with the caver at full health.
Hearing playing() {
    Hearing hearing;
    hearing.phase = Phase::Playing;
    hearing.health = 50.0f;
    hearing.maxHealth = 50.0f;
    return hearing;
}

// Hears a hearing and renders a frame of the game's sound after it.
void hearFrame(synth::Scape& scape, synth::Desk& desk,
               const Hearing& hearing, std::vector<float>& buffer) {
    scape.hear(hearing, desk);
    buffer.resize(static_cast<size_t>(kSpeakers * kFrameOfSound));
    desk.render(buffer.data(), kFrameOfSound);
}

// Returns Hot Wick's burns of a number of creatures over the two steps of
// a frame, as the rules report them.
std::vector<Event> burnsOf(int32_t creatures) {
    std::vector<Event> burns;
    for (int32_t step = 0; step < 2; ++step) {
        for (int32_t id = 1; id <= creatures; ++id) {
            Event burn = eventOf(EventKind::CreatureHurt,
                                 Vec2{id * 6.0f - 60.0f, 30.0f});
            burn.by = HurtBy::HotWick;
            burn.id = id;
            burn.amount = 5.0f / 120.0f;
            burns.push_back(burn);
        }
    }
    return burns;
}

} // namespace

TEST_CASE("The pick's whoosh is exactly the prototype's, where the math "
          "library is the one it was taken with" *
          doctest::skip(!mathLikeThePrototypes())) {
    // Taken from the prototype's audio.cpp, on the prototype branch at
    // d49a7af, by building its Voice, hiss and mixVoice as they are there,
    // and playing a Swing's voice dry from its mixer's first noise, 8,160
    // samples at each pitch. Release and Debug builds took the same, with
    // Microsoft's math library, whose sines and powers the sound takes.
    CHECK(fingerprintOf(dryWhoosh(1.0f)) == 0xbb83d6aa31eb8469ull);
    CHECK(fingerprintOf(dryWhoosh(0.92f)) == 0x6fc8ef4af176e965ull);
    CHECK(fingerprintOf(dryWhoosh(1.08f)) == 0xfaae68d348ed09e3ull);
    CHECK(dryWhoosh(1.0f).size() == 8160);
}

TEST_CASE("The pick's whoosh is the prototype's to within a hair, whatever "
          "the math library") {
    // How loud each eighth of the prototype's whoosh is at each pitch, as
    // a build whose samples match it to the bit makes them. Another
    // library's last bits move each by far less than a ten-thousandth of
    // itself.
    const float pitches[] = {1.0f, 0.92f, 1.08f};
    const std::vector<float> loudness[] = {
        {0.0314515196f, 0.0638208911f, 0.0472975709f, 0.0322145224f,
         0.0200853981f, 0.0119897872f, 0.0045358506f, 0.00114309823f},
        {0.0298344977f, 0.0603682511f, 0.0447790883f, 0.0307692401f,
         0.0194584448f, 0.0115515264f, 0.00441985065f, 0.00107606826f},
        {0.0330812037f, 0.0671800375f, 0.0497376435f, 0.0336023159f,
         0.0207256842f, 0.0123863174f, 0.00466136727f, 0.00120342872f},
    };
    CAPTURE(libraryPrint());
    for (size_t at = 0; at < 3; ++at) {
        CAPTURE(pitches[at]);
        const std::vector<float> whoosh = dryWhoosh(pitches[at]);
        CHECK(whoosh.size() == 8160);
        const std::vector<float> heard = loudnessByEighths(whoosh);
        REQUIRE(heard.size() == loudness[at].size());
        for (size_t part = 0; part < heard.size(); ++part) {
            CAPTURE(part);
            CHECK(heard[part] == doctest::Approx(loudness[at][part])
                                     .epsilon(1e-4)
                                     .scale(0.0));
        }
    }
}

TEST_CASE("Every sound plays, isn't silent and doesn't clip, and each "
          "started one dies away") {
    for (int32_t at = 0; at < kSoundNames; ++at) {
        const auto name = static_cast<SoundName>(at);
        CAPTURE(std::string(soundLabel(name)));
        const std::vector<float> alone = soundAlone(name, secondsOf(name));
        const float peak = peakOf(alone);
        CHECK(peak > 0.01f);
        // Under the limiter's ceiling, so the limiter never touched it.
        CHECK(peak < synth::kCeiling);
        if (name != SoundName::Drone && name != SoundName::LampHiss) {
            // Its last tenth of a second, echo and all, is all but silent.
            const size_t tail = alone.size() - kSampleRate / 5;
            CHECK(peakOf(alone, tail) < 0.002f);
        }
    }
}

TEST_CASE("Hot Wick's sizzle is thinned out, though it burns every step") {
    synth::Desk desk;
    synth::Scape scape;
    std::vector<float> buffer;
    Hearing hearing = playing();
    hearing.events = burnsOf(12);
    // Two seconds of a dozen creatures burning, 24 hurts a frame.
    for (int32_t frame = 0; frame < 120; ++frame) {
        hearFrame(scape, desk, hearing, buffer);
    }
    const double seconds = 120.0 / 60.0;
    const int64_t sizzles = scape.startedOf(SoundName::Sizzle);
    CHECK(sizzles <= seconds / synth::kSizzleApart + 1.0);
    CHECK(sizzles >= seconds / (synth::kSizzleApart * 1.5) - 1.0);
}

TEST_CASE("No more than three of one sound start together, and no more "
          "than 48 sounds play at once") {
    synth::Desk desk;
    synth::Scape scape;
    std::vector<float> buffer;
    Hearing hearing = playing();
    for (int32_t k = 0; k < 20; ++k) {
        Event kill = eventOf(EventKind::CreatureKilled, Vec2{k * 9.0f, 0});
        hearing.events.push_back(kill);
    }
    hearFrame(scape, desk, hearing, buffer);
    CHECK(scape.startedOf(SoundName::Squelch) == 3);

    // Every kind of thing at once, frame after frame, far more than play
    // ever brings.
    const EventKind kinds[] = {
        EventKind::Swing, EventKind::CreatureKilled, EventKind::CaverHurt,
        EventKind::BatTell, EventKind::BatShriek, EventKind::SparkGathered,
        EventKind::Ring, EventKind::LevelUp, EventKind::OilTaken};
    hearing.events.clear();
    for (EventKind kind : kinds) {
        for (int32_t k = 0; k < 4; ++k) {
            Event event = eventOf(kind, Vec2{k * 50.0f - 100.0f, 0.0f});
            event.count = 3;
            hearing.events.push_back(event);
        }
    }
    for (int32_t frame = 0; frame < 30; ++frame) {
        hearFrame(scape, desk, hearing, buffer);
        CHECK(desk.sounds() <= synth::kMostSounds);
    }
    CHECK(desk.started() > synth::kMostSounds);
}

TEST_CASE("The heart beats below 30% health, faster as it drops, and not "
          "while the run is held") {
    // Returns how many beats three seconds at a share of health bring.
    const auto beats = [](float share, bool held) {
        synth::Desk desk;
        synth::Scape scape;
        std::vector<float> buffer;
        Hearing hearing = playing();
        hearing.health = hearing.maxHealth * share;
        hearing.held = held;
        for (int32_t frame = 0; frame < 180; ++frame) {
            hearFrame(scape, desk, hearing, buffer);
        }
        return scape.startedOf(SoundName::Heartbeat);
    };
    CHECK(beats(0.5f, false) == 0);
    CHECK(beats(0.29f, false) == 4);   // every 0.9 seconds
    CHECK(beats(0.05f, false) == 5);   // every 0.61 seconds
    CHECK(beats(0.05f, true) == 0);
}

TEST_CASE("A busy stretch of play never clips, and the limiter seldom has "
          "to hold it down") {
    synth::Desk desk;
    synth::Scape scape;
    std::vector<float> buffer;
    Hearing hearing = playing();
    hearing.health = 12.0f;
    std::vector<float> made;
    // Five seconds busier than any in play: a ring, a swing that hits
    // four every third of a second, three kills and three sparks a frame,
    // a dozen creatures burning, a bat's tell, a bite, a level, and the
    // heart beating.
    for (int32_t frame = 0; frame < 300; ++frame) {
        hearing.events = burnsOf(12);
        const Vec2 spot{static_cast<float>(frame % 7) * 30.0f - 90.0f, 0};
        if (frame == 0) {
            hearing.events.push_back(eventOf(EventKind::Ring));
        }
        if (frame % 20 == 0) {
            Event swing = eventOf(EventKind::Swing);
            swing.count = 4;
            hearing.events.push_back(swing);
        }
        for (int32_t k = 0; k < 3; ++k) {
            hearing.events.push_back(eventOf(EventKind::CreatureKilled, spot));
            hearing.events.push_back(eventOf(EventKind::SparkGathered));
        }
        if (frame % 45 == 0) {
            hearing.events.push_back(eventOf(EventKind::BatTell, spot));
        }
        if (frame % 50 == 25) {
            hearing.events.push_back(eventOf(EventKind::CaverHurt));
        }
        if (frame % 120 == 60) {
            hearing.events.push_back(eventOf(EventKind::LevelUp));
        }
        hearFrame(scape, desk, hearing, buffer);
        made.insert(made.end(), buffer.begin(), buffer.end());
    }
    CHECK(peakOf(made) <= synth::kCeiling);
    CHECK(desk.loudest() < 1.2f);
    CHECK(desk.leastLimit() > 0.8f);
    MESSAGE("loudest before the limiter " << desk.loudest()
            << ", least limit " << desk.leastLimit());
}

TEST_CASE("A paused run is heard as held, so its heart stops beating until "
          "it goes on") {
    Flow flow(9, true);
    flow.press(Command::Confirm);
    flow.advance(kFrame, Steer{});
    CHECK_FALSE(hearingOf(flow).held);
    flow.press(Command::Pause);
    flow.advance(kFrame, Steer{});
    Hearing paused = hearingOf(flow);
    CHECK(paused.held);
    CHECK(paused.moments == std::vector<Moment>{Moment::Paused});

    // Even with the caver's health low, no beat comes while it's paused.
    synth::Desk desk;
    synth::Scape scape;
    std::vector<float> buffer;
    paused.phase = Phase::Playing;
    paused.health = paused.maxHealth * 0.05f;
    for (int32_t frame = 0; frame < 180; ++frame) {
        hearFrame(scape, desk, paused, buffer);
        paused.moments.clear();
    }
    CHECK(scape.startedOf(SoundName::Heartbeat) == 0);

    flow.press(Command::Pause);
    flow.advance(kFrame, Steer{});
    CHECK_FALSE(hearingOf(flow).held);
}
