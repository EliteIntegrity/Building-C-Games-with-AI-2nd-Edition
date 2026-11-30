// A throwaway check of the prototype's rules, for the design: a bot plays
// whole runs and counts the Drip Bats, and where the caver's damage comes
// from, for three ways of choosing upgrades and for standing still.
#include <algorithm>
#include <cstdio>
#include <cstdlib>

#include "game.h"

namespace {

// The ways the bot can choose its upgrades, or stand still.
enum class Policy { Random, Quick, WideStrong, Still, Wide, Heavy };

// Returns the name of a policy, for the report.
const char* policyName(Policy p) {
    switch (p) {
    case Policy::Quick:
        return "Quick Hands first";
    case Policy::WideStrong:
        return "Wide Swing, then Heavy Pick, first";
    case Policy::Still:
        return "standing still, random upgrades";
    case Policy::Wide:
        return "Wide Swing first";
    case Policy::Heavy:
        return "Heavy Pick first";
    default:
        return "random upgrades";
    }
}

// Returns which card holds an upgrade, or -1 if none does.
int cardFor(const Game& g, Up up) {
    for (int i = 0; i < g.offerCount; ++i) {
        if (g.offer[static_cast<size_t>(i)] == up) {
            return i;
        }
    }
    return -1;
}

// Returns the card the bot takes from the offer.
int pickCard(const Game& g, Policy policy, Rng& rng) {
    int i = -1;
    if (policy == Policy::Quick) {
        i = cardFor(g, Up::QuickHands);
    } else if (policy == Policy::WideStrong) {
        i = cardFor(g, Up::WideSwing);
        if (i < 0) {
            i = cardFor(g, Up::HeavyPick);
        }
    } else if (policy == Policy::Wide) {
        i = cardFor(g, Up::WideSwing);
    } else if (policy == Policy::Heavy) {
        i = cardFor(g, Up::HeavyPick);
    }
    return i >= 0 ? i : rng.between(0, g.offerCount - 1);
}

// Returns which way the bot walks: away from creatures nearby, toward
// sparks and glowcaps when it's safe, and back from the wall.
Vec2 steer(const Game& g, bool hunting) {
    Vec2 me = g.caver.pos;
    Vec2 away{};
    float nearest = 1e9f;
    for (const Creature& c : g.creatures) {
        if (c.dead) {
            continue;
        }
        Vec2 d = me - c.pos;
        float dist = length(d);
        nearest = std::min(nearest, dist - c.radius);
        if (dist < 110.0f && dist > 0.01f) {
            float w = (110.0f - dist) / 110.0f;
            away += d * (w * w / dist);
        }
    }
    Vec2 move = away;
    if (hunting) {
        // Go for the nearest creature while healthy and not crowded.
        int crowd = 0;
        const Creature* prey = nullptr;
        float preyGap = 1e9f;
        for (const Creature& c : g.creatures) {
            if (c.dead) {
                continue;
            }
            float gap = distance(c.pos, me) - c.radius;
            crowd += gap < 50.0f ? 1 : 0;
            if (gap < preyGap) {
                preyGap = gap;
                prey = &c;
            }
        }
        bool healthy = g.caver.health > g.stats.maxHealth * 0.5f;
        if (prey && healthy && crowd < 4 &&
            preyGap > g.stats.reach * 0.7f && preyGap < 200.0f) {
            move = normalized(prey->pos - me);
        }
    }
    if (nearest > 45.0f) {
        Vec2 goal{};
        float best = 260.0f;
        bool found = false;
        if (g.caver.health < g.stats.maxHealth * 0.6f) {
            for (const Glowcap& c : g.glowcaps) {
                float d = distance(c.pos, me);
                if (d < best) {
                    best = d;
                    goal = c.pos;
                    found = true;
                }
            }
        }
        if (!found) {
            for (const Spark& s : g.sparks) {
                float d = distance(s.pos, me);
                if (d < best) {
                    best = d;
                    goal = s.pos;
                    found = true;
                }
            }
        }
        if (found) {
            move += normalized(goal - me) * 0.6f;
        }
    }
    float r = length(me);
    float edge = g.wallRadius(angleOf(me)) - 220.0f;
    if (r > edge && r > 0.0f) {
        move += normalized(-me) * ((r - edge) / 220.0f * 1.5f);
    }
    return lengthSq(move) < 1e-4f ? Vec2{} : normalized(move);
}

// The measurements from one run.
struct Run {
    float time = 0.0f;
    bool won = false;
    int level = 0;
    int sparks = 0;
    int batsKilled = 0;
    int batsMade = 0;
    float hurt[3] = {};          // by bats, crawlers and elders
    int batHits[4] = {};         // by approach, hover, swoop and wheel
    int batsAt[10] = {};         // bats alive at each whole minute
    int crawlersAt[10] = {};     // crawlers alive at each whole minute
    bool reached[10] = {};       // whether the run lasted to that minute
    int mostBats = 0;
};

// Plays one run to its end with the bot, and measures it.
Run play(uint64_t seed, Policy policy, bool hunting) {
    Game g(seed);
    Rng pick(seed * 7919u + 13u);
    g.press(Key::Confirm);
    const float dt = 1.0f / 60.0f;
    Run run;
    int minute = 1;
    for (int step = 0; step < 60 * 60 * 15; ++step) {
        if (g.phase == Phase::Results) {
            break;
        }
        if (g.phase == Phase::Choosing) {
            if (g.phaseTime >= 0.45f) {
                int i = pickCard(g, policy, pick);
                g.press(static_cast<Key>(static_cast<int>(Key::One) + i));
            }
            g.update(dt, {});
            g.cues.clear();
            continue;
        }
        bool steering = policy != Policy::Still &&
                        (g.phase == Phase::Playing ||
                         g.phase == Phase::Lighting);
        g.update(dt, steering ? steer(g, hunting) : Vec2{});
        g.cues.clear();
        int bats = 0;
        int crawlers = 0;
        for (const Creature& c : g.creatures) {
            if (!c.dead) {
                ++(c.kind == Kind::Bat ? bats : crawlers);
            }
        }
        if (g.phase == Phase::Playing) {
            run.mostBats = std::max(run.mostBats, bats);
        }
        if (minute < 10 && g.runTime >= minute * 60.0f &&
            g.phase == Phase::Playing) {
            run.batsAt[minute] = bats;
            run.crawlersAt[minute] = crawlers;
            run.reached[minute] = true;
            ++minute;
        }
    }
    run.time = g.tally.time;
    run.won = g.tally.won;
    run.level = g.tally.level;
    run.sparks = g.tally.sparks;
    run.batsKilled = g.tally.bats;
    run.batsMade = g.batsMade;
    run.hurt[0] = g.hurtByBats;
    run.hurt[1] = g.hurtByCrawlers;
    run.hurt[2] = g.hurtByElders;
    for (int k = 0; k < 4; ++k) {
        run.batHits[k] = g.batHitsByMove[k];
    }
    return run;
}

// Plays a number of runs with one policy and prints what they found.
void report(Policy policy, int runs, bool hunting) {
    double time = 0, level = 0, sparks = 0, made = 0, killed = 0, most = 0;
    double hurt[3] = {};
    double batsAt[10] = {};
    double crawlersAt[10] = {};
    int reached[10] = {};
    int hits[4] = {};
    int wins = 0;
    float shortest = 1e9f;
    float longest = 0.0f;
    for (int s = 1; s <= runs; ++s) {
        Run r = play(1000u + static_cast<uint64_t>(s), policy, hunting);
        time += r.time;
        shortest = std::min(shortest, r.time);
        longest = std::max(longest, r.time);
        wins += r.won ? 1 : 0;
        level += r.level;
        sparks += r.sparks;
        made += r.batsMade;
        killed += r.batsKilled;
        most += r.mostBats;
        for (int k = 0; k < 3; ++k) {
            hurt[k] += r.hurt[k];
        }
        for (int k = 0; k < 4; ++k) {
            hits[k] += r.batHits[k];
        }
        for (int m = 1; m < 10; ++m) {
            if (r.reached[m]) {
                ++reached[m];
                batsAt[m] += r.batsAt[m];
                crawlersAt[m] += r.crawlersAt[m];
            }
        }
    }
    double n = runs;
    double allHurt = hurt[0] + hurt[1] + hurt[2];
    int allHits = hits[0] + hits[1] + hits[2] + hits[3];
    auto pct = [](double part, double whole) {
        return whole > 0.0 ? 100.0 * part / whole : 0.0;
    };
    std::printf("== %s, %s, %d runs ==\n",
                hunting ? "hunting" : "fleeing", policyName(policy), runs);
    std::printf("won %d; lasted %.2f min on average (%.2f to %.2f)\n",
                wins, time / n / 60.0, shortest / 60.0, longest / 60.0);
    std::printf("level %.1f, sparks %.0f on average\n", level / n,
                sparks / n);
    std::printf("damage taken: bats %.0f%%, crawlers %.0f%%, elders %.0f%%"
                " (%.0f in all a run)\n",
                pct(hurt[0], allHurt), pct(hurt[1], allHurt),
                pct(hurt[2], allHurt), allHurt / n);
    std::printf("bat hits while approaching %.0f%%, hovering %.0f%%, "
                "swooping %.0f%%, wheeling %.0f%%\n",
                pct(hits[0], allHits), pct(hits[1], allHits),
                pct(hits[2], allHits), pct(hits[3], allHits));
    std::printf("bats made %.0f, killed %.0f (%.0f%%); most alive at once"
                " %.0f\n",
                made / n, killed / n, pct(killed, made), most / n);
    std::printf("minute:        ");
    for (int m = 1; m < 10; ++m) {
        std::printf("%6d", m);
    }
    std::printf("\nruns there:    ");
    for (int m = 1; m < 10; ++m) {
        std::printf("%6d", reached[m]);
    }
    std::printf("\nbats alive:    ");
    for (int m = 1; m < 10; ++m) {
        std::printf("%6.0f", reached[m] ? batsAt[m] / reached[m] : 0.0);
    }
    std::printf("\ncrawlers alive:");
    for (int m = 1; m < 10; ++m) {
        std::printf("%6.0f",
                    reached[m] ? crawlersAt[m] / reached[m] : 0.0);
    }
    std::printf("\n\n");
}

} // namespace

// Runs the check for every policy, with the number of runs given.
int main(int argc, char** argv) {
    int runs = argc > 1 ? std::atoi(argv[1]) : 12;
    bool hunting = argc > 2 && argv[2][0] == 'h';
    if (!hunting) {
        report(Policy::Still, runs, false);
    }
    report(Policy::Random, runs, hunting);
    report(Policy::Quick, runs, hunting);
    report(Policy::WideStrong, runs, hunting);
    if (hunting) {
        report(Policy::Wide, runs, hunting);
        report(Policy::Heavy, runs, hunting);
    }
    return 0;
}
