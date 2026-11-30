#include <cstddef>   // std::size_t, for places in lists
#include "Fields.h"
#include "Read.h"
#include "Words.h"

namespace content
{

namespace
{

// How a move's problems name it: move "bite", by its id, if it's usable, or
// else by its place among its enemy's moves, from 1, as in move 2
std::string moveName(const nlohmann::json& move, std::size_t place)
{
    if (move.is_object())
    {
        const auto id = move.find("id");
        if (id != move.end() && isId(*id))
        {
            return "move \"" + id->get<std::string>() + "\"";
        }
    }
    return "move " + std::to_string(place);
}

// Checks that a move's kind is the one its effects make it, since in the
// Dim the kind is all the player sees of it, and notes it if not: a move
// with a damage effect is an attack, one with a guard effect and no damage
// effect is a guard move, and one with neither is a trick
void checkKind(ObjectReader& move, rules::MoveKind kind,
               const std::vector<rules::Effect>& effects)
{
    bool damage = false;
    bool guard = false;
    for (const rules::Effect& effect : effects)
    {
        damage = damage || effect.kind == rules::EffectKind::Damage;
        guard = guard || effect.kind == rules::EffectKind::Guard;
    }

    const std::string written = shown(*move.find("kind"));
    if (damage && kind != rules::MoveKind::Attack)
    {
        move.note("it has a damage effect, so \"kind\" must be attack, not " +
                  written);
    }
    else if (!damage && guard && kind != rules::MoveKind::Guard)
    {
        move.note("it has a guard effect and no damage effect, so \"kind\" "
                  "must be guard, not " +
                  written);
    }
    else if (!damage && !guard && kind != rules::MoveKind::Trick)
    {
        move.note("it has no damage or guard effect, so \"kind\" must be "
                  "trick, not " +
                  written);
    }
}

// Reads the move at this place, from 1, among an enemy's moves, noting
// what's wrong with it. The usable ids of the moves before it are given, so
// a repeat can be told, and its own is added. Returns the move, or nothing
// if anything is wrong with it
std::optional<rules::MoveDef> readMove(const nlohmann::json& value,
                                       std::size_t place,
                                       std::set<std::string>& usableIds,
                                       std::vector<std::string>& notes)
{
    const std::string name = moveName(value, place);
    if (!value.is_object())
    {
        notes.push_back(name + ": must be an object, not " + shown(value));
        return std::nullopt;
    }
    const std::size_t before = notes.size();
    ObjectReader move(value, name + ": ", notes);
    move.onlyFields({"id", "name", "kind", "effects"}, "a move");

    rules::MoveDef made;
    const std::optional<std::string> id = move.id("id");
    if (id.has_value())
    {
        if (!usableIds.insert(*id).second)
        {
            move.note("an earlier move has the same id");
        }
        made.id = *id;
    }
    made.name = move.text("name").value_or("");
    const std::optional<rules::MoveKind> kind = move.word("kind", MOVE_KINDS);
    made.kind = kind.value_or(made.kind);

    // The effects are counted from 1, in the order the enemy carries them
    // out, as its own self
    const nlohmann::json* effects = move.list("effects", "a list of effects");
    bool effectsFine = effects != nullptr;
    if (effects != nullptr)
    {
        for (std::size_t at = 0; at < effects->size(); ++at)
        {
            const std::string where =
                name + ", effect " + std::to_string(at + 1) + ": ";
            const std::optional<rules::Effect> effect =
                readEffect((*effects)[at], where, true, notes);
            if (effect.has_value())
            {
                made.effects.push_back(*effect);
            }
            effectsFine = effectsFine && effect.has_value();
        }
    }

    // A mistake in the kind or an effect would make the two disagree too,
    // so they're compared only when both are otherwise fine
    if (kind.has_value() && effectsFine)
    {
        checkKind(move, *kind, made.effects);
    }

    if (notes.size() != before)
    {
        return std::nullopt;
    }
    return made;
}

// Reads one enemy, noting what's wrong with it. The usable ids of the
// enemies before it are given, so a repeat can be told, and its own is
// added. Returns the enemy, or nothing if anything is wrong with it
std::optional<rules::EnemyDef> readEnemy(const nlohmann::json& value,
                                         std::set<std::string>& usableIds,
                                         std::vector<std::string>& notes)
{
    if (!value.is_object())
    {
        notes.push_back("must be an object, not " + shown(value));
        return std::nullopt;
    }
    const std::size_t before = notes.size();
    ObjectReader enemy(value, "", notes);
    enemy.onlyFields({"id", "name", "health", "moves", "pattern"},
                     "an enemy");

    rules::EnemyDef made;
    const std::optional<std::string> id = enemy.id("id");
    if (id.has_value())
    {
        if (!usableIds.insert(*id).second)
        {
            enemy.note("an earlier enemy has the same id");
        }
        made.id = *id;
    }
    made.name = enemy.text("name").value_or("");
    made.health = enemy.number("health", 1, MOST_NUMBER).value_or(1);

    // The moves are counted from 1. Their order matters, since EnemyMoved
    // names a move by its place in them. Their ids as they're written are
    // what the pattern may name, even in moves with problems of their own
    const nlohmann::json* moves = enemy.list("moves", "a list of moves");
    std::set<std::string> movesIds;
    if (moves != nullptr)
    {
        if (moves->empty())
        {
            enemy.note("\"moves\" must have at least one move");
        }
        std::set<std::string> usableMoveIds;
        for (std::size_t place = 1; place <= moves->size(); ++place)
        {
            const nlohmann::json& move = (*moves)[place - 1];
            const std::string* written = writtenId(move);
            if (written != nullptr)
            {
                movesIds.insert(*written);
            }
            const std::optional<rules::MoveDef> read =
                readMove(move, place, usableMoveIds, notes);
            if (read.has_value())
            {
                made.moves.push_back(*read);
            }
        }
    }

    // Without a list of moves, the pattern's ids can't be judged
    const nlohmann::json* pattern =
        enemy.list("pattern", "a list of its moves' ids");
    if (pattern != nullptr)
    {
        if (pattern->empty())
        {
            enemy.note("\"pattern\" must name at least one move");
        }
        if (moves != nullptr)
        {
            enemy.checkNames("pattern", *pattern, movesIds,
                             "one of its moves");
        }
        for (const nlohmann::json& named : *pattern)
        {
            if (named.is_string())
            {
                made.pattern.push_back(named.get<std::string>());
            }
        }
    }

    if (notes.size() != before)
    {
        return std::nullopt;
    }
    return made;
}

}

void readEnemies(const Parsed& file, rules::Catalog& catalog,
                 std::vector<Problem>& problems)
{
    std::set<std::string> usableIds;
    const nlohmann::json& enemies = file.value;
    for (std::size_t place = 1; place <= enemies.size(); ++place)
    {
        const nlohmann::json& value = enemies[place - 1];

        // The fields named twice come first, then the rest
        std::vector<std::string> notes = repeatNotes(file, place);
        const std::optional<rules::EnemyDef> enemy =
            readEnemy(value, usableIds, notes);
        const std::string entry = entryName(value, place);
        for (const std::string& what : notes)
        {
            problems.push_back(Problem{"enemies.json", entry, what});
        }
        if (enemy.has_value())
        {
            catalog.enemies[enemy->id] = *enemy;
        }
    }
}

}
