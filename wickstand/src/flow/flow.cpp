// The flow: the presses, the pointer, the cards, the pause screen, the
// sound's switch, the steps that are due each frame, and the tally of a run
// that ends, in the save. The dev screen's presses are in dev.cpp.
#include "flow/flow.h"

#include <algorithm>
#include <cmath>
#include <tuple>

#include "flow/layout.h"

namespace {

// A second, in nanoseconds.
constexpr int64_t kSecond = 1'000'000'000;

// The most steps one frame runs: a quarter of a second's worth.
constexpr int64_t kMostSteps = kStepsPerSecond / 4;

// "For 0.4 seconds after the cards appear, they ignore presses, so a key
// still held from the run can't choose one by mistake", in nanoseconds.
constexpr int64_t kCardsWait = 400'000'000;

// The cards an offer holds are the cards the layout sets out.
static_assert(static_cast<int32_t>(std::tuple_size_v<Offer>) == kCards);

// "After a fall or a win, a press after the first second skips ahead", in
// nanoseconds.
constexpr int64_t kEndWait = kSecond;

// "The results come 3.4 seconds after a fall, or 4.5 seconds after a
// win", in nanoseconds, unless a press skips ahead to them sooner.
constexpr int64_t kFellResults = 3'400'000'000;
constexpr int64_t kWonResults = 4'500'000'000;

// Says whether a run has ended, by a fall or a win.
bool hasEnded(const Run& run) {
    Phase phase = run.phase();
    return phase == Phase::Falling || phase == Phase::Over ||
           phase == Phase::Won;
}

// Returns the seed for the run after one, by the SplitMix64 recipe, so
// that each run differs, while a session's runs all follow from its first.
uint64_t nextSeed(uint64_t seed) {
    uint64_t z = seed + 0x9e3779b97f4a7c15ull;
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ull;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebull;
    return z ^ (z >> 31);
}

} // namespace

// Starts on the title, with a run made from a seed waiting to be lit, and
// the dev screen set to skip to the first ring.
Flow::Flow(uint64_t seed, const Device& device, const Tuning& tuning)
    : tuning_(tuning), run_(seed, tuning), device_(device) {
    dev_.skipTo = static_cast<int32_t>(std::floor(tuning.ringSeconds[0]));
}

// Starts on a device that allows everything but, perhaps, quitting.
Flow::Flow(uint64_t seed, bool canQuit, const Tuning& tuning)
    : Flow(seed, Device{.canQuit = canQuit}, tuning) {}

// Says whether the sound still waits for a first press.
bool Flow::soundWaits() const {
    return device_.soundWaitsForPress && !pressed_ && !save_.soundOff;
}

// Says whether the sound may start now.
bool Flow::soundMayStart() const {
    return !device_.soundWaitsForPress || pressed_;
}

// Notes a press, which may let the sound start, and says whether it's to
// do nothing more, as while the sound still waits.
bool Flow::startsSoundOnly(bool allowsSound) {
    const bool waits = soundWaits();
    if (allowsSound) {
        pressed_ = true;
    }
    return waits;
}

// Acts on a press, by the screen that's up. Choose is Confirm but at a
// run's end, which only Confirm leaves.
void Flow::press(Command command, bool allowsSound) {
    if (startsSoundOnly(allowsSound)) {
        return;
    }
    if (command == Command::Choose) {
        if (hasEnded(run_) && !dev_.up && !paused_) {
            return;
        }
        command = Command::Confirm;
    }
    if (command == Command::Dev) {
        toggleDev();
        return;
    }
    if (dev_.up) {
        pressDev(command);
        return;
    }
    if (command == Command::Mute) {
        toggleSound();
        return;
    }
    if (paused_) {
        pressPaused(command);
        return;
    }
    if ((command == Command::Back || command == Command::Pause) &&
        underWay()) {
        setPaused(true);
        return;
    }
    if (command == Command::Back) {
        quitting_ = device_.canQuit;
        return;
    }
    if (run_.phase() == Phase::Title) {
        run_.light();
        finished();
        return;
    }
    if (hasEnded(run_)) {
        // Enter after the first second skips ahead to the results, and
        // once they're on the screen in full, goes again.
        if (command == Command::Confirm && canGoAgain()) {
            goAgain();
        } else if (command == Command::Confirm && endedFor_ >= kEndWait) {
            skipped_ = true;
        }
        return;
    }
    if (!cardsReady()) {
        return;
    }
    switch (command) {
    case Command::Card1:
        take(0);
        break;
    case Command::Card2:
        take(1);
        break;
    case Command::Card3:
        take(2);
        break;
    case Command::Left:
        picked_ = (picked_ + kCards - 1) % kCards;
        noted_.push_back(Moment::CardMoved);
        break;
    case Command::Right:
        picked_ = (picked_ + 1) % kCards;
        noted_.push_back(Moment::CardMoved);
        break;
    case Command::Confirm:
        take(picked_);
        break;
    default:
        break;
    }
}

