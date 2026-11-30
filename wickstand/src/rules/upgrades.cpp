// The upgrades: what their levels make of the caver, its pick and its
// lamp, the weighted offer of three cards, and taking one.
#include <algorithm>
#include <cstddef>
#include <tuple>

#include "base/angles.h"
#include "rules/measures.h"
#include "rules/systems.h"

namespace {

// How many cards an offer holds.
constexpr int32_t kCards = static_cast<int32_t>(std::tuple_size_v<Offer>);

// Says whether an upgrade can be drawn for a place in an offer: it comes up
// by itself, it isn't on an earlier card, and it isn't at its most levels.
bool drawable(const World& world, const Tuning& tuning, const Offer& offer,
              int32_t place, int32_t upgrade) {
    auto index = static_cast<size_t>(upgrade);
    if (tuning.howOften[index] <= 0) {
        return false;
    }
    for (int32_t earlier = 0; earlier < place; ++earlier) {
        if (offer[static_cast<size_t>(earlier)] ==
            static_cast<Upgrade>(upgrade)) {
            return false;
        }
    }
    int32_t most = tuning.mostLevels[index];
    return most <= 0 || world.upgrades[index] < most;
}

} // namespace

// Works out the stats from the upgrades taken.
Stats statsFor(const World& world, const Tuning& tuning) {
    // Returns the levels taken of an upgrade, as a fraction to scale by.
    auto levels = [&world](Upgrade upgrade) {
        return static_cast<float>(levelIn(world, upgrade));
    };
    Stats stats;
    stats.swingSeconds = tuning.swingSeconds;
    for (int32_t i = 0; i < levelIn(world, Upgrade::quick_hands); ++i) {
        stats.swingSeconds *= tuning.quickHandsShare;
    }
    stats.damage = tuning.pickDamage +
                   tuning.heavyPickDamage * levels(Upgrade::heavy_pick);
    stats.reach =
        tuning.pickReach + tuning.longHaftReach * levels(Upgrade::long_haft);
    stats.arc = std::min(
        kTau, radians(tuning.pickArcDegrees +
                      tuning.wideSwingDegrees * levels(Upgrade::wide_swing)));
    stats.walkSpeed = tuning.walkSpeed +
                      tuning.lightBootsSpeed * levels(Upgrade::light_boots);
    stats.gatherRange = tuning.gatherRange +
                        tuning.lodestoneRange * levels(Upgrade::lodestone);
    stats.lampBonus =
        tuning.brightLampReach * levels(Upgrade::bright_lamp);
    stats.burn = tuning.hotWickBurn * levels(Upgrade::hot_wick);
    stats.heal = tuning.secondWindHealth / tuning.secondWindSeconds *
                 levels(Upgrade::second_wind);
    stats.backswing = levelIn(world, Upgrade::backswing) > 0;
    return stats;
}

// Draws an offer of three cards, each in turn by the weights, with Field
// Dressing in every place the upgrades left can't fill, and always third
// while the caver's health is low.
Offer drawOffer(const World& world, const Tuning& tuning, Rng& play) {
    Offer offer{};
    offer.fill(Upgrade::field_dressing);
    const Caver& caver = world.caver;
    bool low = caver.health < tuning.lowHealthShare * caver.maxHealth;
    int32_t places = low ? kCards - 1 : kCards;
    for (int32_t place = 0; place < places; ++place) {
        int32_t total = 0;
        for (int32_t u = 0; u < kUpgradeCount; ++u) {
            if (drawable(world, tuning, offer, place, u)) {
                total += tuning.howOften[static_cast<size_t>(u)];
            }
        }
        if (total <= 0) {
            break;
        }
        int32_t roll = play.between(0, total - 1);
        for (int32_t u = 0; u < kUpgradeCount; ++u) {
            if (!drawable(world, tuning, offer, place, u)) {
                continue;
            }
            roll -= tuning.howOften[static_cast<size_t>(u)];
            if (roll < 0) {
                offer[static_cast<size_t>(place)] = static_cast<Upgrade>(u);
                break;
            }
        }
    }
    return offer;
}

// Takes a card from the waiting offer, pays for its level, and draws the
// next offer if more levels are owed.
void takeCard(World& world, const Tuning& tuning, Rng& play,
              int32_t place) {
    Level& level = world.level;
    if (!level.offer || place < 0 || place >= kCards) {
        return;
    }
    raiseUpgrade(world, tuning, (*level.offer)[static_cast<size_t>(place)]);

    level.owed = std::max(0, level.owed - 1);
    if (level.owed > 0) {
        level.offer = drawOffer(world, tuning, play);
    } else {
        level.offer.reset();
        Caver& caver = world.caver;
        caver.safe =
            std::max(caver.safe, stepsIn(tuning.afterCardSafeSeconds));
    }
}
