// Runs played by the bot through the flow, a frame at a time, and what
// each did, read from the flow's events and the world as it ended, written
// as a line of the batch tool's summary.
#include "bot/batch.h"

#include <charconv>
#include <cmath>
#include <cstdio>
#include <exception>
#include <limits>
#include <system_error>

#include "bot/see.h"
#include "rules/events.h"
#include "rules/run.h"

namespace {

// The upgrades' names, as the batch tool writes and reads them, in the
// order of Upgrade.
constexpr std::array<std::string_view, kUpgradeCount> kUpgradeNames = {
    "quick_hands", "heavy_pick", "bright_lamp", "wide_swing",
    "long_haft",   "light_boots", "stout_heart", "lodestone",
    "hot_wick",    "backswing",  "second_wind", "field_dressing",
};

// The kinds of creature, as a summary names them, in the order of
// CreatureKind.
constexpr std::array<std::string_view, 3> kHurtNames = {
    "pale crawlers", "elder crawlers", "drip bats"};

// The players' names, as the batch tool writes and reads them, in the
// order of Player.
constexpr std::array<std::string_view, 3> kPlayerNames = {"bot", "still",
                                                          "chance"};

// The Chance player's stream of random numbers, beside the seed.
constexpr uint64_t kChanceStream = 0xc4a9ce;

// Says whether a press takes a card by its place.
bool takesACard(Command press) {
    return press == Command::Card1 || press == Command::Card2 ||
           press == Command::Card3;
}

// How often the Chance player draws a new way to walk: each half second.
constexpr int64_t kChanceFrames = kStepsPerSecond / 2;

// Returns the words for how a run ended.
std::string_view endingText(Ending ending) {
    switch (ending) {
    case Ending::Won:
        return "won";
    case Ending::Fell:
        return "fell";
    case Ending::StillGoing:
        return "still going";
    default:
        return "crashed";
    }
}

} // namespace

// Makes a run on the title from a seed, to be played as a plan says, with
// the Chance player's chance in a stream of the seed's own.
BotRun::BotRun(uint64_t seed, const Plan& plan)
    : flow_(seed, Device{}, plan.tuning), player_(plan.player),
      bot_(plan.lean), seed_(seed), chance_(seed, kChanceStream),
      randomCards_(plan.randomCards), lean_(plan.lean),
      cardChance_(seed, kCardStream) {}

// Plays a frame, and tallies what hurt the caver in it.
void BotRun::frame() {
    seen_ = see(flow_, &seen_);
    Orders orders = bot_.react(seen_);
    // A press for a card that the cards take now takes one of this offer,
    // and only then is the random card drawn.
    const bool taking = orders.press && takesACard(*orders.press) &&
                        flow_.cardsReady();
    if (taking && randomCards_) {
        const std::optional<int32_t> place =
            randomCard(*flow_.run().offer(), lean_, cardChance_);
        if (place) {
            orders.press = static_cast<Command>(
                static_cast<int32_t>(Command::Card1) + *place);
        }
    }
    if (taking && lean_.way == Lean::Way::Shun) {
        const auto place = static_cast<size_t>(
            static_cast<int32_t>(*orders.press) -
            static_cast<int32_t>(Command::Card1));
        forced_ += (*flow_.run().offer())[place] ==
                           static_cast<Upgrade>(lean_.card)
                       ? 1
                       : 0;
    }
    if (player_ != Player::Bot && !orders.press) {
        if (player_ == Player::Chance && frames_ % kChanceFrames == 0) {
            const int32_t across = chance_.between(-1, 1);
            const int32_t down = chance_.between(-1, 1);
            walking_.across = across * 100;
            walking_.down = down * 100;
        }
        orders = player_ == Player::Chance ? walking_ : Orders{};
    }
    if (orders.press) {
        flow_.press(*orders.press);
    }
    flow_.advance(kBotFrame, Steer{orders.across, orders.down});
    ++frames_;
    for (const Event& event : flow_.events()) {
        if (event.kind == EventKind::CaverHurt) {
            damageBy_[static_cast<size_t>(event.creature)] += event.amount;
        }
    }
}

// Says whether the run has ended, by a fall or a win.
bool BotRun::ended() const {
    const Phase phase = flow_.run().phase();
    return phase == Phase::Falling || phase == Phase::Over ||
           phase == Phase::Won;
}

