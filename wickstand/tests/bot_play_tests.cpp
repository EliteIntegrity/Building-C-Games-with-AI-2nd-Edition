// Tests of the bot at play, through the flow: its run replays from its
// record, it plays better than standing still or walking by chance, it
// leans as it's told, and the runs a batch plays are each named by their
// seed, how they ended and what they did, a run still going and a crash
// among them.
#include <doctest/doctest.h>

#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include "bot/batch.h"
#include "bot/see.h"
#include "flow_scripts.h"
#include "rules/run.h"
#include "rules_worlds.h"

namespace {

// Whether a run's crash can be caught where these tests are built: where
// a throw is caught, and not where, as in Node, it ends the program, which
// WICKSTAND_CATCHES_THROWS, from CMakeLists.txt, says.
#if WICKSTAND_CATCHES_THROWS
constexpr bool kCatchesThrows = true;
#else
constexpr bool kCatchesThrows = false;
#endif

// Returns the frames in a number of seconds, one step's time each.
int64_t framesIn(int32_t seconds) {
    return static_cast<int64_t>(seconds) * kStepsPerSecond;
}

// Returns how long a player lasted, in steps on the run's clock, over the
// first seeds, each played for at most a minute and a half by the design's
// numbers but for a caver with 10 health, so that a run is soon decided.
int64_t lastedBy(Player player) {
    Plan plan;
    plan.player = player;
    plan.tuning.caverHealth = 10.0f;
    plan.mostFrames = framesIn(90);
    int64_t lasted = 0;
    for (uint64_t seed = 1; seed <= 3; ++seed) {
        lasted += playRun(seed, plan).clock;
    }
    return lasted;
}

// What a run took, offer by offer: how many cards it took, how many of
// them the bot's own rules would have taken, and the levels it ended with.
struct Picks {
    int32_t offers = 0;
    int32_t asRules = 0;
    UpgradeLevels taken{};
};

// Plays a minute of seed 9 as a plan says, and returns what it took.
Picks picksOf(const Plan& plan) {
    BotRun run(9, plan);
    Picks picks;
    for (int64_t i = 0; i < framesIn(60); ++i) {
        const Flow& flow = run.flow();
        const std::optional<Offer> offer =
            flow.cardsReady() ? flow.run().offer() : std::nullopt;
        const UpgradeLevels before = flow.run().world().upgrades;
        const int32_t rules = offer ? chooseCard(see(flow), plan.lean) : 0;
        run.frame();
        const UpgradeLevels& after = run.flow().run().world().upgrades;
        if (offer && after != before) {
            const auto byRules =
                static_cast<size_t>((*offer)[static_cast<size_t>(rules)]);
            ++picks.offers;
            picks.asRules += after[byRules] > before[byRules] ? 1 : 0;
        }
    }
    picks.taken = run.flow().run().world().upgrades;
    return picks;
}

} // namespace

TEST_CASE("A run the bot plays is a record like any other, which replays "
          "to the run's own fingerprint") {
    Plan plan;
    plan.mostFrames = framesIn(40);
    BotRun run(7, plan);
    for (int64_t i = 0; i < plan.mostFrames; ++i) {
        run.frame();
    }
    const Run& played = run.flow().run();
    REQUIRE(played.phase() == Phase::Playing);
    bool chose = false;
    for (const Call& call : played.record().calls) {
        chose = chose || call.kind == CallKind::Choose;
    }
    CHECK(chose);
    const std::optional<Run> again = replay(played.record());
    REQUIRE(again.has_value());
    CHECK(again->fingerprint() == played.fingerprint());
    // And the same seed gives the same run, call for call.
    CHECK(playRun(7, plan).record == played.record());
}

TEST_CASE("The bot plays better than standing still, and better than "
          "walking by chance") {
    const int64_t bot = lastedBy(Player::Bot);
    const int64_t still = lastedBy(Player::StandStill);
    const int64_t chance = lastedBy(Player::Chance);
    INFO("lasted, in steps: bot ", bot, ", standing still ", still,
         ", by chance ", chance);
    CHECK(bot > still);
    CHECK(bot > chance);
}

TEST_CASE("Taking cards at random, a run draws each from its seed, the same "
          "each time, and not always the card the bot's rules would take") {
    Plan rules;
    rules.tuning = quickCards();
    Plan random = rules;
    random.randomCards = true;
    const Picks byRules = picksOf(rules);
    CHECK(byRules.offers >= 8);
    CHECK(byRules.asRules == byRules.offers);
    const Picks first = picksOf(random);
    const Picks again = picksOf(random);
    CHECK(first.offers >= 8);
    CHECK(first.asRules < first.offers);
    CHECK(first.taken == again.taken);
    CHECK(first.asRules == again.asRules);
}

