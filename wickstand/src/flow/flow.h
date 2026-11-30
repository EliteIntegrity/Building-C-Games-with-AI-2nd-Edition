// The flow: which screen is up, what each press does there, and the run's
// steps. It takes commands, the pointer and real time, and never sees SDL.
#pragma once

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "base/vec2.h"
#include "flow/commands.h"
#include "flow/crash.h"
#include "flow/device.h"
#include "flow/save.h"
#include "rules/events.h"
#include "rules/run.h"
#include "rules/tuning.h"
#include "rules/world.h"

// How long the view takes to drift up as the results come, so that the
// caver lies below them, and then how long their words take to fade in,
// in nanoseconds. Confirm goes again only once they're in full.
inline constexpr int64_t kResultsDrift = 1'000'000'000;
inline constexpr int64_t kResultsFadeIn = 400'000'000;

// The moments only the menus know of, which the flow notes for the sound
// and the look, as the run's events tell them what happened in play.
enum class Moment : uint8_t {
    CardMoved,  // another card was picked while the cards were up
    CardTaken,  // a card was taken
    Paused,     // the run was paused
    Resumed,    // the run went on after a pause
    SoundOff,   // the sound was turned off
    SoundOn,    // the sound was turned back on
};

// The lines of the dev screen that can be picked, from the top: its three
// commands on the run, and saving the run's record so far.
enum class DevLine : uint8_t {
    Health,  // sets the caver's health
    Give,    // gives the caver a level of an upgrade
    Skip,    // skips the clock ahead to a time
    Save,    // saves the run's record so far
};

// How many lines of the dev screen can be picked.
inline constexpr int32_t kDevLines = 4;

// The dev screen, for us rather than the player, which shrinks a bug found
// in play to a seed and a record: whether it's up, the line that's picked,
// what each of its lines is set to, and how its last save went. What it
// shows of the run, the look reads from the run itself.
struct DevScreen {
    bool up = false;                         // whether it's up
    DevLine line = DevLine::Health;          // the line that's picked
    int32_t health = 0;                      // the health it sets
    Upgrade upgrade = Upgrade::quick_hands;  // the upgrade it gives
    int32_t skipTo = 0;       // the time it skips to, in whole seconds
    bool saveWanted = false;  // whether it waits for the app to save
    std::string savedAs;      // the name the last save went under, if any
    bool saveFailed = false;  // whether the last save couldn't be made
};

// Which screen is up, what each press does there, and the run's steps.
class Flow {
public:
    // Starts on the title, with a run made from a seed waiting to be lit,
    // played by the numbers in tuning, on a device that allows what the
    // app says it does.
    Flow(uint64_t seed, const Device& device, const Tuning& tuning = Tuning{});

    // Starts as the constructor above does, on a device that allows
    // everything but, if canQuit is false, quitting: the tests' shorthand,
    // which those of the sound's front, in the contract, make one with.
    Flow(uint64_t seed, bool canQuit, const Tuning& tuning = Tuning{});

    // Acts on a press. Where the sound waits for a first press, as in a
    // browser, a press that lets it start, as allowsSound says, starts it
    // and does nothing more, and one that doesn't, such as Escape, which no
    // browser counts, does nothing at all, so the title goes on asking for
    // one. A press that lets the sound start lets it start later too, with
    // the sound off in the save, though it then acts as usual. Otherwise: on
    // the title, Back quits, and any other press but Mute lights the lamp.
    // While the run is under way, the lamp lit and the run not yet ended,
    // Back or Pause pauses it, the cards up or not, and on the pause
    // screen, Confirm or Pause goes on, Restart starts again and Back
    // quits. While the cards are up, 1, 2 and 3 take a card, Left and
    // Right pick one, and Confirm takes the one that's picked, though the
    // cards ignore every press for 0.4 seconds after they appear. Choose
    // does as Confirm does, but at a run's end, where it does nothing.
    // Once a run has ended, Back quits, and Confirm after the first second
    // skips ahead to the results, if they aren't up yet, and goes again
    // once they're on the screen in full.
    // On any screen, Mute turns the sound off or on, and the save keeps
    // which. Whatever is up, Dev brings up the dev screen, or takes it
    // down, and while it's up, every press goes to it: Up and Down pick a
    // line, Left and Right change what it's set to, Confirm does what it
    // says, and Back takes it down. Quitting is only where the device
    // allows it.
    void press(Command command, bool allowsSound = true);

    // Pauses the run if it's under way and not paused yet, as when the
    // window loses focus or is hidden, as a browser's page is when its tab
    // is out of sight, and otherwise changes nothing.
    void pauseIfPlaying();

    // Moves the pointer to a point in the view, in the view's own pixels,
    // and clicks there if click is true. A click is a press for the sound,
    // as press() says, with allowsSound saying whether it lets the sound
    // start. While the cards are up, pointing at a card picks it,
    // and clicking one takes it, once it takes presses, though not while
    // the dev screen is up.
    void point(Vec2 at, bool click, bool allowsSound = true);

