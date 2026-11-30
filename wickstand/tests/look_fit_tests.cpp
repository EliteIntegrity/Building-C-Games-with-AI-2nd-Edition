// Tests that every word the look draws is in the game's own font and fits
// its place: the banners across the view at twice the size, the title's
// lines, the end's, clear of the scene there, the cards' names, sentences
// and numbers inside their cards, the upgrades taken inside their columns
// on the pause screen, beneath the cards and at the run's end, the HUD's
// counts beside their bars, and the dev screen's lines inside its panel.
// They measure with the art's font and the look's own places, in
// look/fit.h, which the look draws with.
#include <doctest/doctest.h>

#include <algorithm>
#include <cstddef>
#include <string>
#include <vector>

#include "art/art.h"
#include "flow/layout.h"
#include "flow/shown.h"
#include "look/cards.h"
#include "look/fit.h"
#include "look/words.h"
#include "rules/systems.h"
#include "rules/tuning.h"
#include "rules/world.h"

namespace {

// Every word the player reads, and the dev screen's, but each card's.
std::vector<std::string> everyLine() {
    std::vector<std::string> lines = {
        kGameName, kTagline, kPressAnyKey, kPressForSound, kGoAgain,
        kGoAgainOrQuit, kLevelMark, kBecomes, kOilTaken,
        kFirstPair, kRing, kLastRing, kWinBanner, kFellHeading, kWonHeading,
        kLasted, kHeldTenMinutes, kTallyPale, kTallyElder, kTallyBats,
        kTallySparks, kTallyLevel, kLevelUp, kChooseOne, kHowToChoose,
        kNewUpgrade, kBestTime, kRunsWon, kNewBest, kPaused,
        kUpgradesTaken, kNoUpgrades, kPauseKeys, kPauseKeysNoQuit, kSoundOff,
        kSoundOn, kDevHeading, kDevSeed, kDevStep, kDevTime,
        kDevFingerprint, kDevCrawlers, kDevBats, kDevSparks, kDevSetHealth,
        kDevGive, kDevSkipTo, kDevSave, kDevOnlyInPlay, kDevSavedAs,
        kDevDownloadedAs, kDevNotSaved, kDevHowToPick, kDevHowToDo,
        kVersionWord, kCrashTold, fit::versionLine(),
    };
    for (const char* line : kHowToPlay) {
        lines.push_back(line);
    }
    for (const std::string& line :
         fit::crashLines("%APPDATA%/Wickstand/Wickstand/crash-1.txt")) {
        lines.push_back(line);
    }
    return lines;
}

// Returns worlds in which an upgrade's card shows its widest numbers: with
// each level of it taken that a card can offer, at the run's start and its
// end, with no lost caver's oil taken and with both, and with the caver's
// health full and at 1, out of its most with every Stout Heart taken, or
// with as many as the card's levels when it's Stout Heart's own.
std::vector<World> widestWorlds(const Tuning& tuning, Upgrade upgrade) {
    const auto index = static_cast<size_t>(upgrade);
    const int32_t stoutMost =
        tuning.mostLevels[static_cast<size_t>(Upgrade::stout_heart)];
    // Field Dressing has no most, so take it up to 9 times.
    const int32_t most =
        tuning.mostLevels[index] > 0 ? tuning.mostLevels[index] : 9;
    std::vector<World> worlds;
    for (int32_t levels = 0; levels < most; ++levels) {
        for (int32_t clock : {0, 600 * kStepsPerSecond}) {
            for (bool oil : {false, true}) {
                for (bool full : {false, true}) {
                    World world = startingWorld(tuning);
                    world.clock = clock;
                    world.upgrades[index] = levels;
                    world.chamber.lostCavers.resize(2);
                    for (LostCaver& lost : world.chamber.lostCavers) {
                        lost.oilTaken = oil;
                    }
                    const int32_t stouts =
                        upgrade == Upgrade::stout_heart ? levels : stoutMost;
                    world.caver.maxHealth =
                        tuning.caverHealth +
                        tuning.stoutHeartHealth * static_cast<float>(stouts);
                    world.caver.health = full ? world.caver.maxHealth : 1.0f;
                    worlds.push_back(world);
                }
            }
        }
    }
    return worlds;
}

// Says whether every line of a list is no wider than a width at a scale.
bool allFit(const std::vector<std::string>& lines, float width,
            float scale) {
    for (const std::string& line : lines) {
        if (fit::widthOf(line, scale) > width) {
            return false;
        }
    }
    return true;
}

// Returns words without their spaces, so that lines broken at a space and
// after a slash can be checked against the words they were broken from.
std::string withoutSpaces(std::string words) {
    std::erase(words, ' ');
    return words;
}

// Says whether a crash log's lines are a sentence to a line, the place
// after the second's words, as broken at a width, with no word lost.
bool crashLinesWhole(const std::vector<std::string>& lines,
                     const std::string& where) {
    std::string joined;
    for (const std::string& line : lines) {
        joined += line;
    }
    const std::string told = kCrashTold;
    const std::string first = told.substr(0, told.find(". ") + 1);
    return lines.size() >= 2 && lines[0] == first &&
           lines[1].starts_with(told.substr(first.size() + 1)) &&
           withoutSpaces(joined) == withoutSpaces(told + where);
}

} // namespace

