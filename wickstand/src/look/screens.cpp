// The look of what's drawn over the run, all in the game's own font: the
// red at the view's edges, the HUD along the top, the banner for the run's
// moments, the title, the cards when a level is chosen, and the run's end.
#include "look/look.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "base/easing.h"
#include "flow/layout.h"
#include "look/cards.h"
#include "look/fit.h"
#include "look/words.h"

using namespace paint;

namespace {

// How a banner fades in over its first moments, holds, and fades out until
// it's gone, in seconds (the prototype's), and where its words stand.
constexpr float kBannerIn = 0.3f;
constexpr float kBannerOutFrom = 2.6f;
constexpr float kBannerGone = 3.5f;
constexpr float kBannerY = 64.0f;

// The red at the edges pulses while the caver's health is below this share
// of its most.
constexpr float kLowHealth = 0.3f;

// Writes a time on the run's clock as minutes and seconds, such as 4:07.
std::string clockText(int32_t clock) {
    return fit::minutesText(clock / kStepsPerSecond);
}

// How long the view takes to drift up as the results come, so that the
// caver lies below them, and then how long their words take to fade in, in
// seconds, as the flow times them, so that no line crosses the scene.
constexpr float kDriftSeconds = static_cast<float>(kResultsDrift) / 1e9f;
constexpr float kEndIn = static_cast<float>(kResultsFadeIn) / 1e9f;

// Says whether the run's clock is in its last minute.
bool lastMinute(int32_t clock) { return clock >= 540 * kStepsPerSecond; }

} // namespace

// Draws the red at the view's edges, which flushes when the caver is hurt
// and pulses while its health is low.
void Look::drawEdges(const Flow& flow) {
    const Phase phase = flow.run().phase();
    if (phase != Phase::Playing && phase != Phase::Lighting) {
        return;
    }
    const Caver& caver = flow.run().world().caver;
    const float share =
        caver.maxHealth > 0.0f ? caver.health / caver.maxHealth : 1.0f;
    const float low = share < kLowHealth
                          ? (1.0f - share / kLowHealth) *
                                (0.35f + 0.25f * std::sin(time_ * 6.0f))
                          : 0.0f;
    const float red = std::max(hurt_ * 0.8f, low);
    if (red > 0.01f) {
        SDL_SetTextureColorModFloat(brush_.vignette(), 0.75f, 0.06f, 0.04f);
        SDL_SetTextureAlphaModFloat(brush_.vignette(), clampf(red, 0, 1));
        SDL_RenderTexture(renderer_, brush_.vignette(), nullptr, nullptr);
    }
}

