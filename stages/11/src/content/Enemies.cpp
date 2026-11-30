#include <cstddef>   // std::size_t, for places in lists
#include "Fields.h"
#include "Read.h"
#include "Words.h"

namespace content
{

namespace
{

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
// what's wrong with it after its name: move "bite", by its id, if it's
// usable, or else by its place, as in move 2. The usable ids of the moves
// before it are given, so a repeat can be told, and its own is added
rules::MoveDef readMove(const nlohmann::json& value, std::size_t place,
                        std::set<std::string>& usableIds,
                        const std::set<std::string>* cardIds,
                        std::vector<std::string>& notes)
{
    const std::optional<std::string> usable = usableId(value);
    const std::string name = usable.has_value()
                                 ? "move \"" + *usable + "\""
                                 : "move " + std::to_string(place);
    rules::MoveDef made;
    ObjectReader move(value, name + ": ", notes);
    if (!move.isObject())
    {
        return made;
    }
    move.onlyFields({"id", "name", "kind", "effects"}, "a move");
    made.id = move.id(usableIds, "an earlier move has the same id");
    made.name = move.text("name").value_or("");
    const std::optional<rules::MoveKind> kind = move.word("kind", MOVE_KINDS);
    made.kind = kind.value_or(made.kind);

    // The enemy carries out its effects, as its own self, and has no chosen
    // enemy to aim them at
    const bool effectsFine =
        readEffects(move.list("effects", "a list of effects"), name + ", ",
                    false, cardIds, made.effects, notes);

    // A mistake in the kind or an effect would make the two disagree too,
    // so they're compared only when both are otherwise fine
    if (kind.has_value() && effectsFine)
    {
        checkKind(move, *kind, made.effects);
    }
    return made;
}

// Reads one enemy, noting what's wrong with it. The usable ids of the
// enemies before it are given, so a repeat can be told, and its own is
// added
rules::EnemyDef readEnemy(const nlohmann::json& value,
                          std::set<std::string>& usableIds,
                          const std::set<std::string>* cardIds,
                          std::vector<std::string>& notes)
{
    rules::EnemyDef made;
    ObjectReader enemy(value, "", notes);
    if (!enemy.isObject())
    {
        return made;
    }
    enemy.onlyFields({"id", "name", "health", "moves", "pattern", "triggers"},
                     "an enemy");
    made.id = enemy.id(usableIds, "an earlier enemy has the same id");
    made.name = enemy.text("name").value_or("");
    made.health = enemy.number("health", 1, MOST_NUMBER).value_or(1);

    // The moves are counted from 1. Their order matters, since EnemyMoved
    // names a move by its place in them
    const nlohmann::json* moves = enemy.list(
        "moves", "a list of moves", "\"moves\" must have at least one move");
    if (moves != nullptr)
    {
        std::set<std::string> usableMoveIds;
        for (std::size_t place = 1; place <= moves->size(); ++place)
        {
            made.moves.push_back(readMove((*moves)[place - 1], place,
                                          usableMoveIds, cardIds, notes));
        }
    }

    // The pattern names its moves' ids, as they're written. Without a list
    // of moves, they can't be judged
    const nlohmann::json* pattern =
        enemy.list("pattern", "a list of its moves' ids",
                   "\"pattern\" must name at least one move");
    if (pattern != nullptr)
    {
        made.pattern =
            enemy.ids("pattern", *pattern, moves, "one of its moves");
    }

    // What it does at moments, which it may leave out, for nothing
    readTriggers(enemy.optionalList("triggers", "a list of triggers"),
                 cardIds, made.triggers, notes);
    return made;
}

}

void readEnemies(const Parsed& file, const std::set<std::string>* cardIds,
                 rules::Catalog& catalog, std::vector<Problem>& problems)
{
    std::set<std::string> usableIds;
    for (std::size_t place = 1; place <= file.value.size(); ++place)
    {
        std::vector<std::string> notes;
        const rules::EnemyDef enemy =
            readEnemy(file.value[place - 1], usableIds, cardIds, notes);
        catalog.enemies[enemy.id] = enemy;
        addProblems(file, "enemies.json", place, notes, problems);
    }
}

}