TEST_CASE("Every word the look draws has a letter of its own in the font") {
    std::vector<std::string> lines = everyLine();
    for (size_t i = 0; i < kUpgradeNames.size(); ++i) {
        lines.push_back(kUpgradeNames[i]);
        lines.push_back(kUpgradeSentences[i]);
        lines.push_back(kUpgradeMeasures[i]);
    }
    for (const std::string& line : lines) {
        CAPTURE(line);
        for (char c : line) {
            CHECK(hasLetter(c));
        }
    }
}

TEST_CASE("Lines are broken at their spaces to fit a width, and a banner a "
          "sentence to a line") {
    CHECK(fit::wrap("", 100.0f).empty());
    CHECK(fit::wrap("One line", 1000.0f) ==
          std::vector<std::string>{"One line"});
    const float two = fit::widthOf("Two words");
    CHECK(fit::wrap("Two words", two - 1.0f) ==
          std::vector<std::string>{"Two", "words"});
    CHECK(fit::wrap("First. Second one.", fit::widthOf("Second one."), 1.0f,
                    true) == std::vector<std::string>{"First.",
                                                      "Second one."});
    CHECK(fit::widthOf("AB", 2.0f) ==
          static_cast<float>(textWidth("AB")) * 2.0f);
}

TEST_CASE("Each banner fits across the view at twice the size, in two "
          "lines at most") {
    for (const char* banner :
         {kOilTaken, kFirstPair, kRing, kLastRing, kWinBanner}) {
        CAPTURE(std::string(banner));
        const std::vector<std::string> lines = fit::wrap(
            banner, fit::kBannerWidth, fit::kBannerScale, true);
        CHECK(static_cast<int>(lines.size()) <= fit::kBannerLines);
        CHECK(allFit(lines, fit::kBannerWidth, fit::kBannerScale));
    }
}

TEST_CASE("The title's, the cards' and the end's lines fit across the "
          "view") {
    Save best;
    best.bestSeconds = 600;
    best.runsWon = 999;
    std::vector<std::string> lines = {kTagline, kPressAnyKey,
                                      kPressForSound, kGoAgain,
                                      kGoAgainOrQuit, kChooseOne,
                                      kHowToChoose,
                                      kHeldTenMinutes,
                                      std::string(kLasted) + " 9:59.",
                                      fit::bestLine(best), kUpgradesTaken,
                                      kNoUpgrades, kPauseKeys,
                                      kPauseKeysNoQuit, kSoundOff, kSoundOn};
    for (const char* line : kHowToPlay) {
        lines.push_back(line);
    }
    CHECK(allFit(lines, fit::kLineWidth, 1.0f));
    CHECK(allFit({kGameName}, fit::kLineWidth, 4.0f));
    CHECK(allFit({kLevelUp, kPaused}, fit::kLineWidth, fit::kHeadingScale));
    CHECK(allFit({kFellHeading, kWonHeading}, fit::kLineWidth, 2.0f));
    // The tally's names end before its numbers, and the best time's and
    // the runs won's before theirs.
    CHECK(allFit({kTallyPale, kTallyElder, kTallyBats, kTallySparks,
                  kTallyLevel, kRunsWon},
                 2.0f * fit::kTallyHalf - fit::widthOf("999") - 4.0f, 1.0f));
    CHECK(allFit({kBestTime},
                 2.0f * fit::kTallyHalf - fit::widthOf("10:00") - 4.0f,
                 1.0f));
    CHECK(allFit({kNewBest}, 2.0f * fit::kTallyHalf, 1.0f));
}

