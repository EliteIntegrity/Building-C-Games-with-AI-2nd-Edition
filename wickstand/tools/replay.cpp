// The replay tool: replays a run's record without a window, and prints the
// fingerprint its run reaches, or the fingerprint at every second of the
// record, so that two runs that part, such as one record replayed on two
// builds, can be compared line by line to find the second they part.
//
// Run it from the build's folder as
//
//     replay <record>
//     replay --seconds <record>
//     replay --tally <record>...
//
// The first prints the fingerprint the run has once the record's last call
// is made, as 16 hexadecimal digits alone on a line, just as a golden run's
// .fingerprint file holds it. The second prints a line for each second of
// the record's steps, each 120 of them, with the steps made so far, the
// run's clock and its fingerprint then, and a last line for once its last
// call is made, such as
//
//     0:01 step 120 clock 0:00.00 1f2e3d4c5b6a7980
//     0:02 step 240 clock 0:00.90 66d0e1c2b3a49587
//     end step 300 clock 0:01.40 3a5bf5461be5afd6
//
// The run's clock stops on the title and while the run is held, and jumps
// at a skip, so the seconds are counted by the record's steps instead.
//
// The third prints each record's tally, from tools/tally.h, and with
// several, their tally together: how its run ended and when, its level,
// the damage taken and how much a minute of play, the share each kind of
// creature dealt, how the swoops ended, and the creatures felled a minute,
// and whether the dev screen helped. It's how a person's runs are
// measured, such as the bats' share of their damage, which the design aims
// for (decision 34).
//
// A crash log, which the game leaves in the saves folder when an error it
// didn't expect ends it, is replayed as the record it holds, to its last
// finished call before the error, as in replay crash-1.txt, but only once
// it's whole, ending with its line that says so (see flow/crash.h).
//
// The tool ends with 1, saying why, if it's given no record, or one it
// can't read, a crash log cut short, or one from another version of the
// game. It plays by the
// design's numbers, as the game does.
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

#include "flow/crash.h"
#include "rules/record.h"
#include "rules/run.h"
#include "tally.h"

namespace {

// What the tool says when it's run the wrong way.
constexpr char kUsage[] =
    "Replays a run's record, and prints the fingerprint its run reaches.\n"
    "\n"
    "    replay <record>             the fingerprint once its last call is\n"
    "                                made, as a .fingerprint file holds it\n"
    "    replay --seconds <record>   the fingerprint at every second of its\n"
    "                                steps, and once its last call is made\n"
    "    replay --tally <record>...  what each run did, and all together:\n"
    "                                the damage, the share each kind dealt,\n"
    "                                how the swoops ended, the\n"
    "                                creatures felled, and when it ended\n";

// Returns the whole text of a file, or nothing if it can't be read.
std::optional<std::string> textOf(const char* path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        return std::nullopt;
    }
    std::ostringstream text;
    text << file.rdbuf();
    return text.str();
}

// Writes a fingerprint as a .fingerprint file holds it: 16 lowercase
// hexadecimal digits.
std::string hexOf(uint64_t fingerprint) {
    char text[24];
    std::snprintf(text, sizeof text, "%016llx",
                  static_cast<unsigned long long>(fingerprint));
    return text;
}

// Writes a number of steps as the minutes and seconds they take, such as
// 1:30.
std::string secondsText(int64_t steps) {
    const int64_t seconds = steps / kStepsPerSecond;
    char text[32];
    std::snprintf(text, sizeof text, "%lld:%02lld",
                  static_cast<long long>(seconds / 60),
                  static_cast<long long>(seconds % 60));
    return text;
}

// Writes the time on a run's clock as minutes, seconds and hundredths,
// such as 2:30.42.
std::string clockText(int32_t clock) {
    const int32_t seconds = clock / kStepsPerSecond;
    const int32_t hundredths = clock % kStepsPerSecond * 100 / kStepsPerSecond;
    char text[32];
    std::snprintf(text, sizeof text, "%d:%02d.%02d", seconds / 60,
                  seconds % 60, hundredths);
    return text;
}

