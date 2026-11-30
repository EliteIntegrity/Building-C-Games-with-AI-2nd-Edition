// Every number the design gives, in one struct whose defaults are the
// design's values, each beside the design's words. Because it's a struct,
// the balance tool can try changed copies side by side, without a rebuild.
// A number marked "(the prototype's)" isn't in the design, and comes from
// the prototype on the `prototype` branch, which played well with it.
#pragma once

#include <array>
#include <cstdint>

#include "rules/world.h"

// The design's numbers, which the rules take from here rather than from
// figures written into their own code.
struct Tuning {
    // A run ---------------------------------------------------------------

    // "A run lasts ten minutes." "At 10:00 the dark draws back, and the run
    // is won."
    float runSeconds = 600.0f;

    // "The flame flares up over 1.1 seconds, overshooting a little before
    // it settles, and the clock starts."
    float lightingSeconds = 1.1f;

    // The chamber ---------------------------------------------------------

    // "It's a round cave about 2,100 pixels across, a little over three
    // screens wide, and its wall wanders in and out": how far the wall
    // stands from the middle before it wanders, half of 2,100, and the
    // waves it wanders by (the prototype's). There are wallWaves of them,
    // and the first rises and falls by wallWaveLowest to wallWaveHighest
    // pixels. Each later wave rises and falls by less, its height divided
    // by 1 + wallWaveFade for each wave before it.
    float chamberRadius = 1050.0f;
    int32_t wallWaves = 5;
    float wallWaveLowest = 20.0f;
    float wallWaveHighest = 64.0f;
    float wallWaveFade = 0.45f;

    // "It holds 48 stalagmites, from 7 to 28 pixels in radius, which block
    // the way." Most are small and a few are big (the prototype's):
    // bigStalagmiteShare of them are from bigStalagmiteSmallest to the
    // largest, and the rest from the smallest to smallStalagmiteLargest.
    int32_t stalagmiteCount = 48;
    float stalagmiteSmallest = 7.0f;
    float stalagmiteLargest = 28.0f;
    float bigStalagmiteShare = 0.18f;
    float smallStalagmiteLargest = 14.0f;
    float bigStalagmiteSmallest = 18.0f;

    // "None stands within 120 pixels of the middle, where you start."
    float middleClear = 120.0f;

    // The floor the stalagmites leave open, so that the caver can walk
    // between any two of them, and between any of them and the wall (the
    // prototype's): the least gap between two stalagmites' edges, and
    // between a stalagmite's edge and the wall.
    float stalagmiteGap = 56.0f;
    float wallGap = 36.0f;

    // "Two cavers of the lost expedition, whose chalk marks Wickdown
    // follows, lie somewhere on the chamber floor beside their cold lamps."
    int32_t lostCaverCount = 2;

    // "The two lost cavers lie between 260 and 760 pixels from the
    // middle", each with this much open floor around its middle, clear of
    // every stalagmite and the wall (the prototype's for a stalagmite,
    // though it kept 30 from the wall).
    float lostNearest = 260.0f;
    float lostFarthest = 760.0f;
    float lostRoom = 24.0f;

    // So that each lost caver's lamp is a find of its own, the two lie at
    // least this far apart, middle to middle: twice the light's reach at
    // the start, a number of neither the design nor the prototype. When the
    // caver stands by one to take its oil, the other lies far beyond the
    // light, and taking that oil too needs a walk of its own, of at least
    // 252 pixels.
    float lostApart = 300.0f;

    // How many times the chamber's stalagmites, all told, and each lost
    // caver may be drawn before the layout gives up, so that numbers that
    // can't all fit can't hang a run (the prototype's for the
    // stalagmites). The design's numbers fit with draws to spare.
    int32_t layoutTries = 600;

    // The caver -----------------------------------------------------------

    // "Health: 50, the same as Wickdown's caver."
    float caverHealth = 50.0f;

    // "Walking: 68 pixels a second, in any direction."
    float walkSpeed = 68.0f;

    // "The caver picks up speed and slows down quickly, but not at once":
    // the rate at which its speed closes on the speed it's steered at, as
    // decay and approach in base/easing.h take it. (The prototype's.)
    float walkEase = 18.0f;

    // "Size: 6 pixels from the middle to the edge."
    float caverSize = 6.0f;

    // "A creature that touches you takes its damage off your health and
    // knocks you back": the speed of that shove (the prototype's) and the
    // rate at which it dies away (the prototype's).
    float caverKnock = 110.0f;
    float caverKnockFade = 10.0f;

    // "For 0.8 seconds after that, nothing else can hurt you."
    float safeSeconds = 0.8f;