// Draws the HUD along the top: the health, with its heart, red bar, count
// and the pale trail of health just lost; the sparks toward the next
// level, with a spark, a gold bar and the level; the time at twice the
// size, gold in the last minute, with a thin line beneath it that fills
// over the ten minutes; and a skull with the creatures felled.
void Look::drawHud(const Flow& flow) {
    const World& world = flow.run().world();
    const Caver& caver = world.caver;
    const SDL_FColor white{1.0f, 1.0f, 1.0f, 1.0f};
    const float x = fit::kHudBarX;
    const float w = fit::kHudBarWidth;

    brush_.picture(Picture::Heart, 8.0f, 7.0f, white);
    brush_.rect(x - 1.0f, 8.0f, w + 2.0f, 8.0f, hex(0x0c0808u));
    brush_.rect(x, 9.0f, w, 6.0f, hex(0x3a1414u));
    const float most = std::max(caver.maxHealth, 1.0f);
    const float trail = clampf(shownHealth_ / most, 0.0f, 1.0f) * w;
    const float now = clampf(caver.health / most, 0.0f, 1.0f) * w;
    brush_.rect(x, 9.0f, std::floor(trail), 6.0f, hex(0xf0c8a8u));
    brush_.rect(x, 9.0f, std::floor(now), 6.0f, hex(0xc4302au));
    brush_.rect(x, 9.0f, std::floor(now), 1.0f, hex(0xf07a64u));
    const std::string count =
        std::to_string(static_cast<int32_t>(std::ceil(caver.health))) + "/" +
        std::to_string(static_cast<int32_t>(std::ceil(caver.maxHealth)));
    brush_.text(count, fit::kHudCountX, 8.0f, hex(0xf0e0d0u));

    brush_.picture(Picture::Spark, 9.0f, 19.0f, white);
    brush_.rect(x - 1.0f, 21.0f, w + 2.0f, 6.0f, hex(0x0c0808u));
    brush_.rect(x, 22.0f, w, 4.0f, hex(0x2c2214u));
    const Level& level = world.level;
    const float share = static_cast<float>(level.sparks) /
                        static_cast<float>(std::max(1, level.needed));
    const float fill = std::floor(clampf(share, 0.0f, 1.0f) * w);
    brush_.rect(x, 22.0f, fill, 4.0f, hex(0xf2b640u));
    brush_.rect(x, 22.0f, fill, 1.0f, hex(0xfff0b0u));
    brush_.text(std::string(kLevelMark) + " " + std::to_string(level.number),
                fit::kHudCountX, 20.0f, hex(0xf8d888u));

    const bool last = lastMinute(world.clock);
    brush_.text(clockText(world.clock), kMiddleX, 7.0f,
                last ? hex(0xffd070u) : hex(0xf0e8dcu), fit::kClockScale,
                Align::Center);
    const float done = clampf(static_cast<float>(world.clock) /
                                  static_cast<float>(600 * kStepsPerSecond),
                              0.0f, 1.0f);
    brush_.rect(kMiddleX - 30.0f, 25.0f, 60.0f, 1.0f, hex(0x3a3028u));
    brush_.rect(kMiddleX - 30.0f, 25.0f, std::floor(60.0f * done), 1.0f,
                hex(0xc89848u));

    const Tally& tally = world.tally;
    const int32_t felled =
        tally.paleCrawlers + tally.elderCrawlers + tally.dripBats;
    brush_.picture(Picture::Skull, static_cast<float>(kViewWidth) - 19.0f,
                   6.0f, white);
    brush_.text(std::to_string(felled),
                static_cast<float>(kViewWidth) - 23.0f, 8.0f,
                hex(0xe8e0d4u), 1.0f, Align::Right);
}

// Draws the banner across the middle of the view, at twice the font's
// size, fading in and out, a sentence to a line if it's too wide for one.
// It waits while the run is held, as the run does.
void Look::drawBanner() {
    if (!banner_) {
        return;
    }
    const float shown = banner_->shown;
    if (shown >= kBannerGone) {
        banner_.reset();
        return;
    }
    const float share =
        smoothstep(0.0f, kBannerIn, shown) *
        (1.0f - smoothstep(kBannerOutFrom, kBannerGone, shown));
    float y = kBannerY;
    for (const std::string& line : fit::wrap(banner_->words,
                                             fit::kBannerWidth,
                                             fit::kBannerScale, true)) {
        brush_.text(line, kMiddleX, y, hex(0xf8e4c0u, share),
                    fit::kBannerScale, Align::Center);
        y += fit::kBannerLineGap;
    }
}

// Draws the title over the dark chamber: the game's name, the line beneath
// it, the best time and the runs won once a run has ended, where the last
// session's crash log is if it ended on an error, how to light the lamp,
// or first how to start the sound where it waits for a press, how to play,
// and the game's version, small in the corner.
void Look::drawTitle(const Flow& flow) {
    const float in = smoothstep(0.2f, 1.6f, time_);
    brush_.glow(Vec2{kMiddleX, 80.0f}, 130.0f, hex(0x3c200cu, in));
    brush_.flushGlows(SDL_BLENDMODE_ADD);
    brush_.text(kGameName, kMiddleX, 64.0f, hex(0xffd890u, in), 4.0f,
                Align::Center);
    brush_.text(kTagline, kMiddleX, 102.0f, hex(0xc8b090u, in), 1.0f,
                Align::Center);
    const Save& save = flow.save();
    if (save.bestSeconds > 0 || save.runsWon > 0) {
        brush_.text(fit::bestLine(save), kMiddleX, 118.0f,
                    hex(0xe8c070u, in), 1.0f, Align::Center);
    }
    if (!flow.crashTold().empty()) {
        float crashY = fit::kCrashToldY;
        for (const std::string& line : fit::crashLines(flow.crashTold())) {
            brush_.text(line, kMiddleX, crashY, hex(0xe89070u, in), 1.0f,
                        Align::Center);
            crashY += fit::kCrashLineGap;
        }
    }
    // Where no sound may play until a first press, the title asks for it,
    // and then how to light the lamp.
    const float blink = 0.6f + 0.4f * std::sin(time_ * 3.0f);
    brush_.text(flow.soundWaits() ? kPressForSound : kPressAnyKey, kMiddleX,
                262.0f, hex(0xf8e8c8u, in * blink), 1.0f, Align::Center);
    float y = 296.0f;
    for (const char* line : kHowToPlay) {
        brush_.text(line, kMiddleX, y, hex(0xb0a090u, in), 1.0f,
                    Align::Center);
        y += 12.0f;
    }
    brush_.text(fit::versionLine(), fit::kVersionRight, fit::kVersionY,
                hex(0x6a6058u, in), 1.0f, Align::Right);
}

