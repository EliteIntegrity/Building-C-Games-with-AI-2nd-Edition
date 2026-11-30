// A record's tally: its run replayed a step at a time and added up, and
// written as words, for each record and for several together.
#include "tally.h"

#include <cstddef>
#include <cstdio>
#include <vector>

namespace {

// The kinds of creature as the tally names them, in the order of
// CreatureKind.
constexpr const char* kKinds[] = {"pale crawlers", "elder crawlers",
                                  "drip bats"};

// Returns how a run had ended, by the stage it had reached.
RunEnd endingOf(Phase phase) {
    switch (phase) {
    case Phase::Title:
        return RunEnd::NotLit;
    case Phase::Won:
        return RunEnd::Won;
    case Phase::Falling:
    case Phase::Over:
        return RunEnd::Fell;
    default:
        return RunEnd::StillGoing;
    }
}

// Writes a time on the run's clock, in steps, as minutes and seconds, such
// as 9:33.
std::string clockText(int64_t steps) {
    const int64_t seconds = steps / kStepsPerSecond;
    char text[32];
    std::snprintf(text, sizeof text, "%lld:%02lld",
                  static_cast<long long>(seconds / 60),
                  static_cast<long long>(seconds % 60));
    return text;
}

// Writes a number with one figure after the point, such as 38.0.
std::string tenths(double number) {
    char text[32];
    std::snprintf(text, sizeof text, "%.1f", number);
    return text;
}

// Writes a share of a whole as a percentage with one figure after the
// point, such as 10.8%, or 0.0% of nothing.
std::string percent(double part, double whole) {
    return tenths(whole > 0.0 ? 100.0 * part / whole : 0.0) + "%";
}

// Writes the lines that measure a run, or several added up: the damage and
// how much a minute of play, what dealt it, the swoops and how they ended,
// and the creatures felled.
std::string measures(const RecordTally& tally) {
    double damage = 0.0;
    for (float dealt : tally.damage) {
        damage += dealt;
    }
    const double minutes =
        static_cast<double>(tally.played) / (kStepsPerSecond * 60.0);
    // Returns how much of something there was a minute, or nothing.
    auto aMinute = [minutes](double amount) {
        return minutes > 0.0 ? tenths(amount / minutes) : std::string("0.0");
    };
    std::string text = "  damage " + tenths(damage) + " in " +
                       clockText(tally.played) + " played, " +
                       aMinute(damage) + " a minute\n  ";
    for (size_t kind = 0; kind < tally.damage.size(); ++kind) {
        text += std::string(kind > 0 ? ", " : "") + kKinds[kind] + " " +
                tenths(tally.damage[kind]) + " (" +
                percent(tally.damage[kind], damage) + ")";
    }
    text += "\n  swoops " + std::to_string(tally.swoops) + ": " +
            std::to_string(tally.swoopsHit) + " hit, " +
            std::to_string(swoopsMissed(tally)) + " missed, " +
            std::to_string(tally.swoopsSafe) + " over a safe caver, " +
            std::to_string(tally.swoopsCut) + " cut short, " +
            percent(tally.swoopsHit, tally.swoops) + " hit\n";
    text += "  felled " + std::to_string(tally.felled) + ", " +
            aMinute(tally.felled) + " a minute\n";
    return text;
}

// Writes what the dev screen did to a record, such as ", helped by the dev
// screen: 1 skip", or nothing if it did nothing.
std::string helpText(const RecordTally& tally) {
    if (!helped(tally)) {
        return "";
    }
    std::string text;
    const auto add = [&text](int32_t count, const char* one,
                             const char* many) {
        if (count > 0) {
            text += (text.empty() ? "" : ", ") + std::to_string(count) +
                    " " + (count > 1 ? many : one);
        }
    };
    add(tally.skips, "skip", "skips");
    add(tally.healthSet, "health set", "healths set");
    add(tally.given, "upgrade given", "upgrades given");
    return ", helped by the dev screen: " + text;
}

// Returns the bat swooping with an id, or nothing if none is.
const Bat* swoopingBat(const World& world, int32_t id) {
    for (const Bat& bat : world.bats) {
        if (bat.id == id && bat.move == BatMove::Swoop) {
            return &bat;
        }
    }
    return nullptr;
}

// Writes how a run ended and when, such as "fell at 9:33".
std::string endText(const RecordTally& tally) {
    switch (tally.ending) {
    case RunEnd::NotLit:
        return "never lit";
    case RunEnd::Won:
        return "won at " + clockText(tally.clock);
    case RunEnd::Fell:
        return "fell at " + clockText(tally.clock);
    default:
        return "still going at " + clockText(tally.clock);
    }
}

} // namespace

// Returns the swoops in a tally that ended with no harm, not over a safe
// caver.
int32_t swoopsMissed(const RecordTally& tally) {
    return tally.swoops - tally.swoopsHit - tally.swoopsSafe -
           tally.swoopsCut;
}

// Says whether the dev screen helped a record's run.
bool helped(const RecordTally& tally) {
    return tally.healthSet + tally.given + tally.skips > 0;
}