TEST_CASE("The title's lines stand in its narrow column, as wide as its "
          "widest line on how to play") {
    float widest = 0.0f;
    for (const char* line : kHowToPlay) {
        widest = std::max(widest, fit::widthOf(line));
    }
    CHECK(widest <= fit::kTitleWidth);
    CHECK(widest > fit::kTitleWidth - 8.0f);
    Save best;
    best.bestSeconds = 600;
    best.runsWon = 999;
    CHECK(allFit({kTagline, kPressAnyKey, kPressForSound,
                  fit::bestLine(best), kSoundOff, kSoundOn},
                 fit::kTitleWidth, 1.0f));
    CHECK(allFit({kGameName}, fit::kTitleWidth, 4.0f));
}

TEST_CASE("The title shows the game's version, small in its corner, and "
          "where the last session's crash log is, in two lines in its "
          "column") {
    CHECK(fit::versionLine() == std::string("Version ") + kGameVersion);
    CHECK(allFit({fit::versionLine()}, fit::kVersionWidth, 1.0f));
    // The version ends inside the view, below the lines on how to play,
    // clear of the note at the foot, which is in the middle.
    CHECK(fit::kVersionY > 296.0f + 2.0f * 12.0f + 7.0f);
    CHECK(fit::kVersionY + 7.0f <= kViewHeight);
    CHECK(kViewWidth / 2.0f + fit::widthOf(kSoundOff) / 2.0f <
          fit::kVersionRight - fit::kVersionWidth);
    // The crash log's place, as the app names it in the saves folder the
    // game keeps, takes two lines, "Last time the game stopped on an
    // error." and "Its log is" with the place, each in the title's column.
    const std::string where = "%APPDATA%/Wickstand/Wickstand/crash-99.txt";
    const std::vector<std::string> lines = fit::crashLines(where);
    CHECK(lines.size() == 2);
    CHECK(crashLinesWhole(lines, where));
    CHECK(allFit(lines, fit::kTitleWidth, 1.0f));
    // They stand below the best time's line, which is there once a run has
    // ended, and above the caver, and so above how to light the lamp and
    // the note at the foot, such as "Sound off". Their letters' dark edges,
    // a pixel round each, don't touch.
    const float last = fit::kCrashToldY +
                       fit::kCrashLineGap *
                           static_cast<float>(lines.size() - 1);
    CHECK(fit::kCrashToldY >= 118.0f + 7.0f + 4.0f);
    CHECK(last + 7.0f < kViewHeight / 2.0f - 30.0f);
    CHECK(fit::kCrashLineGap >= 7.0f + 2.0f);
}

TEST_CASE("A crash log's place too wide for the title's column keeps its "
          "two lines, its start and its file's name, and shows a letter the "
          "font lacks as a question mark") {
    const std::string told = kCrashTold;
    const std::string lead = told.substr(told.find(". ") + 2) + " ";
    // A place that fits is shown whole.
    const std::string fits = "C:/Temp/wickstand-save/crash-1.txt";
    CHECK(fit::crashLines(fits).back() == lead + fits);
    // A save folder given by --save-folder can be any length, and keeps
    // its start and its file's name, with "..." in its middle.
    for (const std::string& where :
         {std::string("C:/Users/<user>/Documents/My Games/Wickstand and "
                      "its saves/Kept for a long while/crash-12.txt"),
          "D:/" + std::string(90, 'W') + "/crash-1.txt",
          "D:/" + std::string(400, 'a') + "/" + std::string(30, 'b') +
              "/crash-999.txt"}) {
        CAPTURE(where);
        const std::vector<std::string> lines = fit::crashLines(where);
        REQUIRE(lines.size() == 2u);
        CHECK(allFit(lines, fit::kTitleWidth, 1.0f));
        const std::string& second = lines[1];
        CHECK(second.starts_with(lead + where.substr(0, 3)));
        CHECK(second.ends_with("..." + where.substr(where.rfind('/'))));
        // As much of its start is kept as fits.
        const size_t kept = second.size() - lead.size() - 3 -
                            (where.size() - where.rfind('/'));
        CHECK(second.substr(lead.size(), kept) == where.substr(0, kept));
        CHECK(fit::widthOf(lead + where.substr(0, kept + 1) + "..." +
                           where.substr(where.rfind('/'))) >
              fit::kTitleWidth);
    }
    // A letter the font has no letter for, as beyond ASCII, is a "?".
    const std::vector<std::string> lines =
        fit::crashLines("C:/Users/Zo\xc3\xab/Saves/crash-1.txt");
    CHECK(lines.back() == lead + "C:/Users/Zo?/Saves/crash-1.txt");
}

TEST_CASE("The title's best time and runs won read as minutes and a "
          "count") {
    Save save;
    save.bestSeconds = 247;
    save.runsWon = 3;
    CHECK(fit::bestLine(save) == "Best time 4:07   Runs won 3");
    CHECK(fit::minutesText(600) == "10:00");
    CHECK(fit::minutesText(5) == "0:05");
}

