// The look of the pause screen, over the dimmed run: its heading, the
// upgrades taken so far with their levels, and how to go on, start again
// or quit; and of the note at the foot of the view, which answers a key,
// such as "Sound off".
#include "look/look.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>

#include "base/easing.h"
#include "look/fit.h"
#include "look/paint.h"
#include "look/words.h"

using namespace paint;

namespace {

// How the note at the foot fades in, holds, and fades out until it's
// gone, in seconds.
constexpr float kNoteIn = 0.15f;
constexpr float kNoteOutFrom = 1.4f;
constexpr float kNoteGone = 2.0f;

} // namespace

// Draws the pause screen over the dimmed run: "Paused", the upgrades taken
// so far, and how to go on, start again or quit, leaving out the quit
// where the game can't, as in the browser.
void Look::drawPause(const Flow& flow) {
    brush_.rect(0.0f, 0.0f, static_cast<float>(kViewWidth),
                static_cast<float>(kViewHeight),
                SDL_FColor{0.0f, 0.0f, 0.0f, 0.6f});
    brush_.text(kPaused, kMiddleX, 44.0f, hex(0xffd88au),
                fit::kHeadingScale, Align::Center);
    brush_.text(kUpgradesTaken, kMiddleX, 84.0f, hex(0xd8c8b0u), 1.0f,
                Align::Center);
    drawTaken(flow, fit::kPauseTaken);
    brush_.text(flow.canQuit() ? kPauseKeys : kPauseKeysNoQuit, kMiddleX,
                fit::kPauseKeysY, hex(0xa89a88u), 1.0f, Align::Center);
}

// Draws the upgrades taken so far in a list's columns, a row at a time
// from the left, faded by a share from 0 to 1: each one's icon, its name,
// and its levels, out of its most where it has one. Field Dressing, which
// can be taken any number of times, shows only how many. With none taken,
// it says so.
void Look::drawTaken(const Flow& flow, const fit::TakenList& list,
                     float alpha) {
    const World& world = flow.run().world();
    const int32_t columns = std::max(1, list.columns);
    int32_t shown = 0;
    for (size_t index = 0; index < world.upgrades.size(); ++index) {
        const int32_t taken = world.upgrades[index];
        if (taken <= 0) {
            continue;
        }
        const float x = list.left + static_cast<float>(shown % columns) *
                                        (list.width + list.gap);
        const float y =
            list.top + static_cast<float>(shown / columns) * list.rowGap;
        const auto icon = static_cast<Picture>(
            kPictures - kIcons + static_cast<int32_t>(index));
        brush_.picture(icon, x, y, SDL_FColor{1.0f, 1.0f, 1.0f, alpha});
        brush_.text(kUpgradeNames[index], x + fit::kTakenNameX, y + 5.0f,
                    hex(0xe8dcc8u, alpha));
        const int32_t most = flow.tuning().mostLevels[index];
        std::string levels = std::to_string(taken);
        if (most > 0) {
            levels += "/" + std::to_string(most);
        }
        brush_.text(levels, x + list.width, y + 5.0f, hex(0xf2b640u, alpha),
                    1.0f, Align::Right);
        ++shown;
    }
    if (shown == 0) {
        brush_.text(kNoUpgrades, kMiddleX, list.top + 5.0f,
                    hex(0x8a7a6au, alpha), 1.0f, Align::Center);
    }
}

// Draws the note at the foot of the view, fading in and out, on any
// screen, until it's gone.
void Look::drawNote() {
    if (!note_) {
        return;
    }
    const float shown = note_->shown;
    if (shown >= kNoteGone) {
        note_.reset();
        return;
    }
    const float share = smoothstep(0.0f, kNoteIn, shown) *
                        (1.0f - smoothstep(kNoteOutFrom, kNoteGone, shown));
    brush_.text(note_->words, kMiddleX, fit::kNoteY, hex(0xf0e4ccu, share),
                1.0f, Align::Center);
}