// Returns what the run has done so far.
RunReport BotRun::report() const {
    RunReport report;
    report.seed = seed_;
    const Phase phase = flow_.run().phase();
    if (phase == Phase::Won) {
        report.ending = Ending::Won;
    } else if (phase == Phase::Falling || phase == Phase::Over) {
        report.ending = Ending::Fell;
    }
    const World& world = flow_.run().world();
    report.clock = world.clock;
    report.frames = frames_;
    report.level = world.level.number;
    report.damageBy = damageBy_;
    report.taken = world.upgrades;
    report.forced = forced_;
    report.record = flow_.run().record();
    return report;
}

// Returns the place of a card drawn at random from an offer, as a lean
// keeps to it.
std::optional<int32_t> randomCard(const Offer& offer, const Lean& lean,
                                  Rng& chance) {
    const auto leaned = static_cast<Upgrade>(lean.card);
    if (lean.way == Lean::Way::Take) {
        for (int32_t place = 0; place < 3; ++place) {
            if (offer[static_cast<size_t>(place)] == leaned) {
                return place;
            }
        }
    }
    std::array<int32_t, 3> allowed{};
    int32_t count = 0;
    for (int32_t place = 0; place < 3; ++place) {
        if (lean.way != Lean::Way::Shun ||
            offer[static_cast<size_t>(place)] != leaned) {
            allowed[static_cast<size_t>(count++)] = place;
        }
    }
    if (count == 0) {
        return std::nullopt;
    }
    return allowed[static_cast<size_t>(chance.between(0, count - 1))];
}

// Returns the most frames a run may take before it counts as still going.
int64_t mostFramesFor(const Tuning& tuning) {
    const double seconds = static_cast<double>(tuning.runSeconds) + 60.0;
    return static_cast<int64_t>(std::ceil(seconds * kStepsPerSecond));
}

// Plays a run from a seed to its end, as a plan says, or as far as it goes.
RunReport playRun(uint64_t seed, const Plan& plan) {
    const int64_t most =
        plan.mostFrames > 0 ? plan.mostFrames : mostFramesFor(plan.tuning);
    BotRun run(seed, plan);
    std::string why;
    try {
        for (int64_t i = 0; i < most && !run.ended(); ++i) {
            if (plan.trouble) {
                plan.trouble(run.flow());
            }
            run.frame();
        }
    } catch (const std::exception& thrown) {
        why = thrown.what();
        if (why.empty()) {
            why = "an exception that says nothing";
        }
    } catch (...) {
        why = "something that isn't an exception";
    }
    RunReport report = run.report();
    if (!why.empty()) {
        report.ending = Ending::Crashed;
        report.why = why;
    }
    return report;
}

// Returns a player's name.
std::string_view playerName(Player player) {
    return kPlayerNames[static_cast<size_t>(player)];
}

// Returns the player a name names, or nothing.
std::optional<Player> playerNamed(std::string_view name) {
    for (size_t i = 0; i < kPlayerNames.size(); ++i) {
        if (kPlayerNames[i] == name) {
            return static_cast<Player>(i);
        }
    }
    return std::nullopt;
}

// Returns an upgrade's name.
std::string_view upgradeName(Upgrade upgrade) {
    return kUpgradeNames[static_cast<size_t>(upgrade)];
}

// Returns the upgrade a name names, or nothing.
std::optional<Upgrade> upgradeNamed(std::string_view name) {
    for (size_t i = 0; i < kUpgradeNames.size(); ++i) {
        if (kUpgradeNames[i] == name) {
            return static_cast<Upgrade>(i);
        }
    }
    return std::nullopt;
}

// Returns the seed a text names, or nothing.
std::optional<uint64_t> seedNamed(std::string_view text) {
    uint64_t seed = 0;
    const char* end = text.data() + text.size();
    const auto [stop, why] = std::from_chars(text.data(), end, seed);
    if (text.empty() || why != std::errc{} || stop != end) {
        return std::nullopt;
    }
    return seed;
}

// Returns how many runs a text names, or nothing.
std::optional<int64_t> runsNamed(std::string_view text) {
    int64_t runs = 0;
    const char* end = text.data() + text.size();
    const auto [stop, why] = std::from_chars(text.data(), end, runs);
    if (text.empty() || text.front() == '-' || why != std::errc{} ||
        stop != end || runs < 1) {
        return std::nullopt;
    }
    return runs;
}

// Says whether a number of runs from a first seed fits.
bool seedsFit(uint64_t first, int64_t runs) {
    if (runs < 1) {
        return false;
    }
    const auto more = static_cast<uint64_t>(runs - 1);
    return more <= std::numeric_limits<uint64_t>::max() - first;
}

