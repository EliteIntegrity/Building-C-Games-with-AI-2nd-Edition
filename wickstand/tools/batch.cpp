// The batch tool: the bot plays a number of runs from a first seed, each to
// its end, on the fixed step with no window and no sound, and the tool
// writes a summary, with a line for each run, and each run's record.
//
// Run it from the build's folder, best from windows-release's, as
//
//     batch [--runs <n>] [--first <seed>] [--out <folder>]
//           [--take <upgrade> | --shun <upgrade>] [--player <who>]
//           [--cards <how>]
//     batch --about
//
// It plays 100 runs from seed 1 unless told otherwise, the seeds one after
// another, leaning toward no upgrade, or taking the one named after --take
// whenever it's offered, or never taking the one named after --shun, named
// as the tool writes it, such as quick_hands. The bot plays them, unless
// --player names one of the two it's measured against: still, which
// stands still, or chance, which walks by chance. Each takes the cards by
// the bot's rules, unless --cards says random, when each card is drawn at
// random from a stream of the run's seed, keeping to the lean, as the
// design's aim for winning has it. It writes summary.txt in
// the folder named after --out, or in batch in the folder it's run from,
// and each run's record beside it in records, as seed-7.txt, which the
// replay tool replays. Each record is written whole under a name of its
// own, records/seed-7.txt.writing, and only once it's closed and found
// whole is it given its name and its run's line written in the summary.
// A summary's lines are the same on every build, and the tool says on its
// console how long the batch took, and so how many ten-minute runs it
// plays a minute on this computer. --about prints the game's version and
// the upgrades' names, as the tool writes them, and plays nothing.
//
// A run still going past its time, or one that crashes, is named by its
// seed, and the batch goes on. A crash is anything a run throws, or on
// Windows, a fault such as reading memory that isn't the program's. In
// Node, where Emscripten's programs are built here without catching
// throws, a throw and a fault alike end the tool, and the console's last
// line names the seed it was playing. The tool ends with 0 when every run
// ended, 2 when any was still going or crashed, and 1, saying why, when
// it's run the wrong way or can't write its files. A seed can be any
// 64-bit number, so long as the last run's seed doesn't wrap past the most
// there is.
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "bot/batch.h"
#include "rules/record.h"

#ifdef _MSC_VER
#include <excpt.h>
#endif

