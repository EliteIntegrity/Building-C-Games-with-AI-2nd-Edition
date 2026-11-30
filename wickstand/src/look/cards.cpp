// What an upgrade's card says of its number, now and once it's taken,
// worked out from the tuning and the levels already taken.
#include "look/cards.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>

#include "rules/run.h"

namespace cards {

namespace {

// A full circle, in degrees, which a swing's arc never goes past.
constexpr float kFullCircle = 360.0f;

// Returns how many levels of an upgrade the caver has taken.
int32_t levelsOf(const World& world, Upgrade upgrade) {
    return world.upgrades[static_cast<size_t>(upgrade)];
}

// Returns a change from one number to another, each written as a card
// writes it.
Change between(float now, float next) {
    return Change{numberText(now), numberText(next)};
}

// Returns the seconds between swings after a number of Quick Hands, each
// multiplying them by its share, as the rules do, one level at a time.
float swingSeconds(int32_t levels, const Tuning& tuning) {
    float seconds = tuning.swingSeconds;
    for (int32_t level = 0; level < levels; ++level) {
        seconds *= tuning.quickHandsShare;
    }
    return seconds;
}

// Returns how far the light reaches as it settles, with a number of Bright
// Lamps: its even fall over the run to this time on the clock, the lamps
// and the lost cavers' oil taken.
float steadyReach(const World& world, const Tuning& tuning, int32_t lamps) {
    const auto whole = static_cast<float>(
        std::lround(tuning.runSeconds * static_cast<float>(kStepsPerSecond)));
    const float share =
        whole > 0.0f
            ? std::clamp(static_cast<float>(world.clock) / whole, 0.0f, 1.0f)
            : 1.0f;
    int32_t oils = 0;
    for (const LostCaver& lost : world.chamber.lostCavers) {
        oils += lost.oilTaken ? 1 : 0;
    }
    return tuning.lampStartReach +
           (tuning.lampEndReach - tuning.lampStartReach) * share +
           tuning.brightLampReach * static_cast<float>(lamps) +
           tuning.oilLight * static_cast<float>(oils);
}

// Writes health out of its most as the HUD does, each rounded up, such as
// 23/50.
std::string healthText(float health, float most) {
    return std::to_string(static_cast<int32_t>(std::ceil(health))) + "/" +
           std::to_string(static_cast<int32_t>(std::ceil(most)));
}

} // namespace

// Returns what a card for an upgrade shows of its number.
Change changeOf(Upgrade upgrade, const World& world, const Tuning& tuning) {
    const auto levels = static_cast<float>(levelsOf(world, upgrade));
    const Caver& caver = world.caver;
    switch (upgrade) {
    case Upgrade::quick_hands: {
        const int32_t taken = levelsOf(world, upgrade);
        return between(swingSeconds(taken, tuning),
                       swingSeconds(taken + 1, tuning));
    }
    case Upgrade::heavy_pick:
        return between(tuning.pickDamage + tuning.heavyPickDamage * levels,
                       tuning.pickDamage +
                           tuning.heavyPickDamage * (levels + 1.0f));
    case Upgrade::bright_lamp: {
        const int32_t taken = levelsOf(world, upgrade);
        return between(std::round(steadyReach(world, tuning, taken)),
                       std::round(steadyReach(world, tuning, taken + 1)));
    }
    case Upgrade::wide_swing:
        return between(std::min(kFullCircle,
                                tuning.pickArcDegrees +
                                    tuning.wideSwingDegrees * levels),
                       std::min(kFullCircle,
                                tuning.pickArcDegrees +
                                    tuning.wideSwingDegrees * (levels + 1.0f)));
    case Upgrade::long_haft:
        return between(tuning.pickReach + tuning.longHaftReach * levels,
                       tuning.pickReach +
                           tuning.longHaftReach * (levels + 1.0f));
    case Upgrade::light_boots:
        return between(tuning.walkSpeed + tuning.lightBootsSpeed * levels,
                       tuning.walkSpeed +
                           tuning.lightBootsSpeed * (levels + 1.0f));
    case Upgrade::stout_heart: {
        const float most = caver.maxHealth + tuning.stoutHeartHealth;
        const float health =
            std::min(most, caver.health + tuning.stoutHeartHealth);
        return Change{healthText(caver.health, caver.maxHealth),
                      healthText(health, most)};
    }
    case Upgrade::lodestone:
        return between(tuning.gatherRange + tuning.lodestoneRange * levels,
                       tuning.gatherRange +
                           tuning.lodestoneRange * (levels + 1.0f));
    case Upgrade::hot_wick:
        return between(tuning.hotWickBurn * levels,
                       tuning.hotWickBurn * (levels + 1.0f));
    case Upgrade::backswing:
        return between(levels > 0.0f ? 2.0f : 1.0f, 2.0f);
    case Upgrade::second_wind: {
        const float aMinute =
            tuning.secondWindHealth / tuning.secondWindSeconds * 60.0f;
        return between(aMinute * levels, aMinute * (levels + 1.0f));
    }
    case Upgrade::field_dressing: {
        const float health = std::min(
            caver.maxHealth, caver.health + tuning.fieldDressingHealth);
        return Change{healthText(caver.health, caver.maxHealth),
                      healthText(health, caver.maxHealth)};
    }
    }
    return Change{};
}

// Writes a number as a card shows it, to two decimal places at most.
std::string numberText(float value) {
    char text[32];
    std::snprintf(text, sizeof text, "%.2f", static_cast<double>(value));
    std::string written = text;
    while (!written.empty() && written.back() == '0') {
        written.pop_back();
    }
    if (!written.empty() && written.back() == '.') {
        written.pop_back();
    }
    return written == "-0" ? "0" : written;
}

} // namespace cards
