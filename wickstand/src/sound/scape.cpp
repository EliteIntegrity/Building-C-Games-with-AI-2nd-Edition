// The soundscape: which sounds each frame starts, how they're placed and
// varied, and how the bed follows the run. The choices that the
// prototype's rules made, such as the chime's scale and how often Hot
// Wick sizzles, are made here, from what the sound hears.
#include "sound/scape.h"

#include <algorithm>
#include <cmath>

#include "base/easing.h"

namespace synth {

namespace {

// The steps of the chime's scale, in semitones, from the prototype.
constexpr int32_t kChime[] = {0, 2, 4, 7, 9, 12, 14, 16, 19, 21, 24, 26, 28};

// How many steps the chime's scale has.
constexpr int32_t kChimeSteps = 13;

// How close together sparks must be gathered to climb the scale.
constexpr float kClimbWindow = 0.9f;

// How far ahead a heartbeat or a sputter is started, so that it comes on
// time though the frames come at their own pace.
constexpr float kLookAhead = 0.05f;

// How long the lamp waits before it first sputters, once it burns.
constexpr float kSputterRest = 2.0f;

// How loud each of the sounds of one kind that start together is.
constexpr float kSofter[kMostTogether] = {1.0f, 0.7f, 0.5f};

// Returns how far left or right a place is from the caver, from -1 to 1.
float panOf(Vec2 at, Vec2 caver) {
    return clampf((at.x - caver.x) / kFullySideways, -1.0f, 1.0f);
}

// Returns a number of seconds as a number of samples, for the clock.
int64_t ahead(float seconds) { return samples(seconds); }

// Returns the most of a sound that may start in one frame. A chord, a
// blip or a rumble twice over is only louder, so those start once.
int32_t mostTogether(SoundName name) {
    switch (name) {
    case SoundName::Chord:
    case SoundName::Tick:
    case SoundName::Notes:
    case SoundName::Rumble:
    case SoundName::Strike:
    case SoundName::Whoomp:
    case SoundName::Heartbeat:
    case SoundName::Fall:
    case SoundName::WinChord:
    case SoundName::PauseBlip:
    case SoundName::ResumeBlip:
        return 1;
    default:
        return kMostTogether;
    }
}

} // namespace

// Makes a soundscape with nothing heard yet.
Scape::Scape() : rng_(0x50554e44u, 7) {}

// Hears one frame.
void Scape::hear(const Hearing& hearing, Desk& desk) {
    started_.fill(0);
    if (desk.on()) {
        for (const Event& event : hearing.events) {
            hearEvent(event, hearing, desk);
        }
        sizzle(hearing, desk);
        for (Moment moment : hearing.moments) {
            if (moment == Moment::CardMoved) {
                play(SoundName::Tick, Cue{}, 0.0f, desk);
            } else if (moment == Moment::CardTaken) {
                play(SoundName::Notes, Cue{}, 0.0f, desk);
            } else if (moment == Moment::Paused) {
                play(SoundName::PauseBlip, Cue{}, 0.0f, desk);
            } else if (moment == Moment::Resumed) {
                play(SoundName::ResumeBlip, Cue{}, 0.0f, desk);
            }
        }
        heartbeat(hearing, desk);
    } else {
        beating_ = false;
    }
    stand(hearing, desk);
}

// Starts a sound, unless enough of it have started this frame.
void Scape::play(SoundName name, const Cue& cue, float pan, Desk& desk,
                 int32_t wait) {
    const auto at = static_cast<size_t>(name);
    const int32_t k = started_[at];
    if (k >= mostTogether(name)) {
        return;
    }
    ++started_[at];
    ++counts_[at];
    Placing placing;
    placing.pan = pan;
    placing.volume = cue.volume * kSofter[k];
    placing.wait = wait;
    if (k > 0) {
        const int32_t later = rng_.between(samples(0.007f), samples(0.02f));
        placing.wait += later * k;
    }
    desk.start(recipeFor(name, cue), placing);
}

// Starts the sounds one event calls for.
void Scape::hearEvent(const Event& event, const Hearing& hearing,
                      Desk& desk) {
    const float pan = panOf(event.at, hearing.caver);
    Cue cue;
    switch (event.kind) {
    case EventKind::Swing:
        cue.pitch = rng_.range(0.92f, 1.08f);
        play(SoundName::Whoosh, cue, pan, desk);
        if (event.count > 0) {
            Cue hit;
            hit.pitch = rng_.range(0.9f, 1.1f);
            hit.volume = std::min(1.0f, 0.6f + 0.15f * event.count);
            play(SoundName::Thud, hit, pan, desk);
        }
        break;
    case EventKind::CreatureKilled:
        cue.pitch = rng_.range(0.9f, 1.1f);
        if (event.creature == CreatureKind::DripBat) {
            play(SoundName::Shriek, cue, pan, desk);
        } else {
            cue.big = event.creature == CreatureKind::ElderCrawler;
            cue.pitch *= cue.big ? 0.7f : 1.0f;
            play(SoundName::Squelch, cue, pan, desk);
        }
        break;
    case EventKind::CaverHurt:
        cue.volume = clampf(0.7f + 0.05f * event.amount, 0.7f, 1.0f);
        play(SoundName::Thump, cue, pan, desk);
        break;
    case EventKind::BatTell:
        cue.pitch = rng_.range(0.9f, 1.2f);
        play(SoundName::Squeak, cue, pan, desk);
        break;
    case EventKind::BatShriek:
        cue.pitch = rng_.range(0.95f, 1.05f);
        play(SoundName::MateShriek, cue, pan, desk);
        break;
    case EventKind::SparkGathered: {
        const int64_t now = desk.now();
        if (sparkAt_ < 0 || now - sparkAt_ > ahead(kClimbWindow)) {
            climb_ = 0;
        }
        sparkAt_ = now;
        const auto step = static_cast<float>(kChime[climb_]);
        cue.pitch = std::exp2(step / 12.0f);
        cue.big = event.count > 1;
        climb_ = std::min(climb_ + 1, kChimeSteps - 1);
        play(SoundName::Chime, cue, pan, desk);
        break;
    }
    case EventKind::Ring: play(SoundName::Rumble, cue, pan, desk); break;
    case EventKind::LevelUp: play(SoundName::Chord, cue, pan, desk); break;
    case EventKind::OilTaken: play(SoundName::Whoomp, cue, pan, desk); break;
    case EventKind::Lit: play(SoundName::Strike, cue, pan, desk); break;
    case EventKind::Fall: play(SoundName::Fall, cue, pan, desk); break;
    case EventKind::Win: play(SoundName::WinChord, cue, pan, desk); break;
    case EventKind::CreatureHurt:
    case EventKind::BatPair:
    case EventKind::BatSwoop:
        break;
    }
}

// Starts a sizzle for what Hot Wick burned this frame. It hurts each
// creature in the heart of the light every step, so a sizzle starts no
// sooner than kSizzleApart after the last, louder the more it burns.
void Scape::sizzle(const Hearing& hearing, Desk& desk) {
    constexpr int32_t kMostCounted = 16;
    int32_t ids[kMostCounted] = {};
    int32_t burned = 0;
    int32_t burns = 0;
    float pans = 0.0f;
    for (const Event& event : hearing.events) {
        if (event.kind != EventKind::CreatureHurt ||
            event.by != HurtBy::HotWick) {
            continue;
        }
        ++burns;
        pans += panOf(event.at, hearing.caver);
        const int32_t* first = ids;
        const int32_t* end = ids + burned;
        if (burned < kMostCounted && std::find(first, end, event.id) == end) {
            ids[burned++] = event.id;
        }
    }
    const int64_t now = desk.now();
    if (burns == 0 || now < sizzleAt_) {
        return;
    }
    Cue cue;
    cue.pitch = rng_.range(0.9f, 1.1f);
    cue.volume = std::min(1.0f, 0.6f + 0.1f * static_cast<float>(burned));
    play(SoundName::Sizzle, cue, pans / static_cast<float>(burns), desk);
    const float apart = rng_.range(kSizzleApart, kSizzleApart * 1.5f);
    sizzleAt_ = now + ahead(apart);
}

// Beats the heart while the caver's health is below 30%, faster as it
// drops, as the prototype did, starting each beat on time.
void Scape::heartbeat(const Hearing& hearing, Desk& desk) {
    const bool low = hearing.phase == Phase::Playing && !hearing.held &&
                     hearing.health > 0.0f &&
                     hearing.health < 0.3f * hearing.maxHealth;
    if (!low) {
        beating_ = false;
        return;
    }
    const int64_t now = desk.now();
    if (!beating_ || beatAt_ < now) {
        beatAt_ = now;
    }
    beating_ = true;
    if (beatAt_ >= now + ahead(kLookAhead)) {
        return;
    }
    const float share = hearing.health / hearing.maxHealth;
    Cue cue;
    cue.volume = 0.75f + 0.25f * (1.0f - share / 0.3f);
    play(SoundName::Heartbeat, cue, 0.0f, desk,
         static_cast<int32_t>(beatAt_ - now));
    beatAt_ += ahead(0.55f + 1.2f * share);
}

// Sets the bed and the lamp's sputters by how things stand: the drone
// always, softer once the dark draws back, and the hiss while the lamp
// burns, low on the title and dying with the flame after a fall.
void Scape::stand(const Hearing& hearing, Desk& desk) {
    Bed& bed = desk.bed();
    bed.setOil(hearing.oil);
    const Phase phase = hearing.phase;
    switch (phase) {
    case Phase::Title: bed.hissTo(0.35f, 0.5f); break;
    case Phase::Lighting: bed.hissTo(1.0f, 1.1f); break;
    case Phase::Playing: bed.hissTo(1.0f, 0.3f); break;
    case Phase::Falling: bed.hissTo(0.0f, 2.6f); break;
    case Phase::Over: bed.hissTo(0.0f, 0.3f); break;
    case Phase::Won: bed.hissTo(1.2f, 2.0f); break;
    }
    bed.droneTo(phase == Phase::Won ? 0.5f : 1.0f, 1.5f);

    const int64_t now = desk.now();
    const bool burning = phase == Phase::Lighting ||
                         phase == Phase::Playing || phase == Phase::Won;
    if (!desk.on() || !burning || hearing.held) {
        burning_ = false;
        return;
    }
    if (!burning_) {
        sputterAt_ = now + ahead(kSputterRest);
        burning_ = true;
    }
    sputterAt_ = std::max(sputterAt_, now);
    if (sputterAt_ >= now + ahead(kLookAhead)) {
        return;
    }
    const float spread = rng_.unit();
    const float pitch = rng_.range(0.85f, 1.2f);
    Placing placing;
    placing.wait = static_cast<int32_t>(sputterAt_ - now);
    desk.start(sputterOf(hearing.oil, spread, pitch), placing);
    ++counts_[static_cast<size_t>(SoundName::LampHiss)];
    const float low = 1.0f - clampf(hearing.oil, 0.0f, 1.0f);
    const float mean = lerpf(6.0f, 0.45f, low * low);
    sputterAt_ += ahead(mean * rng_.range(0.4f, 1.6f));
}

} // namespace synth