TEST_CASE("Taking cards at random, a run draws once for each card it "
          "takes, whatever presses the cards ignore, and none for a card "
          "a lean makes it take") {
    for (Lean::Way way :
         {Lean::Way::None, Lean::Way::Take, Lean::Way::Shun}) {
        Plan plan;
        plan.tuning = quickCards();
        plan.randomCards = true;
        plan.lean.way = way;
        plan.lean.card = Card::heavy_pick;
        BotRun run(9, plan);
        // A stream of its own, drawn from only as a card is taken.
        Rng draws(9, kCardStream);
        int32_t taken = 0;
        int32_t drawn = 0;
        for (int64_t i = 0; i < framesIn(60); ++i) {
            const Flow& flow = run.flow();
            const std::optional<Offer> offer = flow.run().offer();
            const UpgradeLevels before = flow.run().world().upgrades;
            run.frame();
            const UpgradeLevels& after = run.flow().run().world().upgrades;
            if (!offer || after == before) {
                continue;
            }
            const Rng was = draws;
            const std::optional<int32_t> place =
                randomCard(*offer, plan.lean, draws);
            REQUIRE(place.has_value());
            const auto card =
                static_cast<size_t>((*offer)[static_cast<size_t>(*place)]);
            CAPTURE(taken);
            CHECK(after[card] == before[card] + 1);
            ++taken;
            // Two streams in the same state draw the same next number.
            Rng wasNext = was;
            Rng drawsNext = draws;
            drawn += wasNext.next() == drawsNext.next() ? 0 : 1;
        }
        CAPTURE(static_cast<int32_t>(way));
        CHECK(taken >= 8);
        if (way == Lean::Way::Take) {
            CHECK(drawn < taken);
        } else {
            CHECK(drawn == taken);
        }
    }
}

TEST_CASE("Leaning toward an upgrade, the bot takes it whenever it's "
          "offered, and leaning from one, never takes it, whether it "
          "takes the other cards by its rules or at random") {
    const auto quick = static_cast<size_t>(Upgrade::quick_hands);
    for (int32_t trial = 0; trial < 4; ++trial) {
        const Lean::Way way = trial % 2 == 0 ? Lean::Way::Take
                                             : Lean::Way::Shun;
        const bool random = trial >= 2;
        CAPTURE(random);
        Plan plan;
        plan.lean = Lean{way, Card::quick_hands};
        plan.tuning = quickCards();
        plan.randomCards = random;
        BotRun run(9, plan);
        int32_t offered = 0;
        for (int64_t i = 0; i < framesIn(60) && offered < 4; ++i) {
            const Flow& flow = run.flow();
            const bool offers =
                flow.cardsReady() &&
                holds(*flow.run().offer(), Upgrade::quick_hands);
            const int32_t before = flow.run().world().upgrades[quick];
            run.frame();
            if (offers) {
                ++offered;
                const int32_t after =
                    run.flow().run().world().upgrades[quick];
                CHECK(after == (way == Lean::Way::Take ? before + 1 : 0));
            }
        }
        CHECK(offered == 4);
    }
}

TEST_CASE("A run still going when it should have ended is named by its "
          "seed, and the next run plays on") {
    Plan plan;
    plan.mostFrames = framesIn(5);
    std::vector<RunReport> reports;
    reports.push_back(playRun(5, plan));
    plan.mostFrames = framesIn(60);
    plan.tuning = quickFall();
    reports.push_back(playRun(6, plan));
    CHECK(reports[0].ending == Ending::StillGoing);
    CHECK(lineFor(reports[0]).starts_with("seed 5: still going at 0:03"));
    CHECK(reports[1].ending == Ending::Fell);
    const std::string closing = closingOf(reports);
    CHECK(closing.starts_with("# 2 runs: won 0, fell 1, still going 1, "
                              "crashed 0\n# still going: seed 5\n"));
}

TEST_CASE("A run that crashes is named by its seed, with its record so far, "
          "and the next run plays on" *
          doctest::skip(!kCatchesThrows)) {
    Plan plan;
    plan.tuning = quickFall();
    plan.mostFrames = framesIn(60);
    plan.trouble = [](const Flow& flow) {
        if (flow.steps() >= 100) {
            throw std::runtime_error("a planted crash");
        }
    };
    std::vector<RunReport> reports;
    reports.push_back(playRun(11, plan));
    plan.trouble = {};
    reports.push_back(playRun(12, plan));
    CHECK(reports[0].ending == Ending::Crashed);
    CHECK(lineFor(reports[0]).starts_with(
        "seed 11: crashed at 0:00 (0 steps; a planted crash)"));
    CHECK_FALSE(reports[0].record.calls.empty());
    CHECK(reports[1].ending == Ending::Fell);
    CHECK(closingOf(reports).find("# crashed: seed 11\n") !=
          std::string::npos);
}