// Makes one of a record's calls on a run, but for a row of steps, and
// counts a dev screen's call.
void makeCall(Run& run, const Call& call, RecordTally& tally) {
    switch (call.kind) {
    case CallKind::Light:
        run.light();
        break;
    case CallKind::Step:
        break;
    case CallKind::Choose:
        run.choose(call.place);
        break;
    case CallKind::Health:
        run.setHealth(call.value);
        ++tally.healthSet;
        break;
    case CallKind::Give:
        run.giveUpgrade(static_cast<Upgrade>(call.value));
        ++tally.given;
        break;
    case CallKind::Skip:
        run.skipTo(call.value);
        ++tally.skips;
        break;
    }
}

// Adds a step's events to a tally, and follows the swoops under way.
void tallyStep(RecordTally& tally, std::vector<SwoopUnderWay>& swoops,
               const std::vector<Event>& events, const World& world,
               const Tuning& tuning, bool playing) {
    for (const Event& event : events) {
        if (event.kind == EventKind::CaverHurt) {
            tally.damage[static_cast<size_t>(event.creature)] +=
                event.amount;
            if (event.creature != CreatureKind::DripBat) {
                continue;
            }
            ++tally.swoopsHit;
            for (SwoopUnderWay& swoop : swoops) {
                swoop.hit = swoop.hit || swoop.bat == event.id;
            }
        } else if (event.kind == EventKind::BatSwoop && playing) {
            ++tally.swoops;
            swoops.push_back(SwoopUnderWay{event.id, false, false});
        }
    }
    const float touch = tuning.caverSize + tuning.batSize;
    for (SwoopUnderWay& swoop : swoops) {
        const Bat* bat = swoopingBat(world, swoop.bat);
        if (bat && world.caver.safe > 0 && !swoop.hit &&
            distance(bat->pos, world.caver.pos) <= touch) {
            swoop.safe = true;
        }
    }
    // A swoop no longer under way has ended: one that hit is counted as it
    // hit, and one over a safe caver now.
    std::erase_if(swoops, [&](const SwoopUnderWay& swoop) {
        if (swoopingBat(world, swoop.bat)) {
            return false;
        }
        tally.swoopsSafe += swoop.safe && !swoop.hit ? 1 : 0;
        return true;
    });
}

// Replays a record a step at a time, and returns its tally.
RecordTally tallyOf(const Record& record) {
    RecordTally tally;
    tally.seed = record.seed;
    const Tuning tuning;
    Run run(record.seed, tuning);
    std::vector<SwoopUnderWay> swoops;
    // Counts the swoops still under way as cut short, as the run's play
    // or the record ends.
    const auto cut = [&]() {
        for (const SwoopUnderWay& swoop : swoops) {
            tally.swoopsCut += swoop.hit ? 0 : 1;
        }
        swoops.clear();
    };
    for (const Call& call : record.calls) {
        if (call.kind != CallKind::Step) {
            makeCall(run, call, tally);
            run.takeEvents();
            continue;
        }
        for (int32_t i = 0; i < call.count; ++i) {
            const bool playing = run.phase() == Phase::Playing;
            const int32_t clock = run.world().clock;
            run.step(Steer{call.x, call.y});
            tally.played += run.world().clock - clock;
            tallyStep(tally, swoops, run.takeEvents(), run.world(), tuning,
                      playing);
            if (playing && run.phase() != Phase::Playing) {
                cut();
            }
        }
    }
    cut();
    const World& world = run.world();
    tally.ending = endingOf(run.phase());
    tally.clock = world.clock;
    tally.level = world.level.number;
    tally.felled = world.tally.paleCrawlers + world.tally.elderCrawlers +
                   world.tally.dripBats;
    return tally;
}

// Writes each record's tally as words, and all of them together.
std::string tallyText(const std::vector<RecordTally>& tallies) {
    std::string text;
    RecordTally all;
    int32_t won = 0;
    int32_t fell = 0;
    int32_t unlit = 0;
    int32_t aided = 0;
    int64_t fellAt = 0;
    int64_t played = 0;
    double levels = 0.0;
    for (const RecordTally& tally : tallies) {
        text += "seed " + std::to_string(tally.seed) + ": " +
                endText(tally) + ", level " + std::to_string(tally.level) +
                helpText(tally) + "\n" + measures(tally);
        for (size_t kind = 0; kind < all.damage.size(); ++kind) {
            all.damage[kind] += tally.damage[kind];
        }
        all.swoops += tally.swoops;
        all.swoopsHit += tally.swoopsHit;
        all.swoopsSafe += tally.swoopsSafe;
        all.swoopsCut += tally.swoopsCut;
        all.felled += tally.felled;
        played += tally.played;
        levels += tally.level;
        unlit += tally.ending == RunEnd::NotLit ? 1 : 0;
        aided += helped(tally) ? 1 : 0;
        won += tally.ending == RunEnd::Won ? 1 : 0;
        if (tally.ending == RunEnd::Fell) {
            ++fell;
            fellAt += tally.clock;
        }
    }
    if (tallies.size() < 2) {
        return text;
    }
    const auto count = static_cast<int32_t>(tallies.size());
    all.played = static_cast<int32_t>(played);
    text += "all " + std::to_string(count) + ": " + std::to_string(won) +
            " won, " + std::to_string(fell) + " fell, " +
            std::to_string(count - won - fell - unlit) + " still going, " +
            std::to_string(unlit) + " never lit, level " +
            tenths(levels / count) + " on average";
    if (aided > 0) {
        text += ", " + std::to_string(aided) + " helped by the dev screen";
    }
    if (fell > 0) {
        text += ", the falls at " + clockText(fellAt / fell) + " on average";
    }
    return text + "\n" + measures(all);
}
