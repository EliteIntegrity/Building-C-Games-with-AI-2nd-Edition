// Every word the player reads, in one file, so that one test can check
// them all and anyone changing the wording finds it in one place. The dev
// screen's words, for us rather than the player, are here too, at the end.
#pragma once

#include <array>

#include "rules/world.h"

// The game's name, on its window and its title.
inline constexpr char kGameName[] = "Wickstand";

// The line beneath the game's name on the title.
inline constexpr char kTagline[] = "Ten minutes in the dark";

// The line on the title that says how to begin a run.
inline constexpr char kPressAnyKey[] = "Press any key to light your lamp";

// The line that takes its place where no sound may play until a key or a
// button is pressed, as in a browser, until the first press, which starts
// the sound and does nothing more.
inline constexpr char kPressForSound[] = "Press any key to hear the cave";

// The short lines on the title that say how to play.
inline constexpr std::array<const char*, 3> kHowToPlay{
    "WASD or the arrow keys to walk. Your pick swings on its own.",
    "Keep moving, gather sparks, and step aside when a bat hangs still.",
    "Esc or P pauses, and M turns the sound off or on.",
};

// What the title and the run's end call the best time, before it, such as
// "Best time 4:07", and the runs won, before how many.
inline constexpr char kBestTime[] = "Best time";
inline constexpr char kRunsWon[] = "Runs won";

// What the run's end says in place of the best time when the run has just
// set it.
inline constexpr char kNewBest[] = "A new best!";

// The line that says how to begin a new run, once one has ended, and the
// one for where the game can quit, as on Windows, where Esc quits.
inline constexpr char kGoAgain[] = "Press Enter to go again";
inline constexpr char kGoAgainOrQuit[] =
    "Press Enter to go again, or Esc to quit";

// The pause screen's heading, what it calls the upgrades taken so far, and
// what it says when none have been.
inline constexpr char kPaused[] = "Paused";
inline constexpr char kUpgradesTaken[] = "Your upgrades";
inline constexpr char kNoUpgrades[] = "No upgrades yet";

// The line on the pause screen that says how to go on, start again or
// quit, and the one for the browser, where nothing quits.
inline constexpr char kPauseKeys[] =
    "Enter or P goes on, R starts again and Esc quits";
inline constexpr char kPauseKeysNoQuit[] =
    "Enter or P goes on, and R starts again";

// The notes at the foot of the view that answer M.
inline constexpr char kSoundOff[] = "Sound off";
inline constexpr char kSoundOn[] = "Sound on";

// What the level is called beside the spark bar, before its number.
inline constexpr char kLevelMark[] = "LV";

// The banner when the caver takes a lost caver's oil.
inline constexpr char kOilTaken[] = "Someone else's lamp. You take its oil.";

// The banner when the first pair of Drip Bats of a run comes out of the
// dark.
inline constexpr char kFirstPair[] =
    "Drip Bats. Step aside when one hangs still.";

// The banner when a ring of crawlers comes out all round the caver, and the
// one for the last ring, which begins the last minute.
inline constexpr char kRing[] = "They come from every side";
inline constexpr char kLastRing[] = "The last minute";

// The banner when ten minutes have passed and the run is won.
inline constexpr char kWinBanner[] = "The dark draws back.";

// The heading at a run's end, after a fall and after a win.
inline constexpr char kFellHeading[] = "The dark takes you";
inline constexpr char kWonHeading[] = "Your wick still burns";

// The line beneath the heading after a fall, before how long the caver
// lasted, such as "You lasted 4:07.", and the line after a win.
inline constexpr char kLasted[] = "You lasted";
inline constexpr char kHeldTenMinutes[] =
    "You held the dark back for ten minutes.";

// The tally at a run's end, each before its number: the Pale Crawlers,
// Elder Crawlers and Drip Bats felled, the sparks gathered and the level
// reached.
inline constexpr char kTallyPale[] = "Pale Crawlers";
inline constexpr char kTallyElder[] = "Elder Crawlers";
inline constexpr char kTallyBats[] = "Drip Bats";
inline constexpr char kTallySparks[] = "Sparks gathered";
inline constexpr char kTallyLevel[] = "Level reached";

// The heading over the cards, and the line beneath it.
inline constexpr char kLevelUp[] = "Level up";
inline constexpr char kChooseOne[] = "Choose one";

