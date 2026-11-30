// The flow's dev screen, for us rather than the player: the presses that
// pick its lines and change them, the commands it makes on the run, and the
// record it asks the app to save, or to hand over as a download, so that a
// bug found in play shrinks to a seed and a record.
#include "flow/flow.h"

#include <algorithm>
#include <cmath>
#include <string>

namespace {

// How much Left and Right change the health the dev screen sets.
constexpr int32_t kHealthNotch = 5;

// How much Left and Right change the time it skips to, in seconds.
constexpr int32_t kSkipNotch = 15;

// Keeps a whole number within 0 and a most, or at 0 if the most is less.
int32_t keepWithin(int32_t value, int32_t most) {
    return std::clamp(value, 0, std::max(most, 0));
}

} // namespace

// Says whether the dev screen's commands act on the run now.
bool Flow::devCommandsAct() const {
    return run_.phase() == Phase::Playing && !choosing();
}

// Returns the name the dev screen saves the run's record under, from its
// seed, its steps and its calls.
std::string Flow::recordName() const {
    const Record& record = run_.record();
    return "seed-" + std::to_string(record.seed) + "-step-" +
           std::to_string(steps()) + "-call-" +
           std::to_string(record.calls.size()) + ".txt";
}

// Tells the dev screen how the save it asked for went.
void Flow::recordSaved(const std::string& name) {
    dev_.saveWanted = false;
    dev_.savedAs = name;
    dev_.saveFailed = name.empty();
}

// Brings up the dev screen, with its health set to the caver's and no note
// of a save, or takes it down.
void Flow::toggleDev() {
    dev_.up = !dev_.up;
    if (dev_.up) {
        dev_.health =
            static_cast<int32_t>(std::floor(run_.world().caver.health));
        dev_.savedAs.clear();
        dev_.saveFailed = false;
    }
}

// Acts on a press while the dev screen is up: Up and Down pick a line,
// coming round at either end, Left and Right change it, Confirm does it,
// and Back takes the screen down.
void Flow::pressDev(Command command) {
    const auto line = static_cast<int32_t>(dev_.line);
    switch (command) {
    case Command::Back:
        dev_.up = false;
        break;
    case Command::Up:
        dev_.line = static_cast<DevLine>((line + kDevLines - 1) % kDevLines);
        break;
    case Command::Down:
        dev_.line = static_cast<DevLine>((line + 1) % kDevLines);
        break;
    case Command::Left:
        changeDev(-1);
        break;
    case Command::Right:
        changeDev(1);
        break;
    case Command::Confirm:
        doDevLine();
        break;
    default:
        break;
    }
}

// Changes what the picked line is set to by a notch: the health within 0
// and the caver's most, the upgrade round them all, and the time within
// 0:00 and the run's length.
void Flow::changeDev(int32_t way) {
    switch (dev_.line) {
    case DevLine::Health: {
        const auto most =
            static_cast<int32_t>(std::floor(run_.world().caver.maxHealth));
        dev_.health = keepWithin(dev_.health + way * kHealthNotch, most);
        break;
    }
    case DevLine::Give: {
        const auto next = static_cast<int32_t>(dev_.upgrade) + way;
        dev_.upgrade =
            static_cast<Upgrade>((next + kUpgradeCount) % kUpgradeCount);
        break;
    }
    case DevLine::Skip: {
        const auto end = static_cast<int32_t>(std::floor(tuning_.runSeconds));
        dev_.skipTo = keepWithin(dev_.skipTo + way * kSkipNotch, end);
        break;
    }
    case DevLine::Save:
        break;
    }
    finished();
}

// Does what the picked line says: makes its command on the run, if the
// commands act now, or asks the app to save the record so far, as the
// device saves records, whenever the screen is up.
void Flow::doDevLine() {
    if (dev_.line == DevLine::Save) {
        dev_.saveWanted = true;
        dev_.savedAs.clear();
        dev_.saveFailed = false;
        return;
    }
    if (!devCommandsAct()) {
        return;
    }
    switch (dev_.line) {
    case DevLine::Health:
        run_.setHealth(dev_.health);
        break;
    case DevLine::Give:
        run_.giveUpgrade(dev_.upgrade);
        break;
    case DevLine::Skip:
        run_.skipTo(dev_.skipTo);
        break;
    case DevLine::Save:
        break;
    }
}
