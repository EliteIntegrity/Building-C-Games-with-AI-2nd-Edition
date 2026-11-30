// The look of the dev screen, for us rather than the player: a panel over
// the dimmed run, which shows the run's seed, the steps it has taken, the
// time on its clock, its fingerprint and what's out, then the dev screen's
// lines with what each is set to, how its last save went, saved beside the
// game or handed over as a download, as the device has it, and how to use
// it.
#include "look/look.h"

#include <SDL3/SDL.h>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>

#include "look/fit.h"
#include "look/paint.h"
#include "look/words.h"

using namespace paint;

namespace {

// How far apart the dev screen's lines are.
constexpr float kLineGap = 12.0f;

// The gap between two of the things a line of its words shows.
constexpr char kApart[] = "   ";

// Writes the time on the run's clock as minutes, seconds and hundredths,
// such as 2:30.42, as the replay tool does.
std::string clockText(int32_t clock) {
    int32_t seconds = clock / kStepsPerSecond;
    int32_t hundredths = clock % kStepsPerSecond * 100 / kStepsPerSecond;
    char text[24];
    SDL_snprintf(text, sizeof text, "%d:%02d.%02d", seconds / 60,
                 seconds % 60, hundredths);
    return text;
}

// Writes a time in whole seconds as minutes and seconds, such as 2:30.
std::string secondsText(int32_t seconds) {
    char text[24];
    SDL_snprintf(text, sizeof text, "%d:%02d", seconds / 60, seconds % 60);
    return text;
}

// Writes a fingerprint as a .fingerprint file and the replay tool write
// it: 16 lowercase hexadecimal digits.
std::string fingerprintText(uint64_t fingerprint) {
    char text[24];
    SDL_snprintf(text, sizeof text, "%016" SDL_PRIx64, fingerprint);
    return text;
}

// Returns a word followed by a number, such as "Bats 2".
std::string counted(const char* word, uint64_t count) {
    return std::string(word) + " " + std::to_string(count);
}

// Returns the words of one of the dev screen's lines, with what it's set
// to: the health with the caver's most, the upgrade with the levels taken
// of it and its most, when it has one, and the time.
std::string lineWords(const Flow& flow, DevLine line) {
    const DevScreen& dev = flow.dev();
    const World& world = flow.run().world();
    switch (line) {
    case DevLine::Health: {
        const auto most = static_cast<int32_t>(world.caver.maxHealth);
        return std::string(kDevSetHealth) + " " +
               std::to_string(dev.health) + "/" + std::to_string(most);
    }
    case DevLine::Give: {
        const auto index = static_cast<size_t>(dev.upgrade);
        std::string levels = std::to_string(world.upgrades[index]);
        const int32_t most = flow.tuning().mostLevels[index];
        if (most > 0) {
            levels += "/" + std::to_string(most);
        }
        return std::string(kDevGive) + " " + kUpgradeNames[index] + " (" +
               levels + ")";
    }
    case DevLine::Skip:
        return std::string(kDevSkipTo) + " " + secondsText(dev.skipTo);
    case DevLine::Save:
        break;
    }
    return kDevSave;
}

} // namespace

// Draws the dev screen over the dimmed run, in the game's own font.
void Look::drawDev(const Flow& flow) {
    const Run& run = flow.run();
    const World& world = run.world();
    const DevScreen& dev = flow.dev();
    const SDL_FColor words = hex(0xf0e4ccu);
    const SDL_FColor dim = hex(0xa89c8au);
    const SDL_FColor gold = hex(0xf8c860u);

    brush_.rect(0.0f, 0.0f, static_cast<float>(kViewWidth),
                static_cast<float>(kViewHeight),
                SDL_FColor{0.0f, 0.0f, 0.0f, 0.7f});
    brush_.rect(fit::kPanelX, fit::kPanelY, fit::kPanelWidth,
                fit::kPanelHeight, hex(0x6c5c4eu));
    brush_.rect(fit::kPanelX + 1.0f, fit::kPanelY + 1.0f,
                fit::kPanelWidth - 2.0f, fit::kPanelHeight - 2.0f,
                hex(0x28201eu));

    const float x = fit::kPanelX + fit::kPanelInset;
    float y = fit::kPanelY + fit::kPanelInset;
    brush_.text(kDevHeading, x, y, gold);
    y += 2.0f * kLineGap;

    // The run: its seed, the steps it has taken, the time on its clock,
    // its fingerprint, and the creatures and sparks out.
    brush_.text(counted(kDevSeed, run.record().seed), x, y, words);
    y += kLineGap;
    brush_.text(counted(kDevStep, static_cast<uint64_t>(flow.steps())) +
                    kApart + kDevTime + " " + clockText(world.clock),
                x, y, words);
    y += kLineGap;
    brush_.text(std::string(kDevFingerprint) + " " +
                    fingerprintText(run.fingerprint()),
                x, y, words);
    y += kLineGap;
    brush_.text(counted(kDevCrawlers, world.crawlers.size()) + kApart +
                    counted(kDevBats, world.bats.size()) + kApart +
                    counted(kDevSparks, world.sparks.size()),
                x, y, words);
    y += 2.0f * kLineGap;

    // Its lines: the picked one marked in gold, and the commands dim while
    // they don't act on the run, though saving always does.
    const bool acting = flow.devCommandsAct();
    const float indent = x + 10.0f;
    for (int32_t place = 0; place < kDevLines; ++place) {
        const auto line = static_cast<DevLine>(place);
        const bool picked = dev.line == line;
        const bool quiet = line != DevLine::Save && !acting;
        if (picked) {
            brush_.text(">", x, y, gold);
        }
        brush_.text(lineWords(flow, line), indent, y,
                    quiet ? dim : (picked ? gold : words));
        y += kLineGap;
    }
    if (!acting) {
        brush_.text(kDevOnlyInPlay, indent, y, dim);
    }
    y += 2.0f * kLineGap;

    // How the last save went: the name it went under, beside the game or
    // as a download, or that it failed.
    if (dev.saveFailed) {
        brush_.text(kDevNotSaved, x, y, hex(0xec6858u));
    } else if (!dev.savedAs.empty()) {
        brush_.text(flow.device().recordsDownload ? kDevDownloadedAs
                                                  : kDevSavedAs,
                    x, y, words);
        brush_.text(dev.savedAs, x, y + kLineGap, gold);
    }

    // How to use it, at the panel's foot.
    const float foot = fit::kPanelY + fit::kPanelHeight - fit::kPanelInset -
                       static_cast<float>(kLetterHeight) - kLineGap;
    brush_.text(kDevHowToPick, x, foot, dim);
    brush_.text(kDevHowToDo, x, foot + kLineGap, dim);
}
