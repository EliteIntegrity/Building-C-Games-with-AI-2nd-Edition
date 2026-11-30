// The sounds' recipes. Each is the prototype's where it had one, with the
// whoosh exactly as it was there; the mate's shriek, the strike's rasp,
// the oil's whoomp, the second blip and the lamp's sputters are new. The
// squeak, both shrieks and the sizzle are louder than the prototype's, so
// that each is heard clearly in a busy minute.
#include "sound/recipes.h"

#include <cmath>

namespace synth {

namespace {

// How much louder than the prototype's the squeak and the sizzle are.
constexpr float kSqueakLouder = 3.0f;
constexpr float kSizzleLouder = 3.0f;

// How much louder than the prototype's a bat's shriek is, and its mate's.
constexpr float kShriekLouder = 2.5f;

// Adds the pick's whoosh: noise swept down from 2,600 to 600 Hz in 0.17
// seconds, exactly as the prototype made it.
void whoosh(Recipe& r, float p) {
    Voice v = hiss(Filter::Band, 2600.0f * p, 600.0f * p, 0.17f, 0.3f);
    v.damping = 0.9f;
    v.attack = 0.03f;
    v.curve = 1.5f;
    v.echo = 0.15f;
    r.add(v);
}

// Adds a hit's low thud and its crack.
void thud(Recipe& r, float p) {
    Voice low = tone(Wave::Sine, 170.0f * p, 55.0f * p, 0.14f, 0.42f);
    low.echo = 0.25f;
    r.add(low);
    Voice crack = hiss(Filter::Low, 4000.0f, 800.0f, 0.05f, 0.25f);
    crack.curve = 3.0f;
    r.add(crack);
}

// Adds a crawler's wet squelch, a little longer for an elder.
void squelch(Recipe& r, float p, bool big) {
    const float longer = big ? 1.25f : 1.0f;
    Voice wet = hiss(Filter::Low, 1600.0f * p, 180.0f * p, 0.24f * longer,
                     0.35f);
    wet.curve = 1.6f;
    r.add(wet);
    r.add(tone(Wave::Triangle, 340.0f * p, 80.0f * p, 0.16f * longer,
               0.25f));
}

// Adds a dying bat's shriek, or its mate's, which is longer and lower.
void shriek(Recipe& r, float p, bool mate) {
    if (!mate) {
        Voice cry = tone(Wave::Square, 2000.0f * p, 700.0f * p, 0.1f,
                         0.06f * kShriekLouder);
        cry.echo = 0.4f;
        r.add(cry);
        r.add(hiss(Filter::Band, 5000.0f, 1500.0f, 0.08f,
                   0.12f * kShriekLouder));
        return;
    }
    Voice cry = tone(Wave::Square, 2400.0f * p, 650.0f * p, 0.34f,
                     0.06f * kShriekLouder);
    cry.curve = 1.4f;
    cry.echo = 0.55f;
    r.add(cry);
    Voice beat = tone(Wave::Square, 2470.0f * p, 700.0f * p, 0.3f,
                      0.035f * kShriekLouder);
    beat.echo = 0.55f;
    r.add(beat);
    Voice air = hiss(Filter::Band, 5500.0f, 1400.0f, 0.2f,
                     0.1f * kShriekLouder);
    air.curve = 1.5f;
    r.add(air);
}

// Adds a spark's small bell: a pure note, a fainter clang above it, and
// for a big spark a lower note under it.
void chime(Recipe& r, float p, bool big) {
    float f = 784.0f * p;
    Voice bell = tone(Wave::Sine, f, f, 0.32f, 0.1f);
    bell.attack = 0.002f;
    bell.curve = 2.5f;
    bell.echo = 0.5f;
    r.add(bell);
    Voice clang = tone(Wave::Sine, f * 2.76f, f * 2.76f, 0.12f, 0.035f);
    clang.attack = 0.002f;
    clang.curve = 3.0f;
    clang.echo = 0.4f;
    r.add(clang);
    if (big) {
        Voice under = tone(Wave::Sine, f * 0.5f, f * 0.5f, 0.45f, 0.07f);
        under.attack = 0.002f;
        under.curve = 2.2f;
        under.echo = 0.5f;
        r.add(under);
    }
}

// Adds a new level's rising chord with its shimmer.
void chord(Recipe& r, float p) {
    const float steps[5] = {0.0f, 4.0f, 7.0f, 12.0f, 16.0f};
    for (int i = 0; i < 5; ++i) {
        float f = 523.25f * p * std::exp2(steps[i] / 12.0f);
        Voice v = tone(Wave::Triangle, f, f, 0.6f, 0.11f);
        v.wait = samples(0.06f * static_cast<float>(i));
        v.echo = 0.6f;
        r.add(v);
    }
    Voice shimmer = hiss(Filter::High, 7000.0f, 9000.0f, 0.8f, 0.03f);
    shimmer.attack = 0.1f;
    shimmer.echo = 0.6f;
    r.add(shimmer);
}

// Adds notes of one kind, each starting a little after the last.
void notes(Recipe& r, const float* hz, int count, float p, float seconds,
           float gain, float apart, float echo) {
    for (int i = 0; i < count; ++i) {
        Voice v = tone(Wave::Triangle, hz[i] * p, hz[i] * p, seconds, gain);
        v.wait = samples(apart * static_cast<float>(i));
        v.echo = echo;
        r.add(v);
    }
}

// Adds the heavy thump of the caver being hurt.
void thump(Recipe& r, float p) {
    Voice body = tone(Wave::Sine, 150.0f * p, 45.0f * p, 0.3f, 0.6f);
    body.curve = 1.5f;
    r.add(body);
    r.add(hiss(Filter::Low, 1200.0f, 120.0f, 0.25f, 0.4f));
}

// Adds a glowcap's rising tone, with a fainter one an octave above.
void heal(Recipe& r, float p) {
    Voice rise = tone(Wave::Sine, 520.0f * p, 880.0f * p, 0.35f, 0.12f);
    rise.echo = 0.5f;
    r.add(rise);
    Voice above = tone(Wave::Sine, 1040.0f * p, 1760.0f * p, 0.3f, 0.05f);
    above.wait = samples(0.05f);
    above.echo = 0.5f;
    r.add(above);
}

// Adds a ring's rumble in the earth.
void rumble(Recipe& r, float p) {
    Voice earth = hiss(Filter::Low, 140.0f * p, 60.0f * p, 2.2f, 0.6f);
    earth.attack = 0.5f;
    earth.curve = 1.2f;
    r.add(earth);
    Voice deep = tone(Wave::Sine, 48.0f * p, 38.0f * p, 2.0f, 0.35f);
    deep.attack = 0.4f;
    r.add(deep);
}

// Adds the lamp's strike: the rasp of a match along the striker, rising,
// the crack of the spark as it catches, and then the prototype's soft
// whoomp as the wick takes the flame.
void strike(Recipe& r, float p) {
    Voice rasp = hiss(Filter::Band, 3200.0f * p, 5200.0f * p, 0.11f, 0.45f);
    rasp.damping = 0.6f;
    rasp.attack = 0.004f;
    rasp.curve = 1.2f;
    rasp.echo = 0.2f;
    r.add(rasp);
    Voice crack = hiss(Filter::High, 6000.0f * p, 3500.0f * p, 0.025f, 0.3f);
    crack.attack = 0.001f;
    crack.curve = 3.0f;
    crack.wait = samples(0.1f);
    crack.echo = 0.3f;
    r.add(crack);
    Voice catching = hiss(Filter::Low, 700.0f * p, 300.0f * p, 0.5f, 0.3f);
    catching.attack = 0.06f;
    catching.wait = samples(0.13f);
    catching.echo = 0.4f;
    r.add(catching);
}

// Adds the soft whoomp of a lost caver's oil taking in the lamp: no
// strike, and deeper and slower than the strike's, a swell rather than a
// catch, with the light's warm low tone rising under it.
void oilWhoomp(Recipe& r, float p) {
    Voice swell = hiss(Filter::Low, 380.0f * p, 180.0f * p, 0.8f, 0.4f);
    swell.attack = 0.2f;
    swell.curve = 1.6f;
    swell.echo = 0.5f;
    r.add(swell);
    Voice glow = tone(Wave::Sine, 70.0f * p, 120.0f * p, 0.7f, 0.14f);
    glow.attack = 0.25f;
    glow.curve = 1.8f;
    glow.echo = 0.4f;
    r.add(glow);
}

// Adds the fall's sinking tone and the flame guttering out.
void fall(Recipe& r, float p) {
    Voice sink = tone(Wave::Sine, 200.0f * p, 38.0f * p, 1.8f, 0.45f);
    sink.curve = 1.2f;
    sink.echo = 0.6f;
    r.add(sink);
    Voice gutter = hiss(Filter::Low, 500.0f, 60.0f, 1.5f, 0.35f);
    gutter.attack = 0.1f;
    gutter.echo = 0.6f;
    r.add(gutter);
}

// Adds one beat of the heart, a lub and a dub.
void heartbeat(Recipe& r, float p) {
    Voice lub = tone(Wave::Sine, 75.0f * p, 42.0f * p, 0.13f, 0.55f);
    lub.echo = 0.1f;
    r.add(lub);
    Voice dub = tone(Wave::Sine, 65.0f * p, 40.0f * p, 0.12f, 0.35f);
    dub.wait = samples(0.17f);
    dub.echo = 0.1f;
    r.add(dub);
}

// Adds a drop of water's quick falling plink, which the cave rings with.
void drip(Recipe& r, float p) {
    Voice plink = tone(Wave::Sine, 1500.0f * p, 520.0f * p, 0.08f, 0.16f);
    plink.attack = 0.001f;
    plink.curve = 1.2f;
    plink.echo = 0.9f;
    r.add(plink);
}

} // namespace

// Adds a voice to the recipe, if there's room for it.
void Recipe::add(const Voice& v) {
    if (count < kMostRecipeVoices) {
        voices[static_cast<size_t>(count++)] = v;
    }
}

// Returns the voices that make a named sound, played as cued.
Recipe recipeFor(SoundName name, const Cue& cue) {
    static constexpr float kTaken[3] = {784.0f, 1174.7f, 1568.0f};
    static constexpr float kWon[4] = {261.6f, 329.6f, 392.0f, 523.3f};
    const float p = cue.pitch;
    Recipe r;
    switch (name) {
    case SoundName::Whoosh: whoosh(r, p); break;
    case SoundName::Thud: thud(r, p); break;
    case SoundName::Squelch: squelch(r, p, cue.big); break;
    case SoundName::Squeak: {
        Voice squeak = tone(Wave::Sine, 3400.0f * p, 2600.0f * p, 0.06f,
                            0.08f * kSqueakLouder);
        squeak.echo = 0.5f;
        r.add(squeak);
        break;
    }
    case SoundName::Shriek: shriek(r, p, false); break;
    case SoundName::MateShriek: shriek(r, p, true); break;
    case SoundName::Chime: chime(r, p, cue.big); break;
    case SoundName::Chord: chord(r, p); break;
    case SoundName::Tick:
        r.add(tone(Wave::Sine, 1100.0f * p, 1000.0f * p, 0.05f, 0.07f));
        break;
    case SoundName::Notes: notes(r, kTaken, 3, p, 0.5f, 0.09f, 0.03f, 0.5f);
        break;
    case SoundName::Thump: thump(r, p); break;
    case SoundName::Heal: heal(r, p); break;
    case SoundName::Sizzle: {
        Voice fizz = hiss(Filter::Band, 6000.0f * p, 3000.0f * p, 0.12f,
                          0.05f * kSizzleLouder);
        fizz.echo = 0.2f;
        r.add(fizz);
        break;
    }
    case SoundName::Rumble: rumble(r, p); break;
    case SoundName::Strike: strike(r, p); break;
    case SoundName::Whoomp: oilWhoomp(r, p); break;
    case SoundName::Heartbeat: heartbeat(r, p); break;
    case SoundName::Fall: fall(r, p); break;
    case SoundName::WinChord: {
        notes(r, kWon, 4, p, 2.2f, 0.09f, 0.08f, 0.7f);
        for (int32_t at = 0; at < r.count; ++at) {
            r.voices[static_cast<size_t>(at)].attack = 0.05f;
        }
        break;
    }
    case SoundName::PauseBlip:
        r.add(tone(Wave::Sine, 440.0f * p, 330.0f * p, 0.12f, 0.08f));
        break;
    case SoundName::ResumeBlip:
        r.add(tone(Wave::Sine, 572.0f * p, 429.0f * p, 0.12f, 0.08f));
        break;
    case SoundName::Drip: drip(r, p); break;
    case SoundName::Drone:
    case SoundName::LampHiss:
        break;
    }
    return r;
}

// Returns one sputter of the lamp's flame: a few quick crackles and a soft
// pop, louder as the oil runs low.
Recipe sputterOf(float oil, float spread, float pitch) {
    const float low = 1.0f - oil;
    const float gain = 0.03f + 0.05f * low;
    const int crackles = 2 + static_cast<int>(spread * 2.99f);
    Recipe r;
    for (int k = 0; k < crackles; ++k) {
        const float p = pitch * (1.0f + 0.12f * static_cast<float>(k % 2));
        Voice crack = hiss(Filter::Band, 2600.0f * p, 1300.0f * p, 0.014f,
                           gain);
        crack.damping = 0.5f;
        crack.attack = 0.001f;
        crack.curve = 2.5f;
        crack.echo = 0.15f;
        crack.wait = samples((0.02f + 0.035f * spread) *
                             static_cast<float>(k));
        r.add(crack);
    }
    Voice pop = tone(Wave::Sine, 180.0f * pitch, 90.0f * pitch, 0.03f,
                     gain * 0.8f);
    pop.attack = 0.001f;
    pop.echo = 0.15f;
    r.add(pop);
    return r;
}

} // namespace synth