    // Moves on by the real time since the last frame, in nanoseconds, and
    // runs the steps that are due, with the caver steered by steer. A frame
    // runs at most a quarter of a second's steps, so a long stall drops
    // time rather than racing to catch it up. While the cards, the pause
    // screen or the dev screen are up, the run is held, and the time that
    // passes is dropped, and while the pause screen or the dev screen is
    // up, so is the screens' own time. So is all of the first frame's time
    // after the run was paused, even if it has gone on since, as when a
    // hidden page is shown and the run goes on before a frame comes, since
    // that time was spent before and under the pause. The frame in which a
    // run ends, by a fall or a win, tallies it in the save: a longer time
    // than the best is a new best, and a win is one more run won.
    void advance(int64_t nanoseconds, Steer steer);

    // Returns the current run, for drawing it.
    const Run& run() const { return run_; }

    // Returns the numbers the flow's runs play by, for drawing them.
    const Tuning& tuning() const { return tuning_; }

    // Returns what the run reported over the last frame, its presses and
    // its steps, for the look and the sound to react to.
    const std::vector<Event>& events() const { return events_; }

    // Returns the moments the flow noted over the last frame, in the order
    // they came, for the look and the sound to react to.
    const std::vector<Moment>& moments() const { return moments_; }

    // Says whether the cards are up: a new level's offer, waiting to be
    // chosen, with the run held.
    bool choosing() const { return run_.offer().has_value(); }

    // Says whether the cards take presses yet, which they do once they've
    // been up for 0.4 seconds.
    bool cardsReady() const;

    // Returns the card that's picked while the cards are up: 0 for the
    // left card, 1 for the middle and 2 for the right.
    int32_t picked() const { return picked_; }

    // Says whether the results are up, with the view drifting up beneath
    // them. They come once the run has ended, by a fall or a win, and the
    // scene of its end has played, 3.4 seconds after a fall or 4.5 after
    // a win, or sooner, once Confirm after the first second has skipped
    // ahead to them.
    bool resultsUp() const;

    // Returns how long the results have been up, in nanoseconds, by the
    // frames' time, which the view drifts up by, over kResultsDrift.
    int64_t resultsFor() const { return resultsFor_; }

    // Returns how long the results' words have been fading in, in
    // nanoseconds, by the frames' time. They wait for the view to drift
    // up, and for the scene of the run's end to settle, by the run's own
    // steps, however the frames came: after a fall, until the lamp is out,
    // and after a win, until its light has swelled.
    int64_t wordsFor() const { return wordsFor_; }

    // Says whether Confirm goes again: straight into a new run, in a new
    // chamber, with its lamp lit. It does once the results' words are on
    // the screen in full, kResultsFadeIn after they began to fade in.
    bool canGoAgain() const;

    // Says whether the player has asked to quit, where the game can.
    bool quitting() const { return quitting_; }

    // Returns what the device the game is played on allows.
    const Device& device() const { return device_; }

    // Says whether the game can quit, which it can't in the browser, so
    // that the screens leave out their quit lines there.
    bool canQuit() const { return device_.canQuit; }

    // Says whether the sound still waits for a first press, as it does
    // where the device plays none until a key or a button is pressed, so
    // that the title says so. It waits only while the save has the sound
    // on, since with it off there's nothing to wait for.
    bool soundWaits() const;

    // Says whether the sound may start now, so that the app may open the
    // speakers: at once where the device allows it, and elsewhere once a
    // key or a button has been pressed.
    bool soundMayStart() const;

    // Says whether the run is paused, with the pause screen up.
    bool paused() const { return paused_; }

    // Returns what's kept between sessions, as it stands: the best time,
    // the runs won and whether the sound is off.
    const Save& save() const { return save_; }

    // Takes the save the game starts with, as the app read it, which
    // counts as no change to it.
    void useSave(const Save& save);

    // Says whether the save has changed since it was taken or last
    // written, so that the app should write it.
    bool saveChanged() const { return saveChanged_; }

    // Tells the flow the app has written the save, or tried to.
    void saveWritten() { saveChanged_ = false; }

    // Says whether the run that has ended set a new best time, for the
    // results' "A new best!", which a run that only equals the best
    // doesn't.
    bool newBest() const { return newBest_; }

    // Says whether the dev screen is up.
    bool devUp() const { return dev_.up; }

    // Returns the dev screen, for drawing it.
    const DevScreen& dev() const { return dev_; }

    // Says whether the dev screen's commands act on the run now, which
    // they do, as the run's own say, only while it's being played and no
    // offer waits. At other times, Confirm on one of them makes no call.
    bool devCommandsAct() const;

    // Returns how many steps the current run has taken, held ones and all,
    // as its record counts them, which is how a replay finds a moment, and
    // what the eyes on the screen blink by.
    int64_t steps() const { return steps_; }