TEST_CASE("The pause screen's upgrades fit their two columns, inside the "
          "view") {
    const fit::TakenList& list = fit::kPauseTaken;
    // The two columns stand in the middle of the view, as wide at the
    // right as at the left.
    CHECK(list.columns == 2);
    const float right = list.left + 2.0f * list.width + list.gap;
    CHECK(right == doctest::Approx(kViewWidth - list.left));
    for (const char* name : kUpgradeNames) {
        CAPTURE(std::string(name));
        // The icon, then the name, then the levels, such as 5/5, at the
        // column's end, or the count of Field Dressings taken.
        CHECK(fit::kTakenNameX + fit::widthOf(name) + 6.0f +
                  fit::widthOf("99/99") <=
              list.width);
    }
    // Twelve upgrades in two columns take six rows, which end above the
    // line on how to go on.
    CHECK(list.top + 6.0f * list.rowGap <= fit::kPauseKeysY);
}

TEST_CASE("Beneath the cards, the upgrades taken fit their four columns, "
          "as wide as the row of cards") {
    const Tuning tuning;
    const fit::TakenList& list = fit::kCardsTaken;
    const Box left = cardBox(0);
    const Box right = cardBox(kCards - 1);
    CHECK(list.left == doctest::Approx(left.x));
    CHECK(list.left + static_cast<float>(list.columns) * list.width +
              static_cast<float>(list.columns - 1) * list.gap ==
          doctest::Approx(right.x + right.w));
    for (size_t i = 0; i < kUpgradeNames.size(); ++i) {
        CAPTURE(std::string(kUpgradeNames[i]));
        // The icon, then the name, then the levels at the column's end:
        // the most, out of the most, or for Field Dressing, which has no
        // most, a count of up to 99.
        const int32_t most = tuning.mostLevels[i];
        const std::string levels =
            most > 0 ? std::to_string(most) + "/" + std::to_string(most)
                     : "99";
        CHECK(fit::kTakenNameX + fit::widthOf(kUpgradeNames[i]) + 6.0f +
                  fit::widthOf(levels) <=
              list.width);
    }
}

TEST_CASE("The choice of upgrades stands in order down the view, from its "
          "heading to how to choose") {
    const auto letter = static_cast<float>(kLetterHeight);
    const Box card = cardBox(0);
    const fit::TakenList& list = fit::kCardsTaken;
    CHECK(fit::kCardsHeadingY + letter * fit::kHeadingScale <
          fit::kChooseOneY);
    // A picked card lifts 3 pixels, and every card's shadow falls 4 below
    // it.
    CHECK(fit::kChooseOneY + letter < card.y - 3.0f);
    CHECK(card.y + card.h + 4.0f < fit::kCardsTakenY);
    CHECK(fit::kCardsTakenY + letter < list.top);
    // Twelve upgrades in four columns take three rows, each as tall as an
    // icon, 16 pixels, as the brush draws it. They end above the line on
    // how to choose, and it ends above the note at the foot.
    const int rows = (kUpgradeCount + list.columns - 1) / list.columns;
    CHECK(list.top + static_cast<float>(rows - 1) * list.rowGap + 16.0f <
          fit::kHowToChooseY);
    CHECK(fit::kHowToChooseY + letter < fit::kNoteY);
}

TEST_CASE("The run's end stands in order down the view, every line clear "
          "of the caver and the eyes round it once the view has drifted") {
    const auto letter = static_cast<float>(kLetterHeight);
    const fit::TakenList& list = fit::kEndTaken;
    CHECK(fit::kEndHeadingY + letter * 2.0f < fit::kEndLastedY);
    CHECK(fit::kEndLastedY + letter < fit::kTallyY);
    // Five rows of the tally, Elders among them, then the best time and
    // the runs won, after more room.
    const float best = fit::kTallyY + 5.0f * fit::kTallyGap + fit::kBestGap;
    const float runsWon = best + fit::kTallyGap;
    CHECK(fit::kTallyY + 4.0f * fit::kTallyGap + letter < best);
    // Then the upgrades taken, in the cards' four columns: twelve take
    // three rows, each as tall as an icon, 16 pixels, with its words 5
    // pixels down it, a line's room below the runs won, as the tally's
    // lines are apart.
    CHECK(list.columns == fit::kCardsTaken.columns);
    CHECK(list.width == fit::kCardsTaken.width);
    CHECK(list.left == fit::kCardsTaken.left);
    CHECK(list.top + 5.0f >= runsWon + fit::kTallyGap);
    const int rows = (kUpgradeCount + list.columns - 1) / list.columns;
    const float bottom =
        list.top + static_cast<float>(rows - 1) * list.rowGap + 16.0f;
    // The scene: the fallen caver, its helmet rolled away, and the eyes
    // round the helmet, which shine out to eyesReach(0) once the lamp is
    // out. Every line stands clear of it, above it or below it.
    CHECK(fit::kEndScene >= kHelmetRolled + eyesReach(0.0f));
    CHECK(bottom + fit::kEndScene <= fit::kEndCaverY);
    CHECK(fit::kEndCaverY + fit::kEndScene <= fit::kGoAgainY);
    CHECK(fit::kGoAgainY + letter < fit::kNoteY);
}

