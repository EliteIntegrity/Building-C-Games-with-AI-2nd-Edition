// The upgrades a caver can choose between, and what each one does.
#pragma once

#include <array>
#include <cstdint>

// Every upgrade, in the same order as the table in upgrades.cpp.
enum class Up : uint8_t {
    QuickHands,
    HeavyPick,
    BrightLamp,
    WideSwing,
    LongHaft,
    LightBoots,
    StoutHeart,
    Lodestone,
    HotWick,
    Backswing,
    SecondWind,
    Bandage,
    Count
};

// How many upgrades there are.
inline constexpr int kUpCount = static_cast<int>(Up::Count);

// The level of every upgrade, 0 for one not taken yet.
using UpLevels = std::array<int, kUpCount>;

// What a card says about an upgrade, and how often it can be taken.
struct UpInfo {
    const char* name;
    const char* text;
    int maxLevel;  // 0 for one that can be taken any number of times
    int weight;    // how often it's offered; 0 for the stand-in
};

// Returns what the card says about an upgrade, and its limits.
const UpInfo& upInfo(Up up);

// The caver's abilities, worked out from the upgrades taken so far.
struct Stats {
    float swingEvery = 1.05f;  // seconds between swings
    float damage = 12.0f;      // health each swing takes off a creature
    float reach = 32.0f;       // how far the pick reaches, in pixels
    float arc = 2.09f;         // how wide each swing sweeps, in radians
    float lampBonus = 0.0f;    // extra reach for the light, in pixels
    float speed = 68.0f;       // walking speed, in pixels a second
    float magnet = 30.0f;      // how near sparks must be to fly to you
    float burn = 0.0f;         // damage a second to creatures near the lamp
    float regen = 0.0f;        // health healed each second
    float maxHealth = 50.0f;   // the most health the caver can have
    bool backswing = false;    // whether a second swing follows, behind
};

// Works out the caver's abilities from the level of every upgrade.
Stats statsFor(const UpLevels& levels);
