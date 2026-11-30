// The Field Journal, as Journal.h says, from Chapter 28: what it has met
// and seen, noting a fight's choices, and the journal as the settings' save
// holds it.
#include "Journal.h"
#include <cstddef>   // std::size_t, for places in the fight and the moves
#include <sstream>   // std::istringstream, to read the save's lines
#include "rules/Enemy.h"

namespace words
{

namespace
{

// The entry of the enemy with this id, or nullptr if it hasn't been met
JournalEntry* entryOf(Journal& journal, const std::string& enemy)
{
    for (JournalEntry& entry : journal.entries)
    {
        if (entry.enemy == enemy)
        {
            return &entry;
        }
    }
    return nullptr;
}

// Meets the enemy with this id, if it hasn't been met, after those met
// before it, and returns its entry and whether that was new
JournalEntry& meet(Journal& journal, const std::string& enemy, bool& isNew)
{
    JournalEntry* entry = entryOf(journal, enemy);
    if (entry != nullptr)
    {
        return *entry;
    }
    isNew = true;
    journal.entries.push_back(JournalEntry{enemy, {}});
    return journal.entries.back();
}

// Sees this move of the enemy with this id, meeting the enemy if it must,
// if it hasn't been seen, after those seen before it, and says whether
// that was new
bool see(Journal& journal, const std::string& enemy, const std::string& move)
{
    bool isNew = false;
    JournalEntry& entry = meet(journal, enemy, isNew);
    for (const std::string& seen : entry.moves)
    {
        if (seen == move)
        {
            return isNew;
        }
    }
    entry.moves.push_back(move);
    return true;
}

// Meets every enemy in the View, from the left, and says whether any was
// new
bool meetAll(Journal& journal, const rules::FightView& view)
{
    bool isNew = false;
    for (const rules::EnemyView& enemy : view.enemies)
    {
        meet(journal, enemy.id, isNew);
    }
    return isNew;
}

// The id of the move an EnemyMoved event says its enemy made, from its
// definition's moves in the catalog, or "" if the catalog hasn't it
std::string moveMade(const rules::Event& event, const std::string& enemy,
                     const rules::Catalog& catalog)
{
    const rules::EnemyDef* def = catalog.findEnemy(enemy);
    if (def == nullptr || event.amount < 0 ||
        event.amount >= static_cast<int>(def->moves.size()))
    {
        return "";
    }
    return def->moves[static_cast<std::size_t>(event.amount)].id;
}

}

bool hasMet(const Journal& journal, const std::string& enemy)
{
    for (const JournalEntry& entry : journal.entries)
    {
        if (entry.enemy == enemy)
        {
            return true;
        }
    }
    return false;
}

bool hasSeen(const Journal& journal, const std::string& enemy,
             const std::string& move)
{
    for (const JournalEntry& entry : journal.entries)
    {
        if (entry.enemy != enemy)
        {
            continue;
        }
        for (const std::string& seen : entry.moves)
        {
            if (seen == move)
            {
                return true;
            }
        }
    }
    return false;
}

bool noteFight(Journal& journal, const rules::FightView& before,
               const std::vector<rules::Event>& events,
               const rules::FightView& after, const rules::Catalog& catalog)
{
    bool isNew = meetAll(journal, before);

    // A move is seen only where the View as the choice was made named it,
    // as the lamp shows a move in full, and its enemy then made it
    for (const rules::Event& event : events)
    {
        if (event.kind != rules::EventKind::EnemyMoved || event.who < 0 ||
            event.who >= static_cast<int>(before.enemies.size()))
        {
            continue;
        }
        const rules::EnemyView& enemy =
            before.enemies[static_cast<std::size_t>(event.who)];
        const std::string& named = enemy.intention.move;
        if (!named.empty() && named == moveMade(event, enemy.id, catalog))
        {
            isNew = see(journal, enemy.id, named) || isNew;
        }
    }
    return meetAll(journal, after) || isNew;
}

std::string journalText(const Journal& journal)
{
    std::string text;
    for (const JournalEntry& entry : journal.entries)
    {
        text += "met " + entry.enemy + "\n";
        for (const std::string& move : entry.moves)
        {
            text += "seen " + entry.enemy + " " + move + "\n";
        }
    }
    return text;
}

Journal journalFrom(const std::string& text)
{
    Journal journal;
    std::istringstream lines(text);
    std::string line;
    while (std::getline(lines, line))
    {
        // A line's words, as many as there are, so one with too many is
        // passed by, as one with too few is
        std::istringstream words(line);
        std::vector<std::string> said;
        std::string word;
        while (words >> word)
        {
            said.push_back(word);
        }
        if (said.size() == 2 && said[0] == "met")
        {
            bool isNew = false;
            meet(journal, said[1], isNew);
        }
        else if (said.size() == 3 && said[0] == "seen")
        {
            see(journal, said[1], said[2]);
        }
    }
    return journal;
}

}