// Acts on a press while the pause screen is up: Confirm or Pause goes on,
// Restart starts again, in a new chamber, and Back quits, where the game
// can. Starting again notes no going on, since the new run's lamp being
// lit says what happened.
void Flow::pressPaused(Command command) {
    switch (command) {
    case Command::Confirm:
    case Command::Pause:
        setPaused(false);
        break;
    case Command::Restart:
        goAgain();
        break;
    case Command::Back:
        quitting_ = device_.canQuit;
        break;
    default:
        break;
    }
}

// Pauses the run if it's under way and not paused yet.
void Flow::pauseIfPlaying() {
    if (!paused_ && underWay()) {
        setPaused(true);
    }
}

// Says whether the run is under way: its lamp lit, and not yet ended.
bool Flow::underWay() const {
    Phase phase = run_.phase();
    return phase == Phase::Lighting || phase == Phase::Playing;
}

// Pauses the run, or goes on with it, and notes the moment. A pause holds
// the run, so the next frame's time is dropped, even if it goes on first.
void Flow::setPaused(bool paused) {
    paused_ = paused;
    held_ = held_ || paused;
    noted_.push_back(paused ? Moment::Paused : Moment::Resumed);
}

// Turns the sound off or on, in the save, and notes the moment.
void Flow::toggleSound() {
    save_.soundOff = !save_.soundOff;
    saveChanged_ = true;
    noted_.push_back(save_.soundOff ? Moment::SoundOff : Moment::SoundOn);
}

// Takes the save the game starts with, as no change to it.
void Flow::useSave(const Save& save) {
    save_ = save;
    saveChanged_ = false;
}

// Tallies a run that has just ended in the save, once: how long it lasted,
// in the whole seconds the results show, against the best, and a win.
void Flow::tallyEnd() {
    if (tallied_ || !hasEnded(run_)) {
        return;
    }
    tallied_ = true;
    const int32_t lasted = run_.world().clock / kStepsPerSecond;
    newBest_ = lasted > save_.bestSeconds;
    if (newBest_) {
        save_.bestSeconds = lasted;
        saveChanged_ = true;
    }
    if (run_.phase() == Phase::Won) {
        ++save_.runsWon;
        saveChanged_ = true;
    }
}

// Moves the pointer to a point in the view, and clicks there if asked. A
// click is a press, which may only start the sound.
void Flow::point(Vec2 at, bool click, bool allowsSound) {
    if (click && startsSoundOnly(allowsSound)) {
        return;
    }
    if (!choosing() || dev_.up || paused_) {
        return;
    }
    int32_t card = cardAt(at);
    if (card < 0) {
        return;
    }
    if (card != picked_) {
        picked_ = card;
        noted_.push_back(Moment::CardMoved);
    }
    if (click && cardsReady()) {
        take(card);
    }
}

