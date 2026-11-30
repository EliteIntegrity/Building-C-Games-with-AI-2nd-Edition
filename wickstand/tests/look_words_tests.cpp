// Tests of the words the player reads, which all live in look/words.h, and
// the numbers the cards show with them. So far, they check that every
// number in an upgrade's sentence is the one in rules/tuning.h that it
// describes, and that every number a card shows now and once it's taken,
// which look/cards.h works out, is what the rules make of the same levels,
// so that a change to the numbers can't leave a card saying the old one.
#include <doctest/doctest.h>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <sstream>
#include <string>
#include <vector>

#include "base/angles.h"
#include "look/cards.h"
#include "look/fit.h"
#include "look/words.h"
#include "rules/measures.h"
#include "rules/systems.h"
#include "rules/tuning.h"
#include "rules/world.h"

namespace {

// A number written in figures in a card's sentence: its value, and whether
// it's a percentage, as in "15%".
struct Figure {
    double value = 0.0;
    bool percent = false;
};

// Returns a number as a card says it, just as it is.
Figure plain(float value) { return Figure{value, false}; }

// Returns a share as a card says it, as a percentage: 0.15 as 15%.
Figure percentOf(float share) { return Figure{share * 100.0, true}; }

// Says whether a character is a figure, from 0 to 9.
bool isFigure(char c) { return c >= '0' && c <= '9'; }

// Returns the numbers written in figures in a sentence, in order: whole
// numbers and decimals, such as 12 and 3.6, each a percentage if a % sign
// follows it. A full stop after a number ends the sentence, unless a figure
// follows it. Numbers written as words, such as "one", aren't read.
std::vector<Figure> figuresIn(const std::string& sentence) {
    std::vector<Figure> figures;
    size_t at = 0;
    while (at < sentence.size()) {
        if (!isFigure(sentence[at])) {
            ++at;
            continue;
        }
        Figure figure;
        for (; at < sentence.size() && isFigure(sentence[at]); ++at) {
            figure.value = figure.value * 10.0 + (sentence[at] - '0');
        }
        if (at + 1 < sentence.size() && sentence[at] == '.' &&
            isFigure(sentence[at + 1])) {
            double place = 0.1;
            for (++at; at < sentence.size() && isFigure(sentence[at]); ++at) {
                figure.value += place * (sentence[at] - '0');
                place /= 10.0;
            }
        }
        if (at < sentence.size() && sentence[at] == '%') {
            figure.percent = true;
            ++at;
        }
        figures.push_back(figure);
    }
    return figures;
}

// Returns the numbers an upgrade's card should say, in the order its
// sentence says them, each from the number in the tuning it describes.
std::vector<Figure> figuresFor(Upgrade upgrade, const Tuning& tuning) {
    switch (upgrade) {
    case Upgrade::quick_hands:
        // "The time between swings is multiplied by 0.85", so 15% less.
        return {percentOf(1.0f - tuning.quickHandsShare)};
    case Upgrade::heavy_pick:
        // "Swings deal 3.6 more damage, 30% of the starting 12."
        return {plain(tuning.heavyPickDamage)};
    case Upgrade::long_haft:
        // "The pick reaches 4.8 pixels farther, 15% of the starting 32."
        return {percentOf(tuning.longHaftReach / tuning.pickReach)};
    case Upgrade::light_boots:
        // "You walk 6.8 pixels a second faster, 10% of the starting 68."
        return {percentOf(tuning.lightBootsSpeed / tuning.walkSpeed)};
    case Upgrade::stout_heart:
        // "Your health can go 10 higher, and you heal 10 now."
        return {plain(tuning.stoutHeartHealth),
                plain(tuning.stoutHeartHealth)};
    case Upgrade::second_wind:
        // "You heal 1 health every 4 seconds."
        return {plain(tuning.secondWindHealth),
                plain(tuning.secondWindSeconds)};
    case Upgrade::field_dressing:
        // "You heal 20 now."
        return {plain(tuning.fieldDressingHealth)};
    case Upgrade::bright_lamp:
    case Upgrade::wide_swing:
    case Upgrade::lodestone:
    case Upgrade::hot_wick:
    case Upgrade::backswing:
        // Their cards say what they do without a number.
        return {};
    }
    return {};
}

// Says whether two lists of numbers are the same, near enough to allow for
// a float's rounding, as in 14.999998 for 15.
bool sameFigures(const std::vector<Figure>& a, const std::vector<Figure>& b) {
    if (a.size() != b.size()) {
        return false;
    }
    for (size_t i = 0; i < a.size(); ++i) {
        if (a[i].percent != b[i].percent ||
            a[i].value != doctest::Approx(b[i].value)) {
            return false;
        }
    }
    return true;
}

// Writes a list of numbers out as a card would, such as "3.6, 12" or "15%",
// or "no number" for none.
std::string written(const std::vector<Figure>& figures) {
    if (figures.empty()) {
        return "no number";
    }
    std::ostringstream text;
    for (size_t i = 0; i < figures.size(); ++i) {
        text << (i > 0 ? ", " : "") << figures[i].value
             << (figures[i].percent ? "%" : "");
    }
    return text.str();
}

// Returns worlds a card for an upgrade can be offered in, with a number of
// its levels taken: at the start of the run, at 3:00 and at 7:30, with
// none, one and both of the lost cavers' oil taken, and with the caver's
// health part gone and full, out of a most that two Stout Hearts raised,
// or as many as the card's levels when it's Stout Heart's own.
std::vector<World> cardWorlds(const Tuning& tuning, Upgrade upgrade,
                              int32_t levels) {
    std::vector<World> worlds;
    for (int32_t seconds : {0, 180, 450}) {
        for (int32_t oils = 0; oils <= 2; ++oils) {
            for (bool full : {false, true}) {
                World world = startingWorld(tuning);
                world.clock = seconds * kStepsPerSecond;
                world.upgrades[static_cast<size_t>(upgrade)] = levels;
                world.chamber.lostCavers.resize(2);
                world.chamber.lostCavers[0].oilTaken = oils >= 1;
                world.chamber.lostCavers[1].oilTaken = oils >= 2;
                const int32_t stouts =
                    upgrade == Upgrade::stout_heart ? levels : 2;
                world.caver.maxHealth =
                    tuning.caverHealth +
                    tuning.stoutHeartHealth * static_cast<float>(stouts);
                world.caver.health = full ? world.caver.maxHealth : 23.4f;
                worlds.push_back(world);
            }
        }
    }
    return worlds;
}

// Returns what a card for an upgrade should show, now and once it's taken,
// as the rules make them: from statsFor for the stats, from lampReach for
// how far the light reaches as it settles, without a flare or a dip, and
// for Stout Heart and Field Dressing, the health and its most, rounded up
// as the HUD shows them, before and after taking a level as a card does.
std::vector<double> rulesMake(Upgrade upgrade, const World& world,
                              const Tuning& tuning) {
    World taken = world;
    raiseUpgrade(taken, tuning, upgrade);
    const Stats now = statsFor(world, tuning);
    const Stats next = statsFor(taken, tuning);
    switch (upgrade) {
    case Upgrade::quick_hands:
        return {now.swingSeconds, next.swingSeconds};
    case Upgrade::heavy_pick:
        return {now.damage, next.damage};
    case Upgrade::bright_lamp:
        return {lampReach(world, tuning, Phase::Playing, 0),
                lampReach(taken, tuning, Phase::Playing, 0)};
    case Upgrade::wide_swing:
        return {now.arc * 180.0 / kPi, next.arc * 180.0 / kPi};
    case Upgrade::long_haft:
        return {now.reach, next.reach};
    case Upgrade::light_boots:
        return {now.walkSpeed, next.walkSpeed};
    case Upgrade::lodestone:
        return {now.gatherRange, next.gatherRange};
    case Upgrade::hot_wick:
        return {now.burn, next.burn};
    case Upgrade::backswing:
        return {now.backswing ? 2.0 : 1.0, next.backswing ? 2.0 : 1.0};
    case Upgrade::second_wind:
        return {now.heal * 60.0, next.heal * 60.0};
    case Upgrade::stout_heart:
    case Upgrade::field_dressing:
        return {std::ceil(world.caver.health),
                std::ceil(world.caver.maxHealth),
                std::ceil(taken.caver.health),
                std::ceil(taken.caver.maxHealth)};
    }
    return {};
}

// Returns how near a card's numbers must be to the rules' for an upgrade:
// half a pixel for the light's reach, which a card shows in whole pixels,
// and otherwise half of the second place, which every other is shown to.
double shownTo(Upgrade upgrade) {
    return upgrade == Upgrade::bright_lamp ? 0.5001 : 0.0051;
}

// Returns numbers as plain figures, none of them a percentage.
std::vector<Figure> plainly(const std::vector<double>& values) {
    std::vector<Figure> figures;
    for (double value : values) {
        figures.push_back(Figure{value, false});
    }
    return figures;
}

// Says whether a card's numbers are the rules' to within a gap, in order,
// none of them a percentage.
bool near(const std::vector<Figure>& said, const std::vector<double>& wanted,
          double gap) {
    if (said.size() != wanted.size()) {
        return false;
    }
    for (size_t i = 0; i < said.size(); ++i) {
        if (said[i].percent || std::fabs(said[i].value - wanted[i]) > gap) {
            return false;
        }
    }
    return true;
}

} // namespace