    // The pick -------------------------------------------------------------

    // "Swings every 1.05 seconds", "Reach 32 pixels", "Arc 120 degrees",
    // "Damage 12".
    float swingSeconds = 1.05f;
    float pickReach = 32.0f;
    float pickArcDegrees = 120.0f;
    float pickDamage = 12.0f;

    // "A swing hits ... anything within 3 pixels of touching the caver,
    // whichever way it is."
    float touchingGap = 3.0f;

    // "Backswing: Each swing is followed, 0.16 seconds later, by one behind
    // you."
    float backswingSeconds = 0.16f;

    // The lamp ---------------------------------------------------------------

    // "On the title, the lamp is turned down to 46 pixels."
    float lampTitleReach = 46.0f;

    // "Its reach starts at 150 pixels and falls steadily to 48 at 10:00."
    float lampStartReach = 150.0f;
    float lampEndReach = 48.0f;

    // "It flares 40 pixels wider when you go up a level, fading over about
    // a second."
    float flareReach = 40.0f;
    float flareSeconds = 1.0f;

    // "It dips by up to 6% when you're hit", fading over this long. (The
    // time is the prototype's.)
    float dipShare = 0.06f;
    float dipSeconds = 0.45f;

    // "The heart of the light is its inner half": the share of the reach
    // within which Hot Wick burns.
    float heartShare = 0.5f;

    // "The lost cavers' lamps still hold a little oil. Walk up to one of
    // the lost cavers, and you take it: your light reaches 20 pixels
    // farther for the rest of the run." The caver has walked up to one
    // when its middle is within oilReach of the lost caver's (the
    // prototype's).
    float oilReach = 24.0f;
    float oilLight = 20.0f;

    // "When the caver falls, the lamp rolls away and goes out over 2.6
    // seconds."
    float lampOutSeconds = 2.6f;

    // "When the run is won, the light swells 90 pixels wider over 2
    // seconds."
    float winSwellReach = 90.0f;
    float winSwellSeconds = 2.0f;

    // The creatures --------------------------------------------------------

    // "No more than 300 creatures are out at once": the crawlers and the
    // Drip Bats together.
    int32_t mostCreatures = 300;

    // "Every creature comes out of the dark just beyond the edge of the
    // light: a crawler 14 to 70 pixels past it."
    float crawlerNearest = 14.0f;
    float crawlerFarthest = 70.0f;

    // A creature never comes out inside a stalagmite or the wall: a spot
    // that would put it there is drawn again, up to this many draws in all
    // (the prototype's).
    int32_t spotTries = 12;

    // "Half the time, a caver on the move meets them coming the other way,
    // so running off into the dark is no escape." A caver is on the move
    // above this speed (the prototype's), and those that meet it come out
    // within this many degrees of the way it's walking (the prototype's,
    // a radian either side).
    float headOnShare = 0.5f;
    float movingSpeed = 20.0f;
    float headOnDegrees = 57.3f;

    // "A creature left more than 240 pixels beyond the light's edge comes
    // back out of the dark near you, a few at a time": at most this many
    // in a step (the prototype's 4 a frame, at 60 frames a second).
    float returnBeyond = 240.0f;
    int32_t returnsPerStep = 2;

    // "They come out at 0.8 + 0.34m + 0.022m² a second, where m is the
    // minutes played."
    float crawlerRate = 0.8f;
    float crawlerRateGrowth = 0.34f;
    float crawlerRateCurve = 0.022f;

    // "From 9:00, crawlers come out a quarter faster."
    float lastMinuteSeconds = 540.0f;
    float lastMinuteRate = 1.25f;

    // The Pale Crawler: "Size 5", "Health 9, +2 a minute", "Speed 30, +1.4
    // a minute", "Damage 4, +0.3 a minute", "Knocked back by a hit 120",
    // "Sparks 1".
    float paleSize = 5.0f;
    float paleHealth = 9.0f;
    float paleHealthGrowth = 2.0f;
    float paleSpeed = 30.0f;
    float paleSpeedGrowth = 1.4f;
    float paleDamage = 4.0f;
    float paleDamageGrowth = 0.3f;
    float paleKnock = 120.0f;
    int32_t paleSparks = 1;

    // "Each one is a little faster or slower than the next, from 0.9 to
    // 1.12 times its speed."
    float slowestShare = 0.9f;
    float fastestShare = 1.12f;

    // "Crawlers hurry through the dark at 1.35 times their speed, and creep
    // at 0.8 times it in the light."
    float darkPace = 1.35f;
    float lightPace = 0.8f;