// The line beneath the cards that says how to choose one.
inline constexpr char kHowToChoose[] =
    "Press 1, 2 or 3, or use the arrows and Enter, or click";

// What a card says when its upgrade hasn't been taken yet.
inline constexpr char kNewUpgrade[] = "New";

// Each upgrade's name, by its place in Upgrade.
inline constexpr std::array<const char*, kUpgradeCount> kUpgradeNames{
    "Quick Hands", "Heavy Pick",  "Bright Lamp", "Wide Swing",
    "Long Haft",   "Light Boots", "Stout Heart", "Lodestone",
    "Hot Wick",    "Backswing",   "Second Wind", "Field Dressing",
};

// What each upgrade does, in a short sentence for its card, by its place
// in Upgrade. Each number in them is the one in rules/tuning.h that it
// describes, as tests/look_words_tests.cpp checks.
inline constexpr std::array<const char*, kUpgradeCount> kUpgradeSentences{
    "15% less time between swings.",
    "Your swings deal 3.6 more damage.",
    "Your light reaches farther into the dark.",
    "Your pick sweeps a wider arc.",
    "Your pick reaches 15% farther.",
    "You walk 10% faster.",
    "Your health can go 10 higher, and you heal 10.",
    "Sparks fly to you from farther away.",
    "Creatures in the heart of your light burn.",
    "Each swing is followed by one behind you.",
    "You heal 1 health every 4 seconds.",
    "You heal 20 health now.",
};

// What each upgrade's card measures, by its place in Upgrade, above what
// that number is now and what it will be if the card is taken, such as
// "12 > 15.6", which look/cards.h works out.
inline constexpr std::array<const char*, kUpgradeCount> kUpgradeMeasures{
    "Seconds between swings", "Damage a swing",
    "Your light's reach",     "Degrees a swing sweeps",
    "Your pick's reach",      "Your walking speed",
    "Your health",            "Your reach for sparks",
    "Health lost a second",   "Swings each time",
    "Healing a minute",       "Your health",
};

// What stands between what a card's number is now and what it will be.
inline constexpr char kBecomes[] = ">";

// What the title calls the game's version, small in its corner, before
// it, as in "Version 0.6.0".
inline constexpr char kVersionWord[] = "Version";

// What the title says when the last session ended on an error the game
// didn't expect, before where its crash log is now, such as
// %APPDATA%/Wickstand/Wickstand/crash-1.txt.
inline constexpr char kCrashTold[] =
    "Last time the game stopped on an error. Its log is";

// The dev screen, for us rather than the player -------------------------

// The dev screen's heading.
inline constexpr char kDevHeading[] = "Dev screen";

// What the dev screen calls the run's seed, the steps it has taken, the
// time on its clock and its fingerprint, before each one.
inline constexpr char kDevSeed[] = "Seed";
inline constexpr char kDevStep[] = "Step";
inline constexpr char kDevTime[] = "Time";
inline constexpr char kDevFingerprint[] = "Fingerprint";

// What it calls the crawlers, the bats and the sparks that are out, before
// how many there are.
inline constexpr char kDevCrawlers[] = "Crawlers";
inline constexpr char kDevBats[] = "Bats";
inline constexpr char kDevSparks[] = "Sparks";

// Its lines, each before what it's set to, but the last: the health it
// sets, the upgrade it gives and the time it skips to, and saving.
inline constexpr char kDevSetHealth[] = "Set health to";
inline constexpr char kDevGive[] = "Give";
inline constexpr char kDevSkipTo[] = "Skip to";
inline constexpr char kDevSave[] = "Save the record so far";

// What it says while its commands don't act on the run.
inline constexpr char kDevOnlyInPlay[] =
    "These work only in play, with no cards up";

// What it says once the record is saved, above the name it went under:
// beside the game, or handed to the player as a download where the game's
// program has no folder of its own, as in a browser. And what it says if
// it couldn't be.
inline constexpr char kDevSavedAs[] = "Saved beside the game as";
inline constexpr char kDevDownloadedAs[] = "Handed to you to download as";
inline constexpr char kDevNotSaved[] = "The record couldn't be saved";

// The two lines at its foot that say how to use it.
inline constexpr char kDevHowToPick[] =
    "Up and Down pick a line, Left and Right change it";
inline constexpr char kDevHowToDo[] =
    "Enter does it, and F1 or Esc puts the screen away";