// Writes a time on a run's clock as minutes and seconds.
std::string clockText(int32_t steps) {
    const int32_t seconds = steps / kStepsPerSecond;
    char text[32];
    std::snprintf(text, sizeof text, "%d:%02d", seconds / 60, seconds % 60);
    return text;
}

// Writes a run's line for the summary.
std::string lineFor(const RunReport& report) {
    std::string line = "seed " + std::to_string(report.seed) + ": ";
    line += endingText(report.ending);
    line += " at " + clockText(report.clock) + " (" +
            std::to_string(report.clock) + " steps";
    if (report.ending == Ending::Crashed) {
        line += "; " + report.why;
    }
    line += ")";
    line += ", level " + std::to_string(report.level);
    float all = 0.0f;
    size_t most = 0;
    for (size_t i = 0; i < report.damageBy.size(); ++i) {
        all += report.damageBy[i];
        most = report.damageBy[i] > report.damageBy[most] ? i : most;
    }
    if (all > 0.0f) {
        const int32_t share = static_cast<int32_t>(
            std::lround(100.0f * report.damageBy[most] / all));
        line += ", hurt most by " + std::string(kHurtNames[most]) + ", " +
                std::to_string(share) + "% of " +
                std::to_string(std::lround(all));
    } else {
        line += ", never hurt";
    }
    std::string took;
    for (size_t i = 0; i < report.taken.size(); ++i) {
        if (report.taken[i] > 0) {
            took += took.empty() ? "" : ", ";
            took += std::string(kUpgradeNames[i]) + " " +
                    std::to_string(report.taken[i]);
        }
    }
    line += took.empty() ? ", took nothing" : ", took " + took;
    if (report.forced > 0) {
        line += ", and took what it leans from " +
                std::to_string(report.forced) +
                (report.forced > 1 ? " times" : " time") +
                ", when every card offered was that";
    }
    return line;
}

// Writes the summary's last lines for a batch's runs.
std::string closingOf(const std::vector<RunReport>& reports) {
    std::array<int32_t, 4> count{};
    std::array<std::string, 4> seeds;
    int64_t lasted = 0;
    int64_t fellAt = 0;
    int64_t levels = 0;
    DamageBy hurt{};
    for (const RunReport& report : reports) {
        const auto ending = static_cast<size_t>(report.ending);
        ++count[ending];
        seeds[ending] += (seeds[ending].empty() ? "" : ", ") +
                         std::to_string(report.seed);
        lasted += report.clock;
        fellAt += report.ending == Ending::Fell ? report.clock : 0;
        levels += report.level;
        for (size_t i = 0; i < hurt.size(); ++i) {
            hurt[i] += report.damageBy[i];
        }
    }
    const int64_t runs = static_cast<int64_t>(reports.size());
    const auto each = [](int64_t all, int64_t of) {
        return of > 0 ? all / of : 0;
    };
    std::string text = "# " + std::to_string(runs) + " runs: won " +
                       std::to_string(count[0]) + ", fell " +
                       std::to_string(count[1]) + ", still going " +
                       std::to_string(count[2]) + ", crashed " +
                       std::to_string(count[3]) + "\n";
    for (size_t ending : {size_t{2}, size_t{3}}) {
        if (count[ending] > 0) {
            text += "# " + std::string(endingText(
                               static_cast<Ending>(ending))) +
                    (count[ending] > 1 ? ": seeds " : ": seed ") +
                    seeds[ending] + "\n";
        }
    }
    text += "# lasted " +
            clockText(static_cast<int32_t>(each(lasted, runs))) +
            " on average";
    if (count[1] > 0) {
        text += ", and those that fell " +
                clockText(static_cast<int32_t>(each(fellAt, count[1])));
    }
    text += "\n";
    float all = 0.0f;
    for (float part : hurt) {
        all += part;
    }
    text += "# hurt by";
    for (size_t i = 0; i < hurt.size(); ++i) {
        const long share =
            all > 0.0f ? std::lround(100.0f * hurt[i] / all) : 0;
        text += (i == 0 ? " " : ", ") + std::string(kHurtNames[i]) + " " +
                std::to_string(share) + "%";
    }
    const double perRun = runs > 0 ? all / static_cast<double>(runs) : 0.0;
    text += ", " + std::to_string(std::lround(perRun)) + " a run\n";
    char level[64];
    std::snprintf(level, sizeof level, "# level %.1f on average\n",
                  runs > 0 ? static_cast<double>(levels) /
                                 static_cast<double>(runs)
                           : 0.0);
    return text + level;
}
