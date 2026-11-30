// Not part of the game: the picture program of Chapter 29's look check. It
// plays the game's real flow and look under SDL's offscreen driver, in a
// 1280 by 720 window, at sixty frames a second of real time, since the
// look's effects move by real time, and saves PNGs at chosen moments.
//
//   lookshots seven <out-folder>
//     Chapter 21's script again: seed 7, the title, the start, a dev-screen
//     skip to 2:30, the busy minute, the first cards, and a fall after the
//     dev screen sets the health low. Its record is saved beside the
//     pictures, for the replay tool to check.
//   lookshots follow <record> <out-folder> <plan>
//     Makes a record's run again through the flow, step by step and choice
//     by choice, drawing each frame, and saves the pictures its plan asks
//     for. At the record's end, it checks that the run's record is the one
//     it followed, and prints the fingerprint, for the replay tool to check.
#include <SDL3/SDL.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "flow/flow.h"
#include "flow/shown.h"
#include "look/look.h"
#include "rules/record.h"
#include "rules/run.h"

namespace {

// One frame at sixty a second, and one step's time, in nanoseconds; a step
// is given a nanosecond more than its share, which the flow carries over.
constexpr int64_t kFrame = 16666667;
constexpr int64_t kStepTime = 8333334;

SDL_Renderer* gRenderer = nullptr;
std::string gFolder;
Uint64 gNext = 0;  // when the next frame is due, in real nanoseconds

// Saves what's drawn as a PNG in the folder, by a name.
void save(const std::string& name) {
    SDL_Surface* shot = SDL_RenderReadPixels(gRenderer, nullptr);
    if (shot == nullptr) {
        std::printf("couldn't read pixels: %s\n", SDL_GetError());
        return;
    }
    const std::string path = gFolder + "/" + name + ".png";
    if (!SDL_SavePNG(shot, path.c_str())) {
        std::printf("couldn't save %s: %s\n", path.c_str(), SDL_GetError());
    }
    SDL_DestroySurface(shot);
}

// Waits until the next frame is due, so the look's effects move at their
// real pace, and notes when a frame is late.
int gLate = 0;
void pace() {
    const Uint64 now = SDL_GetTicksNS();
    if (now < gNext) {
        SDL_DelayPrecise(gNext - now);
        gNext += kFrame;
    } else {
        ++gLate;
        gNext = now + kFrame;
    }
}

// Prints where a run stands, for the report.
void describe(const Flow& flow, const std::string& name) {
    const World& world = flow.run().world();
    const int32_t seconds = world.clock / kStepsPerSecond;
    std::printf("%s: clock %d:%02d, steps %lld, phase %d, level %d, "
                "health %.0f, crawlers %zu, bats %zu, fingerprint %016llx,"
                " upgrades",
                name.c_str(), seconds / 60, seconds % 60,
                static_cast<long long>(flow.steps()),
                static_cast<int>(flow.run().phase()),
                static_cast<int>(world.level.number),
                static_cast<double>(world.caver.health),
                world.crawlers.size(), world.bats.size(),
                static_cast<unsigned long long>(flow.run().fingerprint()));
    for (int32_t i = 0; i < kUpgradeCount; ++i) {
        std::printf(" %d", static_cast<int>(world.upgrades[
            static_cast<size_t>(i)]));
    }
    std::printf("\n");
}

// Draws a frame, saves it if a name is given, shows it and waits for the
// next frame's time.
void frame(Look& look, const Flow& flow, const std::string& name = "") {
    look.draw(flow);
    if (!name.empty()) {
        save(name);
        describe(flow, name);
    }
    SDL_RenderPresent(gRenderer);
    pace();
}

// Chapter 21's script, as its builder's harness played it, but with the
// steering timed by the frames rather than the real clock.
int seven(Look& look) {
    Flow flow(7, true);
    double seconds = 0.0;
    bool still = false;
    bool cardsSaved = false;
    auto run = [&](double forSeconds, const char* name) {
        const double until = seconds + forSeconds;
        while (seconds < until) {
            seconds += 1.0 / 60.0;
            if (flow.choosing() && flow.cardsReady()) {
                if (!cardsSaved) {
                    look.draw(flow);
                    save("cards");
                    describe(flow, "cards");
                    cardsSaved = true;
                }
                flow.press(Command::Card1);
            }
            Steer steer;
            if (!still) {
                steer.x = static_cast<int32_t>(100.0 * std::cos(seconds * 0.6));
                steer.y = static_cast<int32_t>(100.0 * std::sin(seconds * 0.6));
            }
            flow.advance(kFrame, steer);
            frame(look, flow);
        }
        if (name != nullptr) {
            flow.advance(0, Steer{});
            frame(look, flow, name);
        }
    };
    run(2.0, "title");
    flow.press(Command::Other);
    run(4.0, "start");
    // The dev screen's skip to the first ring, at 2:30.
    flow.press(Command::Dev);
    flow.press(Command::Down);
    flow.press(Command::Down);
    flow.press(Command::Confirm);
    flow.press(Command::Dev);
    run(1.3, "busy_ring");
    run(2.5, "busy_rush");
    run(6.0, "busy_later");
    run(14.0, "busy_after");
    // The dev screen's health, set low, and the caver stands still.
    flow.press(Command::Dev);
    flow.press(Command::Up);
    flow.press(Command::Up);
    for (int i = 0; i < 12; ++i) {
        flow.press(Command::Left);
    }
    flow.press(Command::Confirm);
    flow.press(Command::Dev);
    still = true;
    for (int i = 0; i < 200 && flow.run().phase() == Phase::Playing; ++i) {
        run(0.1, nullptr);
    }
    run(1.0, "falling");
    run(2.2, "end");
    std::ofstream(gFolder + "/seven-record.txt", std::ios::binary)
        << writeRecord(flow.run().record());
    describe(flow, "seven, at its end");
    return 0;
}

// One picture a plan asks for.
struct Wanted {
    std::string kind;   // at, cards, tell, ended or last
    double number = 0;  // its seconds, or which offer
    std::string name;
    int need = -1;      // for a tell, an upgrade the caver must have
    bool done = false;
};

// Reads a plan, a picture to a line: "at 330 five_minutes", "cards 1
// first_cards", "tell 200 tell_a", "ended 1.5 won", "last end".
std::vector<Wanted> readPlan(const std::string& path) {
    std::vector<Wanted> plan;
    std::ifstream file(path);
    std::string line;
    while (std::getline(file, line)) {
        std::istringstream words(line);
        Wanted wanted;
        if ((words >> wanted.kind) && wanted.kind[0] != '#') {
            if (wanted.kind != "last") {
                words >> wanted.number;
            }
            words >> wanted.name;
            int need = 0;
            if (words >> need) {
                wanted.need = need;
            }
            plan.push_back(wanted);
        }
    }
    return plan;
}

// Says whether a bat's tell is one to picture, as Chapter 28's pictures
// found theirs: near the caver, its ring half closed, with crawlers about.
const Bat* tellToShow(const World& world, int need, bool loose) {
    if (need >= 0 && world.upgrades[static_cast<size_t>(need)] == 0) {
        return nullptr;
    }
    if (loose) {
        for (const Bat& bat : world.bats) {
            if (bat.move == BatMove::Tell &&
                distance(bat.pos, world.caver.pos) < 160.0f &&
                bat.left >= 20 && bat.left <= 50) {
                return &bat;
            }
        }
        return nullptr;
    }
    int crawlersNear = 0;
    for (const Crawler& crawler : world.crawlers) {
        if (distance(crawler.pos, world.caver.pos) < 90.0f) {
            ++crawlersNear;
        }
    }
    if (crawlersNear < 4) {
        return nullptr;
    }
    for (const Bat& bat : world.bats) {
        if (bat.move == BatMove::Tell &&
            distance(bat.pos, world.caver.pos) < 120.0f && bat.left >= 29 &&
            bat.left <= 35) {
            return &bat;
        }
    }
    return nullptr;
}

// Follows a record through the flow, saving what the plan asks for.
int follow(Look& look, const std::string& recordPath,
           const std::string& planPath) {
    std::ifstream file(recordPath, std::ios::binary);
    std::stringstream text;
    text << file.rdbuf();
    const std::optional<Record> record = readRecord(text.str());
    if (!record) {
        std::printf("not a record: %s\n", recordPath.c_str());
        return 1;
    }
    std::vector<Wanted> plan = readPlan(planPath);
    Flow flow(record->seed, true);
    size_t next = 0;      // the next call to make
    int32_t used = 0;     // the steps of that call's row already taken
    int64_t owed = 0;     // the steps owed by the frames so far
    int offers = 0;       // the offers met so far
    int64_t cardsFor = 0; // the frames the cards have been up
    int64_t endedFor = -1;
    bool compared = false;  // whether the record's been checked yet
    double fastUntil = 0;   // the clock before which nothing is drawn
    for (const Wanted& w : plan) {
        if (w.kind == "fastuntil") {
            fastUntil = w.number;
        }
    }
    std::erase_if(plan, [](const Wanted& w) { return w.kind == "fastuntil"; });
    auto planDone = [&]() {
        return std::all_of(plan.begin(), plan.end(),
                           [](const Wanted& w) { return w.done; });
    };
    while (!planDone()) {
        const World& world = flow.run().world();
        std::string name;
        const bool inRecord = next < record->calls.size();
        const Call* call = inRecord ? &record->calls[next] : nullptr;
        if (inRecord && call->kind == CallKind::Choose) {
            if (!flow.choosing()) {
                std::printf("a choice with no cards up, call %zu\n", next);
                return 1;
            }
            if (cardsFor == 0) {
                ++offers;
            }
            ++cardsFor;
            flow.advance(kFrame, Steer{});
            if (cardsFor >= 36 && flow.cardsReady()) {
                for (Wanted& w : plan) {
                    if (!w.done && w.kind == "cards" &&
                        static_cast<int>(w.number) == offers) {
                        look.draw(flow);
                        save(w.name);
                        describe(flow, w.name);
                        w.done = true;
                    }
                }
                flow.press(static_cast<Command>(
                    static_cast<int>(Command::Card1) + call->place));
                cardsFor = 0;
                ++next;
            }
            if (flow.run().world().clock >=
                static_cast<int32_t>(fastUntil * kStepsPerSecond)) {
                frame(look, flow);
            }
            continue;
        }
        if (inRecord && call->kind == CallKind::Light) {
            flow.press(Command::Other);
            ++next;
            call = next < record->calls.size() ? &record->calls[next]
                                               : nullptr;
        } else if (inRecord && call->kind != CallKind::Step) {
            std::printf("a dev screen's call, which this doesn't follow\n");
            return 1;
        }
        owed += 2;
        if (call != nullptr && call->kind == CallKind::Step) {
            const int64_t n = std::min<int64_t>(
                {owed, call->count - used, 3});
            const int64_t before = flow.steps();
            flow.advance(n * kStepTime, Steer{call->x, call->y});
            const auto taken = static_cast<int32_t>(flow.steps() - before);
            used += taken;
            owed = std::max<int64_t>(0, owed - taken);
            if (used == call->count) {
                ++next;
                used = 0;
            }
        } else if (call == nullptr) {
            flow.advance(kFrame, Steer{});
        } else {
            flow.advance(0, Steer{});
        }
        const Phase phase = flow.run().phase();
        if (endedFor < 0 && (phase == Phase::Falling ||
                             phase == Phase::Over || phase == Phase::Won)) {
            endedFor = 0;
        } else if (endedFor >= 0) {
            ++endedFor;
        }
        for (Wanted& w : plan) {
            if (w.done || !name.empty()) {
                continue;
            }
            const bool playing = phase == Phase::Playing;
            if (w.kind == "at" && playing &&
                world.clock >= static_cast<int32_t>(
                                   w.number * kStepsPerSecond)) {
                name = w.name;
            } else if ((w.kind == "tell" || w.kind == "tellloose") &&
                       playing &&
                       world.clock >= static_cast<int32_t>(
                                          w.number * kStepsPerSecond)) {
                if (const Bat* bat = tellToShow(world, w.need,
                                                w.kind == "tellloose")) {
                    const Vec2 corner = viewCorner(world.caver.pos);
                    const Vec2 middle = tellMiddle(*bat);
                    std::printf("%s: the tell's ring at %.0f, %.0f in the "
                                "window, %d steps left\n", w.name.c_str(),
                                static_cast<double>(middle.x - corner.x) * 2,
                                static_cast<double>(middle.y - corner.y) * 2,
                                static_cast<int>(bat->left));
                    name = w.name;
                }
            } else if (w.kind == "ended" && endedFor >= 0 &&
                       static_cast<double>(endedFor) >= w.number * 60.0) {
                name = w.name;
            } else if (w.kind == "last" && next >= record->calls.size()) {
                name = w.name;
            }
            if (!name.empty()) {
                w.done = true;
            }
        }
        if (!compared && next >= record->calls.size()) {
            compared = true;
            const bool same = writeRecord(flow.run().record()) ==
                              writeRecord(*record);
            std::printf("the record's end: its run's record %s the one "
                        "followed\n", same ? "is" : "ISN'T");
            describe(flow, "the record's end");
        }
        const bool fast = name.empty() && endedFor < 0 &&
                          flow.run().world().clock <
                              static_cast<int32_t>(fastUntil *
                                                   kStepsPerSecond);
        if (fast) {
            gNext = SDL_GetTicksNS();
        } else {
            frame(look, flow, name);
        }
        if (next >= record->calls.size() && endedFor > 60 * 30) {
            break;
        }
    }
    describe(flow, "where the following stopped");
    std::printf("late frames: %d\n", gLate);
    return 0;
}

} // namespace

int main(int argc, char* argv[]) {
    if (argc < 3) {
        std::printf("lookshots seven <out> | follow <record> <out> <plan>\n");
        return 1;
    }
    SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "offscreen");
    SDL_SetHint(SDL_HINT_RENDER_DRIVER, "software");
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        std::printf("no SDL: %s\n", SDL_GetError());
        return 1;
    }
    SDL_Window* window = nullptr;
    if (!SDL_CreateWindowAndRenderer("lookshots", 1280, 720, 0, &window,
                                     &gRenderer)) {
        std::printf("no window: %s\n", SDL_GetError());
        return 1;
    }
    std::printf("renderer %s\n", SDL_GetRendererName(gRenderer));
    int result = 1;
    {
        Look look(gRenderer);
        if (!look.ready()) {
            std::printf("the look isn't ready\n");
            return 1;
        }
        gNext = SDL_GetTicksNS();
        const std::string mode = argv[1];
        if (mode == "seven") {
            gFolder = argv[2];
            result = seven(look);
        } else if (mode == "follow" && argc >= 5) {
            gFolder = argv[3];
            result = follow(look, argv[2], argv[4]);
        }
    }
    SDL_DestroyRenderer(gRenderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return result;
}
