// Runs played by the bot, one at a time or in a batch: each from its seed
// to its end, on the fixed step, through the flow, with no window and no
// sound, and what each run did, read from its events, as a line of a
// summary.
#pragma once

#include <array>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "base/rng.h"
#include "bot/bot.h"
#include "flow/flow.h"
#include "rules/record.h"
#include "rules/tuning.h"
#include "rules/world.h"

// The real time each of the bot's frames moves the flow on by, in
// nanoseconds: a step's worth, rounded up, so that every frame runs one
// step. The 80 120ths of a nanosecond over that each frame are owed would
// take some twelve million frames to add up to a second step.
inline constexpr int64_t kBotFrame = 8'333'334;

// The stream of random numbers the cards are taken by, beside the seed,
// when a plan takes them at random.
inline constexpr uint64_t kCardStream = 0xca2d5;

// How a run the bot played ended.
enum class Ending : uint8_t {
    Won,         // it held out to the end of the run's time
    Fell,        // its health reached 0
    StillGoing,  // it hadn't ended by the time it should have
    Crashed,     // something it ran threw, or failed
};

// What hurt the caver, by the kind of creature, in the order of
// CreatureKind: Pale Crawlers, Elder Crawlers and Drip Bats.
using DamageBy = std::array<float, 3>;

// What one run the bot played did, for its line in the summary.
struct RunReport {
    uint64_t seed = 0;
    Ending ending = Ending::StillGoing;
    int32_t clock = 0;        // the run's clock as it ended, in steps
    int64_t frames = 0;       // the frames played, one step's time each
    int32_t level = 1;        // the level reached
    DamageBy damageBy{};      // the damage each kind of creature dealt
    UpgradeLevels taken{};    // the levels taken of each upgrade
    // How many times the upgrade leaned from had to be taken all the same,
    // since every card offered was that one.
    int32_t forced = 0;
    std::string why;          // for a crash: what went wrong
    Record record;            // the run's record, as far as it went
};

// Called before each frame of a run, with the flow, which may throw: for
// the tests, to stand for a run that crashes.
using Trouble = std::function<void(const Flow&)>;

// Who plays a run: the bot, or one of the two it's measured against. All
// three take the cards by the bot's rules.
enum class Player : uint8_t {
    Bot,         // the bot, walking by its rules
    StandStill,  // stands still the whole run
    Chance,      // walks by chance, one of the nine ways the keys give,
                 // the standing still among them, drawn afresh each half
                 // second from the run's seed
};

// How a run is to be played: by whom, leaning which way, taking the other
// cards by the bot's rules or at random, by which numbers, and for how long
// at most, in frames, or 0 for mostFramesFor the numbers.
struct Plan {
    Player player = Player::Bot;
    Lean lean;
    bool randomCards = false;  // whether the cards are taken at random, as
                               // randomCard draws them, rather than by the
                               // bot's rules
    Tuning tuning;
    int64_t mostFrames = 0;
    Trouble trouble;  // for the tests: called before each frame
};

// One run played by the bot, or by one it's measured against, a frame at a
// time, through the flow, on a device that allows everything, as Windows
// does.
class BotRun {
public:
    // Makes a run on the title from a seed, to be played as plan says.
    BotRun(uint64_t seed, const Plan& plan);

    // Plays a frame: the player sees the screen, remembering the last, and
    // presses what it decides of the screen as it was a reaction time ago,
    // as Bot has it, or for a plan that takes the cards at random, the card
    // randomCard draws in its place, drawn only for a press the cards take,
    // and the flow moves on by a step's time, with the caver steered by
    // the keys it holds. It tallies what hurt the caver from the frame's
    // events, and counts a card it had to take against its lean.
    void frame();

    // Says whether the run has ended, by a fall or a win.
    bool ended() const;

    // Returns the flow the run is played in.
    const Flow& flow() const { return flow_; }

    // Returns what the run has done so far, ended or not.
    RunReport report() const;

private:
    Flow flow_;
    Player player_ = Player::Bot;
    Bot bot_;               // the bot, which takes the cards for all three
    Sight seen_;            // what it saw last frame, for eyes in a blink
    uint64_t seed_ = 0;
    Rng chance_;            // the chance the Chance player walks by
    Orders walking_;        // the keys the Chance player holds
    bool randomCards_ = false;
    Lean lean_;             // the lean, which random cards keep to
    Rng cardChance_;        // the chance the cards are taken by, at random
    int64_t frames_ = 0;
    DamageBy damageBy_{};
    int32_t forced_ = 0;    // cards taken against the lean, since all were
};

// Returns the place of a card drawn at random from an offer, 0 to 2 from
// the left, as a lean keeps to it: the upgrade leaned toward whenever it's
// offered, with no draw, or else one draw among the cards that aren't the
// upgrade leaned from. If every card is that one, it draws nothing and
// gives nothing, and the card the bot's rules take, which must be that
// one, stands.
std::optional<int32_t> randomCard(const Offer& offer, const Lean& lean,
                                  Rng& chance);

// Returns the most frames a run may take before it counts as still going:
// its time, and a minute more for the lamp, the cards and the end.
int64_t mostFramesFor(const Tuning& tuning);

// Plays a run from a seed to its end, as plan says, or until it has taken
// the most frames the plan allows, when it's still going. Anything the run
// throws, the plan's trouble's throws among them, ends it as a crash,
// saying what it threw, with its record as far as it went.
RunReport playRun(uint64_t seed, const Plan& plan = Plan{});

// Returns a player's name, as the batch tool writes it and reads it: bot,
// still or chance.
std::string_view playerName(Player player);

// Returns the player a name names, or nothing if it names none.
std::optional<Player> playerNamed(std::string_view name);

// Returns an upgrade's name, as the batch tool writes it and reads it, such
// as quick_hands.
std::string_view upgradeName(Upgrade upgrade);

// Returns the upgrade a name names, or nothing if it names none.
std::optional<Upgrade> upgradeNamed(std::string_view name);

// Returns the seed a text names, as the batch tool reads one: any whole
// number a seed can be, from 0 to the most 64 bits hold, in figures alone,
// or nothing.
std::optional<uint64_t> seedNamed(std::string_view text);

// Returns how many runs a text names, as the batch tool reads it: a whole
// number from 1 to the most a count of runs holds, in figures alone, or
// nothing.
std::optional<int64_t> runsNamed(std::string_view text);

// Says whether a number of runs from a first seed fits: whether its last
// seed is still a seed, rather than wrapping past the most there is back
// to 0.
bool seedsFit(uint64_t first, int64_t runs);

// Writes a run's line for the summary: its seed, how it ended and when,
// with the clock's own steps, what went wrong if it crashed, the level it
// reached, what hurt it most, the upgrades it took, and any it had to take
// against its lean, such as "seed 7: fell at 6:12 (44690 steps), level 9,
// hurt most by pale crawlers, 61% of 88, took quick_hands 2, bright_lamp
// 1".
std::string lineFor(const RunReport& report);

// Writes the summary's last lines for a batch's runs: how many won, fell,
// were still going and crashed, naming the seeds of any still going or
// crashed; how long they lasted; what hurt the caver, and how much; and
// the level they reached.
std::string closingOf(const std::vector<RunReport>& reports);

// Writes a time on a run's clock, in steps, as minutes and seconds, such
// as 6:12.
std::string clockText(int32_t steps);
