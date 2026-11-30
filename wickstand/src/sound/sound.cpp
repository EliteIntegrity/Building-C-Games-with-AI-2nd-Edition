// The sound's front: its names, what it hears of the flow, and the sound
// itself, which hands each hearing to the soundscape and each request for
// samples to the mixing desk, in sound/scape.h and sound/desk.h.
#include "sound/sound.h"

#include <algorithm>
#include <array>

#include "rules/world.h"
#include "sound/desk.h"
#include "sound/recipes.h"
#include "sound/scape.h"

namespace {

// Each sound's name for a file of it, in the order of SoundName.
constexpr std::array<const char*, kSoundNames> kLabels = {
    "whoosh",      "thud",       "squelch",   "squeak",
    "shriek",      "mate_shriek", "chime",    "chord",
    "tick",        "notes",      "thump",     "heal",
    "sizzle",      "rumble",     "strike",    "whoomp",
    "heartbeat",   "fall",       "win_chord", "pause_blip",
    "resume_blip", "drip",       "drone",     "lamp_hiss",
};

// Every name has its label, and the last name is the count's.
static_assert(static_cast<int32_t>(SoundName::LampHiss) + 1 == kSoundNames);

} // namespace

// Returns a sound's name for a file of it.
const char* soundLabel(SoundName name) {
    const auto at = static_cast<size_t>(name);
    return at < kLabels.size() ? kLabels[at] : "";
}

// Returns what the sound hears of the flow's last frame.
Hearing hearingOf(const Flow& flow) {
    const Run& run = flow.run();
    const World& world = run.world();
    Hearing hearing;
    hearing.events = flow.events();
    hearing.moments = flow.moments();
    hearing.phase = run.phase();
    hearing.held = flow.choosing() || flow.devUp() || flow.paused();
    hearing.caver = world.caver.pos;
    hearing.health = world.caver.health;
    hearing.maxHealth = world.caver.maxHealth;
    const float runSteps = flow.tuning().runSeconds * kStepsPerSecond;
    const float played = static_cast<float>(world.clock) / runSteps;
    hearing.oil = std::clamp(1.0f - played, 0.0f, 1.0f);
    return hearing;
}

// Everything the sound is made from: the mixing desk, and the soundscape
// that decides what it plays.
struct Sound::Mixer {
    synth::Desk desk;
    synth::Scape scape;
};

// Makes the sound, on, with nothing heard yet.
Sound::Sound() : mixer_(std::make_unique<Mixer>()) {}

// Lets go of everything the sound is made from.
Sound::~Sound() = default;

// Hears one frame, starting what it calls for.
void Sound::hear(const Hearing& hearing) {
    mixer_->scape.hear(hearing, mixer_->desk);
}

// Turns the sound off or on.
void Sound::setOn(bool on) { mixer_->desk.setOn(on); }

// Says whether the sound is on.
bool Sound::on() const { return mixer_->desk.on(); }

// Makes the next frames of sound, left and right taking turns.
void Sound::render(float* out, int32_t frames) {
    mixer_->desk.render(out, frames);
}

// Makes one sound by itself, for as many seconds as asked: a recipe's
// voices with their echo, or the drone or the lamp's hiss alone.
std::vector<float> soundAlone(SoundName name, float seconds) {
    if (static_cast<int32_t>(name) >= kSoundNames || !(seconds > 0.0f)) {
        return {};
    }
    const auto frames = static_cast<int32_t>(seconds * kSampleRate);
    std::vector<float> samples(static_cast<size_t>(kSpeakers) *
                               static_cast<size_t>(frames));
    auto desk = std::make_unique<synth::Desk>();
    if (name == SoundName::Drone) {
        desk->bed().setAt(1.0f, 0.0f);
    } else if (name == SoundName::LampHiss) {
        desk->bed().setAt(0.0f, 1.0f);
    } else {
        desk->setBed(false);
        desk->start(synth::recipeFor(name, synth::Cue{}), synth::Placing{});
    }
    desk->render(samples.data(), frames);
    return samples;
}