TEST_CASE("Each card's name and sentence fit inside the card, above what "
          "its number measures") {
    const Box box = cardBox(0);
    const float inside = box.w - 2.0f * fit::kCardInset;
    // The sentence's last line must end above what the number measures.
    const float last = fit::kCardTextTop +
                       static_cast<float>(fit::kCardLines - 1) *
                           fit::kCardLineGap +
                       static_cast<float>(kLetterHeight);
    CHECK(last < fit::kCardMeasureTop);
    for (size_t i = 0; i < kUpgradeNames.size(); ++i) {
        CAPTURE(std::string(kUpgradeNames[i]));
        CHECK(fit::widthOf(kUpgradeNames[i]) <= inside);
        const std::vector<std::string> lines =
            fit::wrap(kUpgradeSentences[i], inside);
        CHECK(static_cast<int>(lines.size()) <= fit::kCardLines);
        CHECK(allFit(lines, inside, 1.0f));
    }
    // "New" and the key share the card's top line.
    CHECK(fit::widthOf(kNewUpgrade) + fit::widthOf("3") + 16.0f <= box.w);
}

TEST_CASE("Each card's number, now and once taken, fits inside the card, "
          "above its pips") {
    const Tuning tuning;
    const Box box = cardBox(0);
    const float inside = box.w - 2.0f * fit::kCardInset;
    const auto letter = static_cast<float>(kLetterHeight);
    // What the number measures, then the number, then the pips, whose
    // dark edge stands a pixel above them.
    CHECK(fit::kCardMeasureTop + letter < fit::kCardChangeTop);
    CHECK(fit::kCardChangeTop + letter < box.h - fit::kCardPipsUp - 1.0f);
    int32_t lines = 0;
    for (int32_t place = 0; place < kUpgradeCount; ++place) {
        const auto upgrade = static_cast<Upgrade>(place);
        const auto index = static_cast<size_t>(place);
        CAPTURE(std::string(kUpgradeNames[index]));
        CHECK(fit::widthOf(kUpgradeMeasures[index]) <= inside);
        for (const World& world : widestWorlds(tuning, upgrade)) {
            const cards::Change change =
                cards::changeOf(upgrade, world, tuning);
            const std::string line = fit::changeText(change.now, change.next);
            CAPTURE(line);
            CHECK(fit::widthOf(line) <= inside);
            ++lines;
        }
    }
    // A check that measured no line would pass on nothing.
    CHECK(lines > 0);
}

TEST_CASE("The HUD's counts fit between their bars and the time") {
    CHECK(fit::kHudCountWidth > 0.0f);
    CHECK(allFit({"999/999", std::string(kLevelMark) + " 99"},
                 fit::kHudCountWidth, 1.0f));
}

TEST_CASE("The dev screen's lines fit inside its panel") {
    const float inside = fit::kPanelWidth - 2.0f * fit::kPanelInset - 10.0f;
    std::string longestName;
    for (const char* name : kUpgradeNames) {
        if (fit::widthOf(name) > fit::widthOf(longestName)) {
            longestName = name;
        }
    }
    CHECK(allFit({std::string(kDevSeed) + " 18446744073709551615",
                  std::string(kDevStep) + " 72000   " + kDevTime +
                      " 10:00.00",
                  std::string(kDevFingerprint) + " 0123456789abcdef",
                  std::string(kDevCrawlers) + " 300   " + kDevBats +
                      " 8   " + kDevSparks + " 999",
                  std::string(kDevSetHealth) + " 100/100",
                  std::string(kDevGive) + " " + longestName + " (5/5)",
                  std::string(kDevSkipTo) + " 10:00", kDevSave,
                  kDevOnlyInPlay, kDevSavedAs, kDevDownloadedAs,
                  kDevNotSaved, kDevHowToPick, kDevHowToDo,
                  "seed-18446744073709551615-step-72000-call-999.txt"},
                 inside, 1.0f));
}