namespace {

// What the tool says when it's run the wrong way.
constexpr char kUsage[] =
    "Plays runs with the bot, and writes a summary and their records.\n"
    "\n"
    "    batch [--runs <n>] [--first <seed>] [--out <folder>]\n"
    "          [--take <upgrade> | --shun <upgrade>] [--player <who>]\n"
    "          [--cards <how>]\n"
    "    batch --about\n"
    "\n"
    "    --runs     how many runs to play, 100 unless told\n"
    "    --first    the first run's seed, 1 unless told\n"
    "    --out      the folder for summary.txt and records, batch unless "
    "told\n"
    "    --take     an upgrade to take whenever it's offered, as quick_hands\n"
    "    --shun     an upgrade never to take\n"
    "    --player   bot, unless told; or still, which stands still, or\n"
    "               chance, which walks by chance\n"
    "    --cards    rules, unless told, taking the cards by the bot's\n"
    "               rules; or random, drawing each at random\n"
    "    --about    the game's version and the upgrades' names, and no\n"
    "               runs\n";

// What the tool was asked to do.
struct Asked {
    int64_t runs = 100;
    uint64_t first = 1;
    std::string out = "batch";
    Plan plan;
};

// Reads what the tool was asked to do, or gives nothing, saying why, if it
// was asked the wrong way.
std::optional<Asked> askedOf(int argc, char** argv) {
    Asked asked;
    for (int i = 1; i < argc; ++i) {
        const std::string_view word = argv[i];
        if (i + 1 >= argc) {
            std::fprintf(stderr, "%s needs something after it.\n\n", argv[i]);
            return std::nullopt;
        }
        const std::string_view value = argv[++i];
        if (word == "--runs") {
            const std::optional<int64_t> runs = runsNamed(value);
            if (!runs) {
                std::fprintf(stderr, "%s needs a whole number of at least "
                             "1, not %s.\n\n", argv[i - 1], argv[i]);
                return std::nullopt;
            }
            asked.runs = *runs;
        } else if (word == "--first") {
            const std::optional<uint64_t> seed = seedNamed(value);
            if (!seed) {
                std::fprintf(stderr, "%s needs a seed, a whole number from "
                             "0 to 18446744073709551615, not %s.\n\n",
                             argv[i - 1], argv[i]);
                return std::nullopt;
            }
            asked.first = *seed;
        } else if (word == "--out") {
            asked.out = value;
        } else if (word == "--take" || word == "--shun") {
            const std::optional<Upgrade> upgrade = upgradeNamed(value);
            if (!upgrade || asked.plan.lean.way != Lean::Way::None) {
                std::fprintf(stderr, "%s needs one upgrade's name, such as "
                             "quick_hands, and only one lean is allowed.\n\n",
                             argv[i - 1]);
                return std::nullopt;
            }
            asked.plan.lean.way =
                word == "--take" ? Lean::Way::Take : Lean::Way::Shun;
            asked.plan.lean.card = static_cast<Card>(*upgrade);
        } else if (word == "--cards") {
            if (value != "rules" && value != "random") {
                std::fprintf(stderr, "%s needs rules or random.\n\n",
                             argv[i - 1]);
                return std::nullopt;
            }
            asked.plan.randomCards = value == "random";
        } else if (word == "--player") {
            const std::optional<Player> player = playerNamed(value);
            if (!player) {
                std::fprintf(stderr, "%s needs bot, still or chance.\n\n",
                             argv[i - 1]);
                return std::nullopt;
            }
            asked.plan.player = *player;
        } else {
            std::fprintf(stderr, "%s isn't something the tool knows.\n\n",
                         argv[i - 1]);
            return std::nullopt;
        }
    }
    if (!seedsFit(asked.first, asked.runs)) {
        std::fprintf(stderr, "%lld runs from seed %llu would go past the "
                     "last seed there is.\n\n",
                     static_cast<long long>(asked.runs),
                     static_cast<unsigned long long>(asked.first));
        return std::nullopt;
    }
    return asked;
}

// Returns the words for a lean, for the summary's first line.
std::string leanText(const Lean& lean) {
    const std::string name(upgradeName(static_cast<Upgrade>(lean.card)));
    switch (lean.way) {
    case Lean::Way::Take:
        return "taking " + name + " whenever it's offered";
    case Lean::Way::Shun:
        return "never taking " + name;
    default:
        return "leaning toward no upgrade";
    }
}

// A run to play, and what it did, for playing it under a guard.
struct Job {
    uint64_t seed = 0;
    const Plan* plan = nullptr;
    RunReport report;
};

// Plays a job's run, which catches anything it throws itself.
void play(void* job) {
    Job& it = *static_cast<Job*>(job);
    it.report = playRun(it.seed, *it.plan);
}

// Plays a job's run, and on Windows, catches a fault that's no exception,
// such as reading memory that isn't the program's, giving its code, and
// says whether the run got through without one. Elsewhere, a fault ends
// the tool.
bool guarded(void* job, unsigned long* fault) {
#ifdef _MSC_VER
    __try {
        play(job);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        *fault = GetExceptionCode();
        return false;
    }
#else
    (void)fault;
    play(job);
#endif
    return true;
}

// Plays a run, catching what it can of a crash.
RunReport playGuarded(uint64_t seed, const Plan& plan) {
    Job job;
    job.seed = seed;
    job.plan = &plan;
    unsigned long fault = 0;
    if (guarded(&job, &fault)) {
        return job.report;
    }
    RunReport report;
    report.seed = seed;
    report.ending = Ending::Crashed;
    char why[64];
    std::snprintf(why, sizeof why, "fault 0x%08lx", fault);
    report.why = why;
    return report;
}

// Writes a whole file under a name of its own, closes it and sees that it
// was written whole, and only then gives it its name, so that a file of
// its name is always whole, and says whether it could.
bool writeFile(const std::filesystem::path& path, const std::string& text) {
    std::filesystem::path writing = path;
    writing += ".writing";
    std::ofstream file(writing, std::ios::binary);
    file << text;
    file.close();
    std::error_code failed;
    if (!file || std::filesystem::file_size(writing, failed) != text.size() ||
        failed) {
        return false;
    }
    std::filesystem::rename(writing, path, failed);
    return !failed;
}

// Prints the game's version and the upgrades' names, as the tool writes
// them, so that a copy of the tool can say what it was built with.
void printAbout() {
    std::printf("version %s\nupgrades", kGameVersion);
    for (int32_t i = 0; i < kUpgradeCount; ++i) {
        const std::string name(upgradeName(static_cast<Upgrade>(i)));
        std::printf(" %s", name.c_str());
    }
    std::printf("\n");
}

} // namespace

