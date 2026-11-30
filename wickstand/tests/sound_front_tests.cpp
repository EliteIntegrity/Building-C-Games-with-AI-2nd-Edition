// Tests of the sound's front, src/sound/sound.h, which pin what it promises
// with no speakers: that every sound the design's table lists has a name,
// that each plays by itself, that the same hearings make the same samples,
// that a sound turned off makes silence, and that what it hears of a frame
// is the flow's own. They're in the contract, so that the sound's builder
// writes the recipes against them, rather than changing them.
#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <set>
#include <string>
#include <vector>

#include "flow/flow.h"
#include "flow_scripts.h"
#include "rules/events.h"
#include "rules/run.h"
#include "rules/world.h"
#include "sound/sound.h"

namespace {

// A row of the design's table of sounds, or of the sounds under it all,
// with the names of the sounds it makes.
struct DesignSound {
    const char* moment;
    std::vector<SoundName> names;
};

// The design's sounds, from "The Sound" in docs/DESIGN.md: its table, row
// by row, and then the sounds under it all.
std::vector<DesignSound> designSounds() {
    using enum SoundName;
    return {
        {"The pick swings", {Whoosh}},
        {"A swing hits", {Thud}},
        {"A crawler dies", {Squelch}},
        {"A bat hangs still", {Squeak}},
        {"A bat dies", {Shriek, MateShriek}},
        {"A spark is gathered", {Chime}},
        {"A new level", {Chord}},
        {"Moving between cards, and taking one", {Tick, Notes}},
        {"You're hurt", {Thump}},
        {"A glowcap heals you", {Heal}},
        {"Hot Wick scorches", {Sizzle}},
        {"A ring of crawlers", {Rumble}},
        {"The lamp is lit", {Strike}},
        {"You take a lost caver's oil", {Whoomp}},
        {"Your health is below 30%", {Heartbeat}},
        {"The fall", {Fall}},
        {"The win", {WinChord}},
        {"Pausing, and going on", {PauseBlip, ResumeBlip}},
        {"Water drips somewhere in the dark", {Drip}},
        {"The cave's air moves in a low drone", {Drone}},
        {"The lamp hisses quietly", {LampHiss}},
    };
}

// Says whether every sample is a number from -1 to 1.
bool inRange(const std::vector<float>& samples) {
    for (float sample : samples) {
        if (!std::isfinite(sample) || sample < -1.0f || sample > 1.0f) {
            return false;
        }
    }
    return true;
}

// Says whether every sample is 0.
bool silent(const std::vector<float>& samples) {
    for (float sample : samples) {
        if (sample != 0.0f) {
            return false;
        }
    }
    return true;
}

// Returns an event of a kind, at a place, with the rest as it is by
// default.
Event eventAt(EventKind kind, Vec2 at) {
    Event event;
    event.kind = kind;
    event.at = at;
    return event;
}

// Returns a busy minute or so of hearings, one for each frame: the title,
// the lamp lit, then every kind of event and moment there is, near the
// caver and far off to either side, with the caver hurt low enough for
// the heartbeat, the run held now and then, the oil running low, and the
// fall at the end.
std::vector<Hearing> busyHearings() {
    std::vector<Hearing> hearings;
    Hearing hearing;
    hearing.maxHealth = 50.0f;
    hearing.health = 50.0f;
    hearings.push_back(hearing);
    hearing.phase = Phase::Lighting;
    hearing.events = {eventAt(EventKind::Lit, hearing.caver)};
    hearings.push_back(hearing);
    hearing.phase = Phase::Playing;
    const EventKind kinds[] = {
        EventKind::Swing,        EventKind::CreatureHurt,
        EventKind::CreatureKilled, EventKind::CaverHurt,
        EventKind::BatPair,      EventKind::BatTell,
        EventKind::BatSwoop,     EventKind::BatShriek,
        EventKind::Ring,         EventKind::SparkGathered,
        EventKind::LevelUp,      EventKind::OilTaken,
        EventKind::Win};
    const Moment moments[] = {Moment::CardMoved, Moment::CardTaken,
                              Moment::Paused,    Moment::Resumed,
                              Moment::SoundOff,  Moment::SoundOn};
    for (int32_t frame = 0; frame < 120; ++frame) {
        hearing.events.clear();
        hearing.moments.clear();
        hearing.caver = Vec2{frame * 3.0f, frame * -1.5f};
        hearing.health = 50.0f - frame * 0.4f;
        hearing.oil = 1.0f - frame / 120.0f;
        hearing.held = frame % 17 == 5;
        for (int32_t k = 0; k <= frame % 5; ++k) {
            const auto at = static_cast<size_t>(frame + k * 7);
            Event event = eventAt(kinds[at % std::size(kinds)],
                                  hearing.caver);
            event.at.x += static_cast<float>((frame * 37 + k * 91) % 801) -
                          400.0f;
            event.creature = static_cast<CreatureKind>(at % 3);
            event.by = at % 4 == 0 ? HurtBy::HotWick : HurtBy::Pick;
            event.count = static_cast<int32_t>(at % 4);
            event.backswing = at % 6 == 0;
            event.amount = 4.0f;
            hearing.events.push_back(event);
        }
        if (frame % 3 == 0) {
            const auto at = static_cast<size_t>(frame / 3);
            hearing.moments.push_back(moments[at % std::size(moments)]);
        }
        hearings.push_back(hearing);
    }
    hearing.events = {eventAt(EventKind::Fall, hearing.caver)};
    hearing.moments.clear();
    hearing.phase = Phase::Falling;
    hearing.health = 0.0f;
    hearings.push_back(hearing);
    return hearings;
}

// Hears each of a list of hearings in turn, rendering a frame's worth of
// samples, 800 frames, after each, in pieces of a given size, and returns
// every sample made.
std::vector<float> renderHearings(Sound& sound,
                                  const std::vector<Hearing>& hearings,
                                  int32_t piece) {
    constexpr int32_t kFrameOfSound = kSampleRate / 60;
    std::vector<float> samples;
    std::vector<float> buffer(static_cast<size_t>(kSpeakers * piece));
    for (const Hearing& hearing : hearings) {
        sound.hear(hearing);
        for (int32_t made = 0; made < kFrameOfSound; made += piece) {
            const int32_t frames = std::min(piece, kFrameOfSound - made);
            sound.render(buffer.data(), frames);
            samples.insert(samples.end(), buffer.begin(),
                           buffer.begin() + kSpeakers * frames);
        }
    }
    return samples;
}

// Renders a number of frames of a sound, in one go, and returns them.
std::vector<float> renderFrames(Sound& sound, int32_t frames) {
    std::vector<float> samples(static_cast<size_t>(kSpeakers * frames));
    sound.render(samples.data(), frames);
    return samples;
}

// Returns a hearing with what happened taken out, and how things stand
// left in.
Hearing standingOnly(Hearing hearing) {
    hearing.events.clear();
    hearing.moments.clear();
    return hearing;
}

} // namespace