// Moves on by the real time since the last frame, and runs the steps due.
void Flow::advance(int64_t nanoseconds, Steer steer) {
    // A frame whose time was spent, in part, before the run was paused,
    // and under the pause, drops it all, though the run has gone on since.
    const bool heldSince = held_;
    held_ = false;
    if (dev_.up || paused_) {
        // The run is held while the dev screen or the pause screen is up,
        // and the time is dropped, so that the cards' wait and the wait
        // after a run's end don't run out behind it either.
        owed_ = 0;
        events_ = run_.takeEvents();
        handOverMoments();
        return;
    }
    // No more than a second is taken at once, since anything over a
    // quarter is dropped anyway.
    int64_t elapsed =
        heldSince ? 0 : std::clamp<int64_t>(nanoseconds, 0, kSecond);
    const bool upBefore = resultsUp();
    if (hasEnded(run_)) {
        endedFor_ += elapsed;
    }
    if (choosing()) {
        // The run is held while the cards wait, and the time is dropped.
        cardsUp_ += elapsed;
        owed_ = 0;
    } else {
        // Time is owed in 120ths of a nanosecond, so each step costs
        // exactly a second's worth and no time is lost to rounding.
        owed_ += elapsed * kStepsPerSecond;
        int64_t due = owed_ / kSecond;
        owed_ -= due * kSecond;
        due = std::min(due, kMostSteps);
        for (int64_t i = 0; i < due; ++i) {
            run_.step(steer);
            finished();
            ++steps_;
            if (choosing()) {
                // A new level holds the run, so the rest of the frame's
                // time is dropped.
                owed_ = 0;
                newCards();
                break;
            }
        }
    }
    tallyEnd();
    // The results' words wait for the view to drift up beneath them, and
    // for the scene to settle, so that they never cross it.
    if (upBefore) {
        if (resultsFor_ >= kResultsDrift && sceneSettled()) {
            wordsFor_ += elapsed;
        }
        resultsFor_ += elapsed;
    }
    events_ = run_.takeEvents();
    handOverMoments();
}

// Has a crash log kept ready for the run's record, made ready at once.
void Flow::keepLogReady(ReadyLog* log) {
    ready_ = log;
    finished();
}

// Makes the crash log ready, if one is kept, after a call on the run has
// finished, so that it holds every call that has.
void Flow::finished() {
    if (ready_) {
        ready_->follow(run_.record());
    }
}

// Makes the moments noted since the last frame the ones it reports.
void Flow::handOverMoments() {
    moments_.swap(noted_);
    noted_.clear();
}

// Says whether the cards take presses yet.
bool Flow::cardsReady() const {
    return choosing() && cardsUp_ >= kCardsWait;
}

// Takes the card at a place, and gets the next offer ready if one follows.
void Flow::take(int32_t place) {
    run_.choose(place);
    finished();
    noted_.push_back(Moment::CardTaken);
    if (choosing()) {
        newCards();
    }
}

// Gets new cards ready, with the left one picked.
void Flow::newCards() {
    cardsUp_ = 0;
    picked_ = 0;
}

// Says whether the results are up: once the scene of the run's end has
// played, 3.4 seconds after a fall or 4.5 after a win, or once a press has
// skipped ahead to them.
bool Flow::resultsUp() const {
    if (!hasEnded(run_)) {
        return false;
    }
    const int64_t wait =
        run_.phase() == Phase::Won ? kWonResults : kFellResults;
    return skipped_ || endedFor_ >= wait;
}

// Says whether the scene of a run's end has settled, by the run's steps.
bool Flow::sceneSettled() const {
    if (run_.phase() == Phase::Won) {
        return run_.phaseSteps() >=
               static_cast<int32_t>(tuning_.winSwellSeconds *
                                    static_cast<float>(kStepsPerSecond));
    }
    return run_.phase() == Phase::Over;
}

// Says whether Confirm goes again: once the results are on the screen in
// full.
bool Flow::canGoAgain() const {
    return resultsUp() && wordsFor_ >= kResultsFadeIn;
}

// Starts a new run with the next seed, and lights its lamp at once.
void Flow::goAgain() {
    run_ = Run(nextSeed(run_.record().seed), tuning_);
    run_.light();
    finished();
    steps_ = 0;
    owed_ = 0;
    endedFor_ = 0;
    skipped_ = false;
    resultsFor_ = 0;
    wordsFor_ = 0;
    paused_ = false;
    tallied_ = false;
    newBest_ = false;
    newCards();
}
