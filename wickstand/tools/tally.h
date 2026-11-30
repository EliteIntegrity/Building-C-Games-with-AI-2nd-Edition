// A record's tally: what its run did, measured as Chapter 28 measured
// John's runs, so that the replay tool can print it with --tally for any
// player's records. It replays the record a step at a time and adds up the
// damage each kind of creature dealt, the swoops begun while the run was
// played and how each ended, the creatures felled, the level reached, the
// time played and when the run ended, then writes them as words, with the
// shares and the rates a minute of play, for one record or several
// together.
//
// The bats' aim in docs/DESIGN.md is a share of all a person's damage, so
// several records' tally adds their damage up before taking the share. The
// rates are by the time played, the steps the record's own steps moved the
// clock, never by a skip's jump, and a record the dev screen helped, by a
// skip, a health set or an upgrade given, says so.
#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "rules/events.h"
#include "rules/record.h"
#include "rules/run.h"
#include "rules/tuning.h"
#include "rules/world.h"

// How a record's run had ended by the record's last call.
enum class RunEnd : uint8_t {
    NotLit,      // still on the title, its lamp never lit
    StillGoing,  // lit, and neither won nor fallen yet
    Won,         // held out to the end of the run's time
    Fell,        // its health reached 0
};

// What a record's run did, as its tally counts it.
struct RecordTally {
    uint64_t seed = 0;
    RunEnd ending = RunEnd::NotLit;
    // The run's clock at the record's end, in steps. The clock stops when
    // the caver falls or the run is won, so it's when the run ended.
    int32_t clock = 0;
    // The steps of the clock the record's steps played, leaving out what a
    // skip jumped, which the rates a minute are taken by.
    int32_t played = 0;
    int32_t level = 1;              // the level reached
    std::array<float, 3> damage{};  // the damage each kind of creature
                                    // dealt, in the order of CreatureKind
    int32_t swoops = 0;     // swoops begun while the run was played
    int32_t swoopsHit = 0;  // of those, the ones that hit the caver
    int32_t swoopsSafe = 0;  // that touched the caver, but while nothing
                             // could hurt it, and so did no harm
    int32_t swoopsCut = 0;   // still under way when the run ended or the
                             // record did, which no one can say would hit
    int32_t felled = 0;     // creatures felled, crawlers, elders and bats
    // The dev screen's calls in the record: health set, upgrades given and
    // skips, any of which make it a record the dev screen helped.
    int32_t healthSet = 0;
    int32_t given = 0;
    int32_t skips = 0;
};

// A swoop the tally is following, from its start to its end.
struct SwoopUnderWay {
    int32_t bat = 0;     // the swooping bat's id
    bool hit = false;    // whether it has hit the caver
    bool safe = false;   // whether it has touched a caver that was safe
};

// Returns the swoops in a tally that ended with no harm and not over a safe
// caver: missed, or dodged.
int32_t swoopsMissed(const RecordTally& tally);

// Says whether the dev screen helped a record's run.
bool helped(const RecordTally& tally);

// Makes one of a record's calls on a run, as replay in rules/run.h does,
// but for a row of steps, which the caller makes a step at a time, and
// counts a dev screen's call in a tally.
void makeCall(Run& run, const Call& call, RecordTally& tally);

// Adds a step's events to a tally, and follows the swoops under way: the
// damage dealt, and, only if the run was being played as the step began,
// each swoop begun, how each under way stands, and each that ended. A
// swoop begun outside play, as over a fallen caver, counts for nothing.
void tallyStep(RecordTally& tally, std::vector<SwoopUnderWay>& swoops,
               const std::vector<Event>& events, const World& world,
               const Tuning& tuning, bool playing);

// Replays a record a step at a time, by the design's numbers, and returns
// its tally. Only what happens while the run is played counts: the bats
// that circle over a fallen caver swoop at nothing.
RecordTally tallyOf(const Record& record);

// Writes the tally of each record as lines of words, and when there are
// several, the tally of them all together, such as
//
//     seed 7: fell at 9:33, level 22
//       damage 362.8 in 9:33 played, 38.0 a minute
//       pale crawlers 300.0 (82.7%), elder crawlers 23.6 (6.5%),
//       drip bats 39.2 (10.8%)
//       swoops 273: 6 hit, 265 missed, 1 over a safe caver, 1 cut short,
//       2.2% hit
//       felled 1911, 200.1 a minute
//
// though the damage each kind dealt and the swoops are a line each. A
// record the dev screen helped says so on its first line, with what it
// did, and the tally of several counts those it helped, and those never
// lit, apart.
std::string tallyText(const std::vector<RecordTally>& tallies);