TEST_CASE("A run's line in the summary says how it ended and when, its "
          "level, what hurt it most and what it took") {
    RunReport report;
    report.seed = 42;
    report.ending = Ending::Fell;
    report.clock = (6 * 60 + 12) * kStepsPerSecond + 50;
    report.level = 9;
    report.damageBy = {54.0f, 6.0f, 28.0f};
    report.taken[static_cast<size_t>(Upgrade::quick_hands)] = 2;
    report.taken[static_cast<size_t>(Upgrade::field_dressing)] = 1;
    CHECK(lineFor(report) ==
          "seed 42: fell at 6:12 (44690 steps), level 9, hurt most by pale "
          "crawlers, 61% of 88, took quick_hands 2, field_dressing 1");
    report.ending = Ending::Won;
    report.damageBy = {};
    report.taken = {};
    CHECK(lineFor(report) == "seed 42: won at 6:12 (44690 steps), level 9, "
                             "never hurt, took nothing");
    // A card taken against the lean, since it was all that was offered.
    report.forced = 2;
    CHECK(lineFor(report).ends_with(
        ", took nothing, and took what it leans from 2 times, when every "
        "card offered was that"));
}

TEST_CASE("A lean from an upgrade draws no card when every card offered is "
          "that one, and the bot's rules take it all the same") {
    const Offer all{Upgrade::field_dressing, Upgrade::field_dressing,
                    Upgrade::field_dressing};
    Lean shun;
    shun.way = Lean::Way::Shun;
    shun.card = Card::field_dressing;
    Rng chance(3, kCardStream);
    const Rng before = chance;
    CHECK_FALSE(randomCard(all, shun, chance).has_value());
    Rng beforeNext = before;
    CHECK(chance.next() == beforeNext.next());
    // With one card it may take, that one, with a draw all the same.
    const Offer one{Upgrade::field_dressing, Upgrade::hot_wick,
                    Upgrade::field_dressing};
    CHECK(randomCard(one, shun, chance) == 1);
}

TEST_CASE("The batch tool reads any 64-bit seed and a count of runs up to "
          "the most it holds, but no runs at all, nor ones that wrap") {
    CHECK(seedNamed("0") == 0u);
    CHECK(seedNamed("18446744073709551615") == 18446744073709551615u);
    CHECK_FALSE(seedNamed("18446744073709551616").has_value());
    for (const char* bad : {"", "-1", "+1", "7x", " 7", "1e3"}) {
        CAPTURE(std::string(bad));
        CHECK_FALSE(seedNamed(bad).has_value());
        CHECK_FALSE(runsNamed(bad).has_value());
    }
    CHECK(runsNamed("1") == 1);
    CHECK(runsNamed("9223372036854775807") == 9223372036854775807);
    CHECK_FALSE(runsNamed("9223372036854775808").has_value());
    CHECK_FALSE(runsNamed("0").has_value());
    CHECK_FALSE(runsNamed("-0").has_value());
    CHECK(seedsFit(18446744073709551615u, 1));
    CHECK_FALSE(seedsFit(18446744073709551615u, 2));
    CHECK(seedsFit(1, 9223372036854775807));
    CHECK(seedsFit(9223372036854775809u, 9223372036854775807));
    CHECK_FALSE(seedsFit(9223372036854775810u, 9223372036854775807));
    CHECK_FALSE(seedsFit(1, 0));
}

TEST_CASE("The batch tool's names for the upgrades and the players read "
          "back as what they name") {
    for (int32_t i = 0; i < kUpgradeCount; ++i) {
        const auto upgrade = static_cast<Upgrade>(i);
        CHECK(upgradeNamed(upgradeName(upgrade)) == upgrade);
    }
    CHECK(std::string(upgradeName(Upgrade::hot_wick)) == "hot_wick");
    CHECK_FALSE(upgradeNamed("Hot Wick").has_value());
    for (Player player :
         {Player::Bot, Player::StandStill, Player::Chance}) {
        CHECK(playerNamed(playerName(player)) == player);
    }
    CHECK_FALSE(playerNamed("random").has_value());
}
