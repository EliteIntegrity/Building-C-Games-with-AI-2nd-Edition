// The bed: the prototype's drone, its swell now different in each ear and
// worked out from the sample's number, so that it never drifts, and the
// lamp's steady hiss, which flickers more as the oil runs low.
#include "sound/bed.h"

#include <algorithm>
#include <cmath>

#include "sound/synth.h"

namespace synth {

namespace {

// How many control periods the flame's flicker heads one way before it
// picks another: about a sixteenth of a second.
constexpr int64_t kFlickerPeriods = 96;

// The hiss's filter coefficient, for a band around 4,200 Hz.
const float kHissCoef = 2.0f * std::sin(3.14159265f * 4200.0f / kRate);

// How much the hiss's filter is damped: a broad band.
constexpr float kHissDamping = 1.1f;

// How loud the hiss is at its own loudness, and the drone, which is two
// and a half times the prototype's, so that it's heard under a busy
// minute.
constexpr float kHissGain = 0.035f;
constexpr float kDroneGain = 0.12f * 2.5f;

// How much of the hiss the cave echoes.
constexpr float kHissEcho = 0.05f;

// Returns how much one ear's drone swells at a time in seconds, from 0.4
// to 1, each ear on slow waves of its own.
float swellAt(double seconds, int ear) {
    const double a = ear == 0 ? std::sin(seconds * 0.4)
                              : std::sin(seconds * 0.37 + 1.3);
    const double b = ear == 0 ? std::sin(seconds * 0.13)
                              : std::sin(seconds * 0.11 + 0.7);
    return static_cast<float>(0.7 + 0.3 * a * b);
}

} // namespace

// Asks it to glide to a loudness over a number of seconds.
void Glide::to(float loudness, float seconds) {
    if (loudness == target) {
        return;
    }
    target = loudness;
    if (seconds <= 0.0f) {
        now = loudness;
        step = 0.0f;
        return;
    }
    step = std::fabs(target - now) / (seconds * static_cast<float>(kRate));
}

// Makes the bed, silent until it's asked for each part.
Bed::Bed() = default;

// Sets the drone's and the hiss's loudness at once, with no glide.
void Bed::setAt(float drone, float hiss) {
    drone_ = Glide{drone, drone, 0.0f};
    hiss_ = Glide{hiss, hiss, 0.0f};
}

// Works out the swell in each ear and the flame's flicker for the next
// control period.
void Bed::control(int64_t at) {
    const double next = static_cast<double>(at + kControl) / kRate;
    for (int ear = 0; ear < 2; ++ear) {
        swellStep_[ear] = (swellAt(next, ear) - swell_[ear]) / kControl;
    }
    if ((at / kControl) % kFlickerPeriods == 0) {
        const float low = 1.0f - std::clamp(oil_, 0.0f, 1.0f);
        const float depth = 0.12f + 0.45f * low * std::sqrt(low);
        const float draw = whiteNoise(hissSeed_) * 0.5f + 0.5f;
        flickerAim_ = 1.0f - depth * draw;
    }
    const float toward = (flickerAim_ - flicker_) * 0.15f;
    flickerStep_ = toward / kControl;
}

// Adds the bed's next frames to the sums. Between control points it works
// on copies of its state, with the glides and the noise written out, as
// whiteNoise makes it, since a Debug build calls every helper rather than
// folding it in, and AddressSanitizer checks every read of a field.
void Bed::mix(float* left, float* right, float* send, int32_t frames,
              int64_t at) {
    int32_t i = 0;
    while (i < frames) {
        const int64_t into = (at + i) % kControl;
        if (into == 0) {
            control(at + i);
        }
        const int32_t stop =
            i + static_cast<int32_t>(
                    std::min<int64_t>(frames - i, kControl - into));
        uint32_t droneSeed = droneSeed_;
        uint32_t hissSeed = hissSeed_;
        float droneNow = drone_.now;
        float hissNow = hiss_.now;
        float brown[2] = {brown_[0], brown_[1]};
        float rumble[2] = {rumble_[0], rumble_[1]};
        float swell[2] = {swell_[0], swell_[1]};
        float low = low_;
        float band = band_;
        float flicker = flicker_;
        for (; i < stop; ++i) {
            if (droneNow < drone_.target) {
                droneNow = std::min(drone_.target, droneNow + drone_.step);
            } else if (droneNow > drone_.target) {
                droneNow = std::max(drone_.target, droneNow - drone_.step);
            }
            if (hissNow < hiss_.target) {
                hissNow = std::min(hiss_.target, hissNow + hiss_.step);
            } else if (hissNow > hiss_.target) {
                hissNow = std::max(hiss_.target, hissNow - hiss_.step);
            }
            float sides[2];
            for (int ear = 0; ear < 2; ++ear) {
                droneSeed ^= droneSeed << 13;
                droneSeed ^= droneSeed >> 17;
                droneSeed ^= droneSeed << 5;
                const float white =
                    static_cast<float>(droneSeed) * (2.0f / 4294967296.0f) -
                    1.0f;
                brown[ear] = brown[ear] * 0.998f + white * 0.02f;
                rumble[ear] += 0.01f * (brown[ear] - rumble[ear]);
                swell[ear] += swellStep_[ear];
                sides[ear] = rumble[ear] * kDroneGain * swell[ear] * droneNow;
            }
            hissSeed ^= hissSeed << 13;
            hissSeed ^= hissSeed >> 17;
            hissSeed ^= hissSeed << 5;
            const float noise =
                static_cast<float>(hissSeed) * (2.0f / 4294967296.0f) - 1.0f;
            low += kHissCoef * band;
            const float high = noise - low - kHissDamping * band;
            band += kHissCoef * high;
            flicker += flickerStep_;
            const float lamp = band * kHissGain * flicker * hissNow;
            left[i] += sides[0] + lamp;
            right[i] += sides[1] + lamp;
            send[i] += lamp * kHissEcho;
        }
        droneSeed_ = droneSeed;
        hissSeed_ = hissSeed;
        drone_.now = droneNow;
        hiss_.now = hissNow;
        for (int ear = 0; ear < 2; ++ear) {
            brown_[ear] = brown[ear];
            rumble_[ear] = rumble[ear];
            swell_[ear] = swell[ear];
        }
        low_ = low;
        band_ = band;
        flicker_ = flicker;
    }
}

} // namespace synth
