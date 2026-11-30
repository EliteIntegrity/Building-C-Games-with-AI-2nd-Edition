// The helpers for our tests of the runner's show command, in ShowTests.cpp:
// the runner run as a person runs it, runs replayed in the test, what show
// printed read back, and the records of the states the tests show.
#pragma once
#include <functional>  // std::function, for what a state must be
#include <optional>    // std::optional, for a state no run reached
#include <string>      // std::string, for records and what was shown
#include <vector>      // std::vector, for lines and choices
#include "rules/Choice.h"
#include "rules/Record.h"
#include "rules/Run.h"
#include "rules/View.h"
#include "words/Journal.h"

// What the runner did: the code it exited with, and what it printed
struct Shown
{
    int code = -1;
    std::string text;     // its output
    std::string errors;   // its errors
};

// The runner this build made, which RUNNER_PROGRAM names, with these words
// after it, given this record's text as record.txt in a folder of this
// name, made fresh with freshFolder() in the build folder, and what it did
Shown runRunner(const std::string& words, const std::string& record,
                const std::string& name);

// runner show, given this record, as runRunner() runs it
Shown runShow(const rules::Record& record, const std::string& name);

// The run the game starts from this record's seed, with the real data, with
// the record's choices made in it, all of which it must allow
rules::Run replayed(const rules::Record& record);

// From Chapter 28: the Field Journal the record's own fights make, choice
// by choice, as docs/JOURNAL.md says the game notes them, from an empty
// one: every choice made in a fight or that starts one, as the runner's
// show notes them to say its intentions
words::Journal journalOf(const rules::Record& record);

// A choice as a run's record writes it, as its line, such as "play 0 1"
std::string lineOf(const rules::Choice& choice);

// The text with no spaces or line ends at its start or end
std::string trimmed(const std::string& text);

// Whether the text has this line, with nothing else on it but spaces
bool hasLine(const std::string& text, const std::string& line);

// The lines of a section of what show printed: those after the line that
// starts with its heading, up to the first blank line
std::vector<std::string> section(const std::string& text,
                                 const std::string& heading);

// The choices show listed, each as the record line it starts with, which
// ends where two spaces do
std::vector<std::string> choicesIn(const std::string& text);

// The first record of a run the bot played, from a seed from 1 to 10, cut
// short where its run first passes this test, from no choices up, or
// nothing if no run does
std::optional<rules::Record> firstWhere(
    const std::function<bool(const rules::Run&)>& wanted);

// Whether the run is in a fight still going, whose View passes this test
bool fighting(const rules::Run& run,
              const std::function<bool(const rules::FightView&)>& wanted);

// Whether anyone in the fight has a status, the dead aside
bool anyStatus(const rules::FightView& view);

// The record of the bot's first fight, from its start, with the hero's
// health set to its most before each turn's end, until the Light is 0
rules::Record darkFight();

// From Chapter 27's Round 1, the record of the bot's first fight, from its
// start, with the hero's health set to its most before each turn's end,
// until the turn after rules::COLD_TURN, so the cold has set in
rules::Record coldFight();

// The record of the bot's first fight, from its start, where the dev
// screen gives the hero the first Gear card, by id, it has the Stamina for,
// which it then plays, so it's in play. The bot never takes one in the
// first ten seeds' runs
rules::Record gearFight();