TEST_CASE("The numbers in a sentence are read as it writes them, and a full "
          "stop after one ends the sentence") {
    const std::vector<Figure> figures =
        figuresIn("Deal 3.6 more, 15% of 12. Wait 4 seconds, or 0.16.");
    REQUIRE(figures.size() == 5u);
    CHECK(written(figures) == "3.6, 15%, 12, 4, 0.16");
    CHECK(figures[0].value == doctest::Approx(3.6));
    CHECK(figures[4].value == doctest::Approx(0.16));
    CHECK(figuresIn("Each swing is followed by one behind you.").empty());
}

TEST_CASE("Every number on an upgrade's card is the one in the tuning that "
          "it describes") {
    const Tuning tuning;
    int32_t numbers = 0;
    for (int32_t place = 0; place < kUpgradeCount; ++place) {
        const auto index = static_cast<size_t>(place);
        const std::string sentence = kUpgradeSentences[index];
        const std::vector<Figure> said = figuresIn(sentence);
        const std::vector<Figure> wanted =
            figuresFor(static_cast<Upgrade>(place), tuning);
        CAPTURE(std::string(kUpgradeNames[index]));
        CAPTURE(sentence);
        const std::string why = "the card says " + written(said) +
                                ", but the tuning makes " + written(wanted);
        CHECK_MESSAGE(sameFigures(said, wanted), why);
        numbers += static_cast<int32_t>(said.size());
    }
    // A check that read no number would pass on nothing.
    CHECK(numbers > 0);
}