    // The rate at which a crawler's walking closes on the way it wants to
    // go (the prototype's).
    float crawlerEase = 5.0f;

    // "It comes straight for you, turning aside around stalagmites": a
    // stalagmite is in a crawler's way when its middle lies ahead, no more
    // than turnAhead pixels past touching, and the crawler going straight
    // on would pass within turnSide pixels of touching it. The crawler then
    // heads turnShare of a pixel aside, away from it, for each pixel ahead
    // (all three the prototype's).
    float turnAhead = 28.0f;
    float turnSide = 3.0f;
    float turnShare = 1.4f;

    // "'Knocked back' is the speed of the shove a hit gives, which dies
    // away in a fraction of a second": the rate at which it dies away (the
    // prototype's).
    float knockFade = 9.0f;

    // "Crawlers crowd around you instead of climbing over each other": two
    // crawlers keep their middles this share of their two sizes apart (the
    // prototype's).
    float crowdShare = 0.9f;

    // "Every creature flees into the dark and is gone": they flee at this
    // share of their speed (the prototype's), and they're gone once this
    // far beyond the light's edge (the prototype's).
    float fleeShare = 2.5f;
    float goneBeyond = 150.0f;

    // The Elder Crawler: "Elders appear from 3:30. Their share of the
    // crawlers rises evenly to 8%, about 1 in 12, by 7:30." "Size 8.5",
    // "Health 4.5 times a crawler's", "Speed 0.7 times a crawler's",
    // "Damage 1.3 times a crawler's", "Knocked back by a hit 45", "Sparks
    // 5".
    float elderSeconds = 210.0f;
    float elderFullSeconds = 450.0f;
    float elderShare = 0.08f;
    float elderSize = 8.5f;
    float elderHealthShare = 4.5f;
    float elderSpeedShare = 0.7f;
    float elderDamageShare = 1.3f;
    float elderKnock = 45.0f;
    int32_t elderSparks = 5;

    // The rings -------------------------------------------------------------

    // "At 2:30, 5:00, 7:30 and 9:00, crawlers come out all around you at
    // once, just beyond the light: 10 of them, then 16, 22 and 28." A ring
    // whose count is 0 doesn't come, so a test can turn the rings off.
    std::array<float, 4> ringSeconds{150.0f, 300.0f, 450.0f, 540.0f};
    std::array<int32_t, 4> ringCrawlers{10, 16, 22, 28};

    // Where a ring's crawlers gather: from ringNearest to ringFarthest
    // pixels past the light's edge (the prototype's), inside the design's
    // "a crawler 14 to 70 pixels past it", evenly round the caver, each
    // nudged round by up to ringNudgeDegrees either way (the prototype's,
    // 0.05 radians).
    float ringNearest = 34.0f;
    float ringFarthest = 44.0f;
    float ringNudgeDegrees = 2.9f;

    // "They wait for 1.6 to 2 seconds, a ring of eyes in the dark, and then
    // rush in together": one wait, drawn for the whole ring.
    float ringWaitShortest = 1.6f;
    float ringWaitLongest = 2.0f;

    // The Drip Bat ----------------------------------------------------------

    // "The first pair of Drip Bats comes at 0:45."
    float firstPairSeconds = 45.0f;

    // "How many: no more than 2 are out at once at first, then 4 from 3:00,
    // 6 from 6:00 and 8 from 8:00": from each time in batLimitSeconds, the
    // number beside it in mostBats. With every one of them 0, no bats come,
    // so a test can turn the bats off.
    std::array<float, 4> batLimitSeconds{0.0f, 180.0f, 360.0f, 480.0f};
    std::array<int32_t, 4> mostBats{2, 4, 6, 8};

    // "A new pair comes whenever there's room for one, but never sooner than
    // 15 seconds after the last pair."
    float pairGapSeconds = 15.0f;

    // "Every creature comes out of the dark just beyond the edge of the
    // light: ... a bat 40 to 120."
    float batNearest = 40.0f;
    float batFarthest = 120.0f;

    // The Drip Bat: "Size 4", "Health 6, +1 a minute", "Speed 60, +2 a
    // minute; swoops at 180, +5 a minute", "Damage 5, +0.3 a minute, only
    // when it swoops", "Knocked back by a hit 160", "Sparks 1".
    float batSize = 4.0f;
    float batHealth = 6.0f;
    float batHealthGrowth = 1.0f;
    float batSpeed = 60.0f;
    float batSpeedGrowth = 2.0f;
    float batSwoopSpeed = 180.0f;
    float batSwoopSpeedGrowth = 5.0f;
    float batDamage = 5.0f;
    float batDamageGrowth = 0.3f;
    float batKnock = 160.0f;
    int32_t batSparks = 1;

