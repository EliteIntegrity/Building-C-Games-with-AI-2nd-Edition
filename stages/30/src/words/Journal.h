// The Field Journal, from Chapter 28: what the caver has met and seen of
// each enemy, kept across runs, as docs/JOURNAL.md says.
#pragma once
#include <string>    // std::string, for ids and the journal as text
#include <vector>    // std::vector, for the entries, the moves and events
#include "rules/Catalog.h"
#include "rules/Event.h"
#include "rules/View.h"

namespace words
{

// From Chapter 28: the Field Journal, a bestiary that fills in as the
// caver meets each enemy, from John's fourth playtest. It holds only ids,
// what's printed on them comes from the catalog, and it changes no rule:
// it changes only what the caver is told, as docs/JOURNAL.md says. The
// game keeps it in the settings' save, after the volumes, on every device

// One enemy's entry: the enemy's id, and the ids of the moves of it that the
// caver has seen, in the order each was first seen
struct JournalEntry
{
    std::string enemy;
    std::vector<std::string> moves;

    bool operator==(const JournalEntry&) const = default;
};

// The Field Journal: an entry for each enemy the caver has met, in the
// order each was first met, and nothing for one not met. Journal{} has met
// nothing, as a game with no journal saved starts
struct Journal
{
    std::vector<JournalEntry> entries;

    bool operator==(const Journal&) const = default;
};

// The name of the title's button that opens the journal, and of the screen
constexpr const char* FIELD_JOURNAL = "Field Journal";

// Whether the journal has met the enemy with this id
bool hasMet(const Journal& journal, const std::string& enemy);

// Whether the journal has seen this move of the enemy with this id
bool hasSeen(const Journal& journal, const std::string& enemy,
             const std::string& move);

// Notes what the caver saw of a fight in one choice, as docs/JOURNAL.md
// says, and returns whether that put anything new in the journal: before,
// the fight's View as the choice was made, or FightView{} where there was
// no fight; events, what the choice did, a run's or a fight's; and after,
// the fight's View once it was made. Every enemy in before or after is
// met, from the left. A move is seen when its enemy made it, by an
// EnemyMoved event, while before named that move as the enemy's
// intention, as the lamp shows it in full. The catalog says which move an
// EnemyMoved's amount is
bool noteFight(Journal& journal, const rules::FightView& before,
               const std::vector<rules::Event>& events,
               const rules::FightView& after, const rules::Catalog& catalog);

// The journal as the settings' save holds it, after the volumes: for each
// entry, in order, a line "met <enemy>", and then a line "seen <enemy>
// <move>" for each of its moves, in order, each line ending with a line
// break, as in
//
//     met pale_crawler
//     seen pale_crawler bite
//
// Journal{} is "", so a game that has met nothing saves the volumes alone
std::string journalText(const Journal& journal);

// The journal this text holds, as journalText() writes it, from the
// settings' save: a "met" line makes an entry, and a "seen" line one too,
// if the enemy has none yet, and then its move, each once, in the order the
// lines come. Every other line, the volumes' among them, and any line that
// isn't one of the two, with one id after "met" and two after "seen", is
// passed by. So a save from before Chapter 28 holds Journal{}
Journal journalFrom(const std::string& text);

}