TEST_CASE("Every sound the design's table lists has a name, and each name "
          "a label of its own") {
    std::vector<int32_t> named(static_cast<size_t>(kSoundNames), 0);
    for (const DesignSound& sound : designSounds()) {
        CAPTURE(std::string(sound.moment));
        CHECK_FALSE(sound.names.empty());
        for (SoundName name : sound.names) {
            const auto at = static_cast<int32_t>(name);
            REQUIRE(at < kSoundNames);
            ++named[static_cast<size_t>(at)];
        }
    }
    std::set<std::string> labels;
    for (int32_t at = 0; at < kSoundNames; ++at) {
        const auto name = static_cast<SoundName>(at);
        const std::string label = soundLabel(name);
        CAPTURE(label);
        // Each name makes the sound of one row of the design, and no more.
        CHECK(named[static_cast<size_t>(at)] == 1);
        CHECK_FALSE(label.empty());
        CHECK(label.find_first_not_of("abcdefghijklmnopqrstuvwxyz_") ==
              std::string::npos);
        CHECK(labels.insert(label).second);
    }
    CHECK(std::string(soundLabel(static_cast<SoundName>(kSoundNames))) ==
          "");
}

TEST_CASE("Each named sound plays by itself, for as long as it's asked, "
          "the same every time") {
    constexpr float kSeconds = 0.25f;
    const auto frames = static_cast<size_t>(kSeconds * kSampleRate);
    for (int32_t at = 0; at < kSoundNames; ++at) {
        const auto name = static_cast<SoundName>(at);
        CAPTURE(std::string(soundLabel(name)));
        const std::vector<float> alone = soundAlone(name, kSeconds);
        CHECK(alone.size() == kSpeakers * frames);
        CHECK(inRange(alone));
        CHECK(soundAlone(name, kSeconds) == alone);
        CHECK(soundAlone(name, 0.0f).empty());
        CHECK(soundAlone(name, -1.0f).empty());
    }
    CHECK(soundAlone(static_cast<SoundName>(kSoundNames), 1.0f).empty());
}

