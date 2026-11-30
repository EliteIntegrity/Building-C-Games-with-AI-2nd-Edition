// The table of upgrades, and how their levels add up to the caver's stats.
#include "upgrades.h"

#include <cmath>

namespace {

// Every upgrade's card, in the same order as the Up enum.
const UpInfo kUps[kUpCount] = {
    {"Quick Hands", "Your pick swings 15% more often.", 5, 3},
    {"Heavy Pick", "Every swing hits 30% harder.", 5, 3},
    {"Bright Lamp", "Your light reaches farther into the dark.", 5, 3},
    {"Wide Swing", "Your pick sweeps a wider arc. At level 5, a full "
                   "circle.", 5, 2},
    {"Long Haft", "Your pick reaches 15% farther.", 4, 2},
    {"Light Boots", "You walk 10% faster.", 4, 2},
    {"Stout Heart", "10 more health, and heal 10 now.", 5, 2},
    {"Lodestone", "Sparks fly to you from half as far again.", 4, 2},
    {"Hot Wick", "Creatures in the heart of your light scorch.", 4, 2},
    {"Backswing", "Every swing is followed by one behind you.", 1, 1},
    {"Second Wind", "Heal 1 health every 4 seconds.", 3, 2},
    {"Field Dressing", "Heal 20 health.", 0, 0},
};

// Returns the level of one upgrade.
int levelOf(const UpLevels& levels, Up up) {
    return levels[static_cast<int>(up)];
}

} // namespace

// Returns what the card says about an upgrade, and its limits.
const UpInfo& upInfo(Up up) { return kUps[static_cast<int>(up)]; }

// Works out the caver's abilities from the level of every upgrade.
Stats statsFor(const UpLevels& levels) {
    Stats s;
    auto quick = static_cast<float>(levelOf(levels, Up::QuickHands));
    s.swingEvery = 1.05f * std::pow(0.85f, quick);
    s.damage = 12.0f * (1.0f + 0.3f * levelOf(levels, Up::HeavyPick));
    s.lampBonus = 20.0f * levelOf(levels, Up::BrightLamp);
    // 120 degrees to start, and 48 more a level, up to a full circle.
    s.arc = 2.0944f + 0.8378f * levelOf(levels, Up::WideSwing);
    s.reach = 32.0f * (1.0f + 0.15f * levelOf(levels, Up::LongHaft));
    s.speed = 68.0f * (1.0f + 0.1f * levelOf(levels, Up::LightBoots));
    s.maxHealth = 50.0f + 10.0f * levelOf(levels, Up::StoutHeart);
    s.magnet = 30.0f * (1.0f + 0.5f * levelOf(levels, Up::Lodestone));
    s.burn = 5.0f * levelOf(levels, Up::HotWick);
    s.backswing = levelOf(levels, Up::Backswing) > 0;
    s.regen = 0.25f * levelOf(levels, Up::SecondWind);
    return s;
}