// Plays the runs, and writes the summary and the records.
int main(int argc, char** argv) {
    if (argc == 2 && std::string_view(argv[1]) == "--about") {
        printAbout();
        return 0;
    }
    const std::optional<Asked> asked = askedOf(argc, argv);
    if (!asked) {
        std::fputs(kUsage, stderr);
        return 1;
    }
    const std::filesystem::path out(asked->out);
    const std::filesystem::path records = out / "records";
    std::error_code failed;
    std::filesystem::create_directories(records, failed);
    std::ofstream summary(out / "summary.txt", std::ios::binary);
    if (failed || !summary) {
        std::fprintf(stderr, "Couldn't make %s to write in.\n",
                     records.string().c_str());
        return 1;
    }
    summary << "# " << asked->runs << " runs from seed " << asked->first
            << ", played by " << playerName(asked->plan.player) << ", "
            << leanText(asked->plan.lean)
            << (asked->plan.randomCards ? ", taking cards at random" : "")
            << ", by version " << kGameVersion << "\n";
    std::vector<RunReport> reports;
    int64_t frames = 0;
    int64_t clocked = 0;
    const auto start = std::chrono::steady_clock::now();
    for (int64_t i = 0; i < asked->runs; ++i) {
        const uint64_t seed = asked->first + static_cast<uint64_t>(i);
        std::printf("seed %llu...\r", static_cast<unsigned long long>(seed));
        std::fflush(stdout);
        RunReport report = playGuarded(seed, asked->plan);
        frames += report.frames;
        clocked += report.clock;
        // The record first, whole, and only then the run's line.
        if (!report.record.calls.empty()) {
            const std::string name =
                "seed-" + std::to_string(seed) + ".txt";
            if (!writeFile(records / name, writeRecord(report.record))) {
                std::fprintf(stderr, "Couldn't write %s.\n", name.c_str());
                return 1;
            }
        }
        const std::string line = lineFor(report);
        summary << line << "\n";
        summary.flush();
        std::printf("%s\n", line.c_str());
        report.record = Record{};
        reports.push_back(std::move(report));
    }
    const std::string closing = closingOf(reports);
    summary << closing;
    summary.close();
    if (!summary) {
        std::fprintf(stderr, "Couldn't write the summary.\n");
        return 1;
    }
    const double seconds = std::chrono::duration<double>(
                               std::chrono::steady_clock::now() - start)
                               .count();
    const double played = static_cast<double>(clocked) / kStepsPerSecond;
    std::printf("%s", closing.c_str());
    std::printf("Played %.1f minutes of runs in %.1f seconds: %.1f "
                "ten-minute runs a minute, %.1f microseconds a frame.\n",
                played / 60.0, seconds,
                seconds > 0.0 ? played / 600.0 / (seconds / 60.0) : 0.0,
                frames > 0 ? seconds * 1e6 / static_cast<double>(frames)
                           : 0.0);
    std::printf("The summary is in %s.\n",
                (out / "summary.txt").string().c_str());
    for (const RunReport& report : reports) {
        if (report.ending == Ending::StillGoing ||
            report.ending == Ending::Crashed) {
            return 2;
        }
    }
    return 0;
}