TEST_CASE("The same hearings make the same samples, to the bit, however "
          "the frames are split between calls") {
    const std::vector<Hearing> hearings = busyHearings();
    Sound whole;
    Sound pieces;
    Sound single;
    const std::vector<float> made = renderHearings(whole, hearings, 800);
    CHECK(made.size() == hearings.size() * kSpeakers * (kSampleRate / 60));
    CHECK(inRange(made));
    CHECK(renderHearings(pieces, hearings, 37) == made);
    CHECK(renderHearings(single, hearings, 1) == made);
    // And on after the last hearing, as the echo dies away, they still
    // agree.
    const std::vector<float> after = renderFrames(whole, kSampleRate);
    CHECK(inRange(after));
    CHECK(renderFrames(pieces, kSampleRate) == after);
}

TEST_CASE("A sound starts on, and turned off, it fades to silence within a "
          "tenth of a second and starts nothing it hears") {
    const std::vector<Hearing> hearings = busyHearings();
    Sound heard;
    Sound unheard;
    CHECK(heard.on());
    const std::vector<Hearing> first(hearings.begin(),
                                     hearings.begin() + 40);
    CHECK(renderHearings(heard, first, 800) ==
          renderHearings(unheard, first, 800));

    heard.setOn(false);
    unheard.setOn(false);
    CHECK_FALSE(heard.on());
    renderFrames(heard, kFadeFrames);
    renderFrames(unheard, kFadeFrames);
    // While it's off, one hears all that happens and the other only how
    // things stand, and both make only silence.
    const std::vector<Hearing> rest(hearings.begin() + 40, hearings.end());
    std::vector<Hearing> restStanding;
    for (const Hearing& hearing : rest) {
        restStanding.push_back(standingOnly(hearing));
    }
    CHECK(silent(renderHearings(heard, rest, 800)));
    CHECK(silent(renderHearings(unheard, restStanding, 800)));
    CHECK(silent(renderFrames(heard, kSampleRate)));

    // Turned on again, what it heard while it was off brings nothing back.
    heard.setOn(true);
    unheard.setOn(true);
    CHECK(heard.on());
    CHECK(renderFrames(heard, kSampleRate) ==
          renderFrames(unheard, kSampleRate));
}

TEST_CASE("What the sound hears of a frame is the flow's own, with the oil "
          "running low over the ten minutes") {
    Flow flow(7, true);
    Hearing title = hearingOf(flow);
    CHECK(title.phase == Phase::Title);
    CHECK(title.oil == 1.0f);
    CHECK_FALSE(title.held);

    flow.press(Command::Confirm);
    flow.advance(kFrame, Steer{40, -100});
    Hearing lit = hearingOf(flow);
    REQUIRE(lit.events.size() == flow.events().size());
    REQUIRE_FALSE(lit.events.empty());
    CHECK(lit.events.front().kind == EventKind::Lit);
    CHECK(lit.phase == flow.run().phase());

    // As the clock runs, the oil runs low with it: by a tenth a minute.
    for (int32_t frame = 0; frame < 60 * 62 && !flow.choosing() &&
                            !ended(flow) &&
                            flow.run().world().clock < 60 * kStepsPerSecond;
         ++frame) {
        flow.advance(kFrame, Steer{40, -100});
    }
    CHECK(flow.run().world().clock > 0);
    Hearing later = hearingOf(flow);
    const World& world = flow.run().world();
    CHECK(later.caver.x == world.caver.pos.x);
    CHECK(later.caver.y == world.caver.pos.y);
    CHECK(later.health == world.caver.health);
    CHECK(later.maxHealth == world.caver.maxHealth);
    const float played = world.clock / (600.0f * kStepsPerSecond);
    CHECK(later.oil == doctest::Approx(1.0f - played));

    // While the cards are up, the run is held, and each card moved and
    // taken is heard as a moment.
    Flow cards = cardsUp(5);
    CHECK(hearingOf(cards).held);
    cards.advance(kCardsWait, Steer{});
    cards.press(Command::Right);
    cards.press(Command::Confirm);
    cards.advance(kFrame, Steer{});
    const std::vector<Moment> moments = hearingOf(cards).moments;
    CHECK(moments ==
          std::vector<Moment>{Moment::CardMoved, Moment::CardTaken});
}