// Draws the cards over the dimmed run, with the words around them, and
// beneath them the upgrades taken so far, as the pause screen shows them.
void Look::drawCards(const Flow& flow) {
    const float appear = smoothstep(0.0f, 0.25f, cardsUp_);
    brush_.rect(0.0f, 0.0f, static_cast<float>(kViewWidth),
                static_cast<float>(kViewHeight),
                SDL_FColor{0.0f, 0.0f, 0.0f, 0.55f * appear});
    brush_.text(kLevelUp, kMiddleX, fit::kCardsHeadingY,
                hex(0xffd88au, appear), fit::kHeadingScale, Align::Center);
    brush_.text(kChooseOne, kMiddleX, fit::kChooseOneY,
                hex(0xd8c8b0u, appear), 1.0f, Align::Center);
    brush_.text(kUpgradesTaken, kMiddleX, fit::kCardsTakenY,
                hex(0xd8c8b0u, appear), 1.0f, Align::Center);
    drawTaken(flow, fit::kCardsTaken, appear);
    for (int32_t place = 0; place < kCards; ++place) {
        drawCard(flow, place);
    }
    if (flow.cardsReady()) {
        brush_.text(kHowToChoose, kMiddleX, fit::kHowToChooseY,
                    hex(0xa89a88u), 1.0f, Align::Center);
    }
}