TEST_CASE("Every number a card shows, now and once it's taken, is what the "
          "rules make of the levels taken") {
    const Tuning tuning;
    int32_t numbers = 0;
    for (int32_t place = 0; place < kUpgradeCount; ++place) {
        const auto upgrade = static_cast<Upgrade>(place);
        const auto index = static_cast<size_t>(place);
        CAPTURE(std::string(kUpgradeNames[index]));
        // Field Dressing has no most, so take it up to 5 times.
        const int32_t most =
            tuning.mostLevels[index] > 0 ? tuning.mostLevels[index] : 5;
        for (int32_t levels = 0; levels < most; ++levels) {
            for (const World& world : cardWorlds(tuning, upgrade, levels)) {
                const cards::Change change =
                    cards::changeOf(upgrade, world, tuning);
                CAPTURE(change.now);
                CAPTURE(change.next);
                std::vector<Figure> said = figuresIn(change.now);
                for (const Figure& figure : figuresIn(change.next)) {
                    said.push_back(figure);
                }
                const std::vector<double> wanted =
                    rulesMake(upgrade, world, tuning);
                const std::string why = "the card says " + written(said) +
                                        ", but the rules make " +
                                        written(plainly(wanted));
                CHECK_MESSAGE(near(said, wanted, shownTo(upgrade)), why);
                numbers += static_cast<int32_t>(said.size());
            }
        }
    }
    // A check that read no number would pass on nothing.
    CHECK(numbers > 0);
}

TEST_CASE("A card writes its numbers to two places at most, without the "
          "zeros at the end") {
    CHECK(cards::numberText(12.0f) == "12");
    CHECK(cards::numberText(15.6f) == "15.6");
    CHECK(cards::numberText(1.05f * 0.85f) == "0.89");
    CHECK(cards::numberText(0.0f) == "0");
    CHECK(cards::numberText(360.0f) == "360");
    CHECK(fit::changeText("12", "15.6") == "12 > 15.6");
}