// Prints one line of the fingerprints at every second: what it's at, the
// steps made, the run's clock and its fingerprint.
void printSecond(std::string_view at, int64_t steps, const Run& run) {
    std::printf("%.*s step %lld clock %s %s\n", static_cast<int>(at.size()),
                at.data(), static_cast<long long>(steps),
                clockText(run.world().clock).c_str(),
                hexOf(run.fingerprint()).c_str());
}

// Replays a record a call at a time, printing the run's fingerprint after
// every second of its steps, and once its last call is made.
void printEverySecond(const Record& record) {
    Run run(record.seed);
    int64_t steps = 0;
    for (const Call& call : record.calls) {
        if (call.kind != CallKind::Step) {
            RecordTally unused;
            makeCall(run, call, unused);
            continue;
        }
        for (int32_t i = 0; i < call.count; ++i) {
            run.step(Steer{call.x, call.y});
            ++steps;
            if (steps % kStepsPerSecond == 0) {
                printSecond(secondsText(steps), steps, run);
            }
        }
    }
    printSecond("end", steps, run);
}

// Reads the record at a path, of this version, or the record a crash log
// there holds, or says on the console why it can't, and gives nothing.
std::optional<Record> recordAt(const char* path) {
    std::optional<std::string> text = textOf(path);
    if (!text) {
        std::fprintf(stderr, "replay: %s can't be read\n", path);
        return std::nullopt;
    }
    const bool crash = text->starts_with(kCrashHeading);
    if (crash && !crashLogWhole(*text)) {
        std::fprintf(stderr,
                     "replay: %s is a crash log cut short, which isn't "
                     "replayed in part, since a whole one ends with the "
                     "line \"%s\"\n",
                     path, kCrashWhole);
        return std::nullopt;
    }
    std::optional<Record> record =
        crash ? recordInCrashLog(*text) : readRecord(*text);
    if (!record) {
        std::fprintf(stderr, "replay: %s isn't a record a run can read\n",
                     path);
        return std::nullopt;
    }
    if (record->version != kGameVersion) {
        std::fprintf(stderr,
                     "replay: %s is a record of version %s, but this is "
                     "version %s, and a record replays only on its own\n",
                     path, record->version.c_str(), kGameVersion);
        return std::nullopt;
    }
    return record;
}

// Prints the tally of each record named, and of them all together, or
// says why one can't be tallied, and returns the code to end with.
int printTallies(int count, char* paths[]) {
    std::vector<RecordTally> tallies;
    for (int i = 0; i < count; ++i) {
        std::optional<Record> record = recordAt(paths[i]);
        if (!record) {
            return 1;
        }
        tallies.push_back(tallyOf(*record));
    }
    std::fputs(tallyText(tallies).c_str(), stdout);
    return 0;
}

} // namespace

// Replays the record named on the command line, and prints its fingerprint
// or its fingerprints at every second, or tallies the records named.
int main(int argc, char* argv[]) {
    const std::string_view first = argc > 1 ? argv[1] : "";
    if (first == "--tally" && argc > 2) {
        return printTallies(argc - 2, argv + 2);
    }
    const bool everySecond = argc == 3 && first == "--seconds";
    if ((argc != 2 && !everySecond) || first == "--tally") {
        std::fputs(kUsage, stderr);
        return 1;
    }
    const char* path = argv[argc - 1];
    std::optional<Record> record = recordAt(path);
    if (!record) {
        return 1;
    }
    if (everySecond) {
        printEverySecond(*record);
        return 0;
    }
    std::optional<Run> run = replay(*record);
    if (!run) {
        std::fprintf(stderr, "replay: %s couldn't be replayed\n", path);
        return 1;
    }
    std::printf("%s\n", hexOf(run->fingerprint()).c_str());
    return 0;
}