// Draws one card, rising into place after the one before it: its key, its
// upgrade's icon, name and sentence, what its number measures, with that
// number now and what it will be if the card is taken, "New" if it hasn't
// been taken, and a pip for each level, gold for those taken and flashing
// for the next. The card that's picked lifts a little and is edged in gold.
void Look::drawCard(const Flow& flow, int32_t place) {
    const Upgrade upgrade =
        (*flow.run().offer())[static_cast<size_t>(place)];
    const auto index = static_cast<size_t>(upgrade);
    const int32_t taken = flow.run().world().upgrades[index];
    const int32_t most = flow.tuning().mostLevels[index];
    const bool picked = flow.picked() == place;
    const Box box = cardBox(place);
    const float t = clampf(
        (cardsUp_ - 0.06f * static_cast<float>(place)) / 0.28f, 0.0f, 1.0f);
    const float a = t;
    const float x = box.x;
    const float y = std::floor(box.y + (1.0f - t) * (1.0f - t) * 24.0f -
                               (picked ? 3.0f : 0.0f));
    const float middle = x + box.w * 0.5f;

    brush_.rect(x + 3.0f, y + 4.0f, box.w, box.h,
                SDL_FColor{0.0f, 0.0f, 0.0f, 0.5f * a});
    const SDL_FColor edge = picked ? hex(0xf8c860u, a) : hex(0x6a5a4cu, a);
    const SDL_FColor face = picked ? hex(0x3a2e26u, a) : hex(0x2a2220u, a);
    brush_.rect(x, y, box.w, box.h, SDL_FColor{0.04f, 0.03f, 0.03f, a});
    brush_.rect(x + 1.0f, y + 1.0f, box.w - 2.0f, box.h - 2.0f, edge);
    brush_.rect(x + 2.0f, y + 2.0f, box.w - 4.0f, box.h - 4.0f, face);
    brush_.rect(x + 2.0f, y + 2.0f, box.w - 4.0f, 1.0f, scaled(face, 1.35f));

    const std::string key(1, static_cast<char>('1' + place));
    const bool ready = flow.cardsReady();
    brush_.text(key, x + 8.0f, y + 7.0f,
                ready && picked ? hex(0xf8c860u, a) : hex(0x8a7a6au, a));
    if (taken == 0 && upgrade != Upgrade::field_dressing) {
        brush_.text(kNewUpgrade, x + box.w - 8.0f, y + 7.0f,
                    hex(0x9ad8a0u, a), 1.0f, Align::Right);
    }
    const auto icon = static_cast<Picture>(kPictures - kIcons +
                                           static_cast<int32_t>(upgrade));
    brush_.picture(icon, middle - 16.0f, y + 22.0f, SDL_FColor{1, 1, 1, a},
                   2.0f);
    brush_.text(kUpgradeNames[index], middle, y + fit::kCardNameTop,
                picked ? hex(0xffeac0u, a) : hex(0xe8dcc8u, a), 1.0f,
                Align::Center);
    brush_.rect(x + 20.0f, y + 74.0f, box.w - 40.0f, 1.0f,
                hex(0x5a4a3eu, a));
    float line = y + fit::kCardTextTop;
    for (const std::string& words :
         fit::wrap(kUpgradeSentences[index], box.w - 2.0f * fit::kCardInset)) {
        brush_.text(words, middle, line, hex(0xc8bca8u, a), 1.0f,
                    Align::Center);
        line += fit::kCardLineGap;
    }
    drawChange(flow, upgrade, middle, y, a);

    if (most > 0) {
        constexpr float kPip = 6.0f;
        constexpr float kPipGap = 3.0f;
        const float row = static_cast<float>(most) * kPip +
                          static_cast<float>(most - 1) * kPipGap;
        const float left = std::floor(middle - row * 0.5f);
        const float top = y + box.h - fit::kCardPipsUp;
        const float flash = 0.55f + 0.45f * std::sin(time_ * 6.0f);
        for (int32_t level = 0; level < most; ++level) {
            SDL_FColor color = hex(0x4a3e34u, a);
            if (level < taken) {
                color = hex(0xf2b640u, a);
            } else if (level == taken) {
                color = hex(0xfff4d0u, a * flash);
            }
            const float at = left + static_cast<float>(level) *
                                        (kPip + kPipGap);
            brush_.rect(at - 1.0f, top - 1.0f, kPip + 2.0f, kPip + 2.0f,
                        hex(0x100c0au, a));
            brush_.rect(at, top, kPip, kPip, color);
        }
    }
}

// Draws what a card's number measures, and beneath it that number now and
// what it will be if the card is taken, such as "12 > 15.6", across the
// middle of a card whose top is at a height, faded by a share from 0 to 1.
// What it will be is the brighter, as it's what the card gives.
void Look::drawChange(const Flow& flow, Upgrade upgrade, float middle,
                      float top, float alpha) {
    const auto index = static_cast<size_t>(upgrade);
    brush_.text(kUpgradeMeasures[index], middle, top + fit::kCardMeasureTop,
                hex(0x8a7a6au, alpha), 1.0f, Align::Center);
    const cards::Change change =
        cards::changeOf(upgrade, flow.run().world(), flow.tuning());
    const std::string now = change.now + " ";
    const std::string becomes = std::string(kBecomes) + " ";
    const float width =
        fit::widthOf(fit::changeText(change.now, change.next));
    float x = std::floor(middle - width * 0.5f);
    const float y = top + fit::kCardChangeTop;
    const float gap = static_cast<float>(kLetterGap);
    brush_.text(now, x, y, hex(0xd8ccb8u, alpha));
    x += fit::widthOf(now) + gap;
    brush_.text(becomes, x, y, hex(0x8a7a6au, alpha));
    x += fit::widthOf(becomes) + gap;
    brush_.text(change.next, x, y, hex(0xffd070u, alpha));
}