    // Says whether the dev screen asks for the run's record so far to be
    // saved, which only the app can do: beside the game's program, or as a
    // download where the device has the dev screen hand records over.
    bool saveWanted() const { return dev_.saveWanted; }

    // Returns the name the dev screen saves the run's record under: its
    // seed, the steps taken and the calls its record holds, one to a line,
    // such as seed-7-step-18001-call-240.txt. Every call made on the run
    // adds to the steps or the calls, and neither ever falls, so two
    // records saved from one run that differ never share a name.
    std::string recordName() const;

    // Tells the dev screen the run's record has been saved, by the name it
    // was saved under, as it's to be shown, or that it couldn't be, by no
    // name at all.
    void recordSaved(const std::string& name);

    // Tells the flow that the last session ended on an error the game
    // didn't expect, and where its crash log is now, such as
    // %APPDATA%/Wickstand/Wickstand/crash-1.txt, for the title to say.
    void tellCrash(std::string where) { crashTold_ = std::move(where); }

    // Returns where the last session's crash log is, for the title to say,
    // or an empty name if it ended without one.
    const std::string& crashTold() const { return crashTold_; }

    // Has a crash log kept ready, as the app keeps one for an error to
    // write out: after every call the flow makes on the run that finishes,
    // the log follows the run's record, so that it holds the record to its
    // last finished call, and a call an error came in is never in it. It
    // follows the record at once too, and nothing, given none.
    void keepLogReady(ReadyLog* log);

private:
    // Makes the crash log ready, if one is kept, after a call on the run
    // has finished.
    void finished();

    // Notes a key or a button pressed, which lets the sound start if
    // allowsSound says so, and says whether the press is to do nothing
    // more, as it isn't while the sound still waits for one.
    bool startsSoundOnly(bool allowsSound);

    // Brings up the dev screen, with its health set to the caver's, or
    // takes it down.
    void toggleDev();

    // Acts on a press while the dev screen is up.
    void pressDev(Command command);

    // Acts on a press while the pause screen is up.
    void pressPaused(Command command);

    // Says whether the run is under way: its lamp lit, and not yet ended.
    bool underWay() const;

    // Says whether the scene of a run's end has settled, by the run's own
    // steps: after a fall, the lamp out, and after a win, its light
    // swelled, so that the results' words may fade in.
    bool sceneSettled() const;

    // Pauses the run, or goes on with it, and notes the moment.
    void setPaused(bool paused);

    // Turns the sound off or on, in the save, and notes the moment.
    void toggleSound();

    // Tallies a run that has just ended in the save, once.
    void tallyEnd();

    // Changes what the picked line of the dev screen is set to by a notch,
    // one way or the other: -1 for down, and 1 for up.
    void changeDev(int32_t way);

    // Does what the picked line of the dev screen says.
    void doDevLine();

    // Takes the card at a place, and gets the next offer's cards ready if
    // one follows.
    void take(int32_t place);

    // Makes the moments noted since the last frame the ones moments()
    // returns, as a frame ends.
    void handOverMoments();

    // Gets new cards ready: none picked but the left one, and the wait
    // before they take presses begun again.
    void newCards();

    // Starts a new run, with the seed that follows the last run's, and
    // lights its lamp at once, unpaused, with nothing of it tallied yet.
    void goAgain();

    Tuning tuning_;              // the numbers its runs play by
    Run run_;
    std::vector<Event> events_;  // what the run reported over the last frame
    std::vector<Moment> moments_;  // the moments noted over the last frame
    std::vector<Moment> noted_;    // the moments noted since then
    Device device_;         // what the device the game is on allows
    bool pressed_ = false;  // whether a press has let the sound start
    bool held_ = false;     // whether the run was paused since the last
                            // frame, though it may have gone on since
    bool quitting_ = false;
    int64_t owed_ = 0;      // real time not yet stepped, in 120ths of a ns
    int64_t cardsUp_ = 0;   // real time the cards have been up, in ns
    int32_t picked_ = 0;    // the card that's picked while they're up
    int64_t endedFor_ = 0;  // real time since the run ended, in ns
    bool skipped_ = false;  // whether a press skipped ahead to the results
    int64_t resultsFor_ = 0;  // real time the results have been up, in ns
    int64_t wordsFor_ = 0;    // real time their words have faded in, in ns
    int64_t steps_ = 0;     // the steps the current run has taken
    DevScreen dev_;         // the dev screen, for us rather than the player
    bool paused_ = false;   // whether the pause screen is up
    Save save_;             // what's kept between sessions
    bool saveChanged_ = false;  // whether it has changed since written
    bool tallied_ = false;  // whether the run's end is in the save yet
    bool newBest_ = false;  // whether the run's end set a new best
    std::string crashTold_;  // where the last session's crash log is
    ReadyLog* ready_ = nullptr;  // the crash log kept ready, if one is
};