    // "Circling: a bat stays 10 to 40 pixels beyond the light's edge, but
    // never more than 160 from you, so it's always on the screen. It weaves
    // in and out": from circleNearest to circleFarthest and back once every
    // weaveSeconds, a number of neither the design nor the prototype.
    float circleNearest = 10.0f;
    float circleFarthest = 40.0f;
    float circleMost = 160.0f;
    float weaveSeconds = 3.0f;

    // "Each one circles for 2 to 4 seconds between its own swoops."
    float circlingShortest = 2.0f;
    float circlingLongest = 4.0f;

    // "The tell: when a bat's turn comes, it stops in the air for 0.6
    // seconds, beating its wings hard."
    float tellSeconds = 0.6f;

    // "The swoop: then it swoops in a straight line, through the spot where
    // you stood as it began, and on for 20 pixels past it."
    float swoopPast = 20.0f;

    // "Spent: after a swoop, whether it hit or missed, the bat flutters low
    // and slow, at 15 pixels a second, for 1 second."
    float spentSpeed = 15.0f;
    float spentSeconds = 1.0f;

    // Sparks and levels ----------------------------------------------------

    // "A spark within 30 pixels of you flies to you, faster and faster, and
    // it's gathered when it reaches you."
    float gatherRange = 30.0f;

    // How a spark flies: it starts at this speed and gains this much speed
    // each second, and its course closes on the caver at this rate (all
    // three the prototype's).
    float flyStartSpeed = 120.0f;
    float flySpeedGain = 700.0f;
    float flySteer = 9.0f;

    // "Every kill drops a spark where the creature fell, flung a little
    // way": flung at a speed from the first of these to the second, which
    // dies away at the third, as a rate (all three the prototype's).
    float flingSlowest = 20.0f;
    float flingFastest = 50.0f;
    float flingFade = 4.0f;

    // "A spark that isn't gathered sputters for 6 seconds and goes out, 45
    // seconds after it fell."
    float sparkSeconds = 45.0f;
    float sputterSeconds = 6.0f;

    // "Going from level L to the next takes 5 + 3(L − 1) + (L − 1)²/4
    // sparks, rounded down."
    float levelSparks = 5.0f;
    float levelSparksGrowth = 3.0f;
    float levelSparksCurve = 0.25f;

    // Upgrades -------------------------------------------------------------

    // "Quick Hands: The time between swings is multiplied by 0.85."
    float quickHandsShare = 0.85f;
    // "Heavy Pick: Swings deal 3.6 more damage, 30% of the starting 12."
    float heavyPickDamage = 3.6f;
    // "Bright Lamp: The light reaches 20 pixels farther."
    float brightLampReach = 20.0f;
    // "Wide Swing: The arc is 120 degrees wider, making a full circle at
    // level 2."
    float wideSwingDegrees = 120.0f;
    // "Long Haft: The pick reaches 4.8 pixels farther, 15% of the starting
    // 32."
    float longHaftReach = 4.8f;
    // "Light Boots: You walk 6.8 pixels a second faster, 10% of the
    // starting 68."
    float lightBootsSpeed = 6.8f;
    // "Stout Heart: Your health can go 10 higher, and you heal 10 now."
    float stoutHeartHealth = 10.0f;
    // "Lodestone: Sparks fly to you from 15 pixels farther, half the
    // starting 30."
    float lodestoneRange = 15.0f;
    // "Hot Wick: Creatures in the heart of the light lose 5 health a
    // second."
    float hotWickBurn = 5.0f;
    // "Second Wind: You heal 1 health every 4 seconds."
    float secondWindHealth = 1.0f;
    float secondWindSeconds = 4.0f;
    // "Field Dressing: You heal 20 now."
    float fieldDressingHealth = 20.0f;

    // "Most levels", by the upgrade's place in Upgrade. Field Dressing's 0
    // means "Any number".
    std::array<int32_t, kUpgradeCount> mostLevels{5, 5, 5, 2, 4, 4,
                                                  5, 4, 4, 1, 3, 0};

    // "How often", by the upgrade's place in Upgrade. Field Dressing's 0
    // means "Only as a stand-in".
    std::array<int32_t, kUpgradeCount> howOften{3, 3, 3, 2, 2, 2,
                                                2, 2, 2, 1, 2, 0};

    // "While your health is below 35%, the third card is always Field
    // Dressing."
    float lowHealthShare = 0.35f;

    // "When the run goes on, nothing can hurt you for 0.5 seconds."
    float afterCardSafeSeconds = 0.5f;
};