// Returns how far the view has drifted up as the results come, in whole
// pixels, easing over a second until the caver lies at fit::kEndCaverY.
float Look::endDrift() const {
    const float most =
        fit::kEndCaverY - static_cast<float>(kViewHeight) / 2.0f;
    return std::round(most * smoothstep(0.0f, kDriftSeconds, endUp_));
}

// Draws the run's end once the results are up, fading in once the view has
// drifted up and the scene has settled, as the flow times it, so that
// every line stands above the caver and clear of the scene: the heading, how
// long the caver lasted, the tally, the best time or "A new best!", the
// runs won, the upgrades taken, as beneath the cards, and below the
// caver, how to go again, or quit, where the game can. The names stand at
// the left and the numbers at the right.
void Look::drawEnd(const Flow& flow) {
    if (!flow.resultsUp()) {
        return;
    }
    const float in = smoothstep(0.0f, kEndIn, wordsUp_);
    const World& world = flow.run().world();
    const bool won = flow.run().phase() == Phase::Won;
    brush_.text(won ? kWonHeading : kFellHeading, kMiddleX,
                fit::kEndHeadingY,
                won ? hex(0xffd890u, in) : hex(0xe8644cu, in), 2.0f,
                Align::Center);
    const std::string lasted =
        won ? std::string(kHeldTenMinutes)
            : std::string(kLasted) + " " + clockText(world.clock) + ".";
    brush_.text(lasted, kMiddleX, fit::kEndLastedY, hex(0xd8c8b0u, in),
                1.0f, Align::Center);
    const Tally& tally = world.tally;
    struct Row {
        const char* name;
        int32_t value;
    };
    const Row rows[] = {
        {kTallyPale, tally.paleCrawlers}, {kTallyElder, tally.elderCrawlers},
        {kTallyBats, tally.dripBats},     {kTallySparks, tally.sparks},
        {kTallyLevel, world.level.number},
    };
    const float left = kMiddleX - fit::kTallyHalf;
    const float right = kMiddleX + fit::kTallyHalf;
    float y = fit::kTallyY;
    for (const Row& row : rows) {
        // Elders show only once one has fallen.
        if (row.name == kTallyElder && row.value == 0) {
            continue;
        }
        brush_.text(row.name, left, y, hex(0xc8bca8u, in));
        brush_.text(std::to_string(row.value), right, y, hex(0xf8d888u, in),
                    1.0f, Align::Right);
        y += fit::kTallyGap;
    }
    // Then the best time, or "A new best!" when this run set it, and the
    // runs won, as the save now holds them.
    y += fit::kBestGap;
    const Save& save = flow.save();
    if (flow.newBest()) {
        brush_.text(kNewBest, left, y, hex(0xffd070u, in));
    } else {
        brush_.text(kBestTime, left, y, hex(0xc8bca8u, in));
        brush_.text(fit::minutesText(save.bestSeconds), right, y,
                    hex(0xf8d888u, in), 1.0f, Align::Right);
    }
    y += fit::kTallyGap;
    brush_.text(kRunsWon, left, y, hex(0xc8bca8u, in));
    brush_.text(std::to_string(save.runsWon), right, y, hex(0xf8d888u, in),
                1.0f, Align::Right);
    // Then the upgrades taken, if any were, in the four columns the cards
    // show them in, by the same code, with fewer than a row's worth set in
    // the middle.
    const auto kinds = static_cast<int32_t>(
        std::count_if(world.upgrades.begin(), world.upgrades.end(),
                      [](int32_t levels) { return levels > 0; }));
    if (kinds > 0) {
        fit::TakenList list = fit::kEndTaken;
        if (kinds < list.columns) {
            list.left += static_cast<float>(list.columns - kinds) *
                         (list.width + list.gap) / 2.0f;
        }
        drawTaken(flow, list, in);
    }
    const float blink = 0.6f + 0.4f * std::sin(time_ * 3.0f);
    brush_.text(flow.canQuit() ? kGoAgainOrQuit : kGoAgain, kMiddleX,
                fit::kGoAgainY, hex(0xf8e8c8u, in * blink), 1.0f,
                Align::Center);
}
