// The reader of enemies.json, as docs/DATA.md gives it: each enemy, its
// moves, its pattern and triggers, and from Chapter 12, its chances, with
// their picks, and its rules
#include <cstddef>   // std::size_t, for places in lists
#include "Fields.h"
#include "Read.h"
#include "Words.h"

namespace content
{

namespace
{

// The most a pick's weight may be. Its least is 1
constexpr int MOST_WEIGHT = 99;

// The fewest picks a chance may have, since a chance with one would always
// make the same move, which the move itself says more simply
constexpr std::size_t FEWEST_PICKS = 2;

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

// The name a move or a chance is given before what's wrong with it: by its
// id, if it's usable, as in move "bite", or else by its place, from 1, as
// in move 2. Kind is "move" or "chance"
std::string nameOf(const char* kind, const nlohmann::json& value,
                   std::size_t place)
{
    const std::optional<std::string> usable = usableId(value);
    return usable.has_value() ? std::string(kind) + " \"" + *usable + "\""
                              : std::string(kind) + " " +
                                    std::to_string(place);
}

// Reads the move at this place, from 1, among an enemy's moves, noting
// what's wrong with it after its name, as nameOf() gives it. The usable ids
// of the moves before it are given, so a repeat can be told, and its own is
// added
rules::MoveDef readMove(const nlohmann::json& value, std::size_t place,
                        std::set<std::string>& usableIds,
                        const KnownIds& known,
                        std::vector<std::string>& notes)
{
    const std::string name = nameOf("move", value, place);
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
                    false, known, made.effects, notes);

    // A mistake in the kind or an effect would make the two disagree too,
    // so they're compared only when both are otherwise fine
    if (kind.has_value() && effectsFine)
    {
        checkKind(move, *kind, made.effects);
    }
    return made;
}

// Reads one pick of a chance, noting what's wrong with it after where, as
// in chance "strike", pick 1: . Its move must be one of the ids written in
// its enemy's moves, which is judged only when moveIds has them, and its
// weight from 1 to MOST_WEIGHT
rules::Pick readPick(const nlohmann::json& value, const std::string& where,
                     const std::set<std::string>* moveIds,
                     std::vector<std::string>& notes)
{
    rules::Pick made;
    ObjectReader pick(value, where, notes);
    if (!pick.isObject())
    {
        return made;
    }
    pick.onlyFields({"move", "weight"}, "a pick");
    const nlohmann::json* move = pick.need("move");
    if (move != nullptr)
    {
        made.move = move->is_string() ? move->get<std::string>() : "";
        if (moveIds != nullptr &&
            (!move->is_string() || moveIds->count(made.move) == 0))
        {
            pick.wrong("move", "the id of one of its moves", *move);
        }
    }
    made.weight = pick.number("weight", 1, MOST_WEIGHT).value_or(1);
    return made;
}

// The ids a chance's or a move's id mustn't repeat: the usable ids of its
// enemy's moves, and of the chances before it
struct UsedIds
{
    const std::set<std::string>& moves;
    std::set<std::string>& chances;
};

// Reads the chance at this place, from 1, among an enemy's chances, noting
// what's wrong with it after its name, as nameOf() gives it. Its id can't
// be one of its enemy's moves' or an earlier chance's, and its own is added
// to the chances'. It has at least FEWEST_PICKS picks, whose moves are
// judged only when moveIds has them
rules::ChanceDef readChance(const nlohmann::json& value, std::size_t place,
                            UsedIds used,
                            const std::set<std::string>* moveIds,
                            std::vector<std::string>& notes)
{
    const std::string name = nameOf("chance", value, place);
    rules::ChanceDef made;
    ObjectReader chance(value, name + ": ", notes);
    if (!chance.isObject())
    {
        return made;
    }
    chance.onlyFields({"id", "picks"}, "a chance");

    // A pattern or a rule names a chance as it names a move, so a chance's
    // id must be told apart from its moves' as well as its other chances'
    const std::optional<std::string> usable = usableId(value);
    if (usable.has_value() && used.moves.count(*usable) > 0)
    {
        chance.note("a move has the same id");
        made.id = *usable;
    }
    else
    {
        made.id = chance.id(used.chances, "an earlier chance has the same id");
    }

    // The picks are counted from 1, in the order their weights are counted
    const nlohmann::json* picks = chance.list("picks", "a list of picks");
    if (picks != nullptr && picks->size() < FEWEST_PICKS)
    {
        chance.note("\"picks\" must have at least two picks");
    }
    if (picks != nullptr)
    {
        for (std::size_t pick = 1; pick <= picks->size(); ++pick)
        {
            const std::string at =
                name + ", pick " + std::to_string(pick) + ": ";
            made.picks.push_back(
                readPick((*picks)[pick - 1], at, moveIds, notes));
        }
    }
    return made;
}

// Reads the rule at this place, from 1, among an enemy's rules, noting
// what's wrong with it after "rule 2: ". Its move must be one of the ids
// written in its enemy's moves and chances, which is judged only when
// named has them
rules::RuleDef readRule(const nlohmann::json& value, std::size_t place,
                        const std::set<std::string>* named,
                        std::vector<std::string>& notes)
{
    rules::RuleDef made;
    ObjectReader rule(value, "rule " + std::to_string(place) + ": ", notes);
    if (!rule.isObject())
    {
        return made;
    }
    rule.onlyFields({"when", "move"}, "a rule");
    made.when = rule.word("when", WHENS).value_or(made.when);
    const nlohmann::json* move = rule.need("move");
    if (move != nullptr)
    {
        made.move = move->is_string() ? move->get<std::string>() : "";
        if (named != nullptr &&
            (!move->is_string() || named->count(made.move) == 0))
        {
            rule.wrong("move", "the id of one of its moves or chances",
                       *move);
        }
    }
    return made;
}

// Reads an enemy's moves, which are counted from 1. Their order matters,
// since EnemyMoved names a move by its place in them. The usable ids of
// the moves are gathered in usableIds
void readMoves(const nlohmann::json* moves, std::set<std::string>& usableIds,
               const KnownIds& known, rules::EnemyDef& made,
               std::vector<std::string>& notes)
{
    if (moves == nullptr)
    {
        return;
    }
    for (std::size_t place = 1; place <= moves->size(); ++place)
    {
        made.moves.push_back(
            readMove((*moves)[place - 1], place, usableIds, known, notes));
    }
}

// Reads an enemy's chances, if it has any. Their picks' moves are judged
// only when the enemy's moves are a list, and then moveIds has their ids
void readChances(const nlohmann::json* chances,
                 const std::set<std::string>& usableMoveIds,
                 const std::set<std::string>* moveIds,
                 rules::EnemyDef& made, std::vector<std::string>& notes)
{
    if (chances == nullptr)
    {
        return;
    }
    std::set<std::string> usableChanceIds;
    const UsedIds used{usableMoveIds, usableChanceIds};
    for (std::size_t place = 1; place <= chances->size(); ++place)
    {
        made.chances.push_back(readChance((*chances)[place - 1], place, used,
                                          moveIds, notes));
    }
}

// Reads one enemy, noting what's wrong with it. The usable ids of the
// enemies before it are given, so a repeat can be told, and its own is
// added
rules::EnemyDef readEnemy(const nlohmann::json& value,
                          std::set<std::string>& usableIds,
                          const KnownIds& known,
                          std::vector<std::string>& notes)
{
    rules::EnemyDef made;
    ObjectReader enemy(value, "", notes);
    if (!enemy.isObject())
    {
        return made;
    }
    enemy.onlyFields({"id", "name", "health", "moves", "pattern", "triggers",
                      "chances", "rules"},
                     "an enemy");
    made.id = enemy.id(usableIds, "an earlier enemy has the same id");
    made.name = enemy.text("name").value_or("");
    made.health = enemy.number("health", 1, MOST_NUMBER).value_or(1);

    std::set<std::string> usableMoveIds;
    const nlohmann::json* moves = enemy.list(
        "moves", "a list of moves", "\"moves\" must have at least one move");
    readMoves(moves, usableMoveIds, known, made, notes);

    // Its chances, which it may leave out, for none. Their picks name its
    // moves, as they're written, which can't be judged without a list
    std::set<std::string> moveIds;
    if (moves != nullptr)
    {
        moveIds = writtenIds(*moves);
    }
    const nlohmann::json* chances =
        enemy.optionalList("chances", "a list of chances");
    readChances(chances, usableMoveIds, moves != nullptr ? &moveIds : nullptr,
                made, notes);

    // The pattern and the rules name its moves' and chances' ids, as
    // they're written. Without a list of moves, or with chances that aren't
    // a list, they can't be judged
    std::set<std::string> plannable = moveIds;
    if (chances != nullptr)
    {
        const std::set<std::string> chanceIds = writtenIds(*chances);
        plannable.insert(chanceIds.begin(), chanceIds.end());
    }
    const bool chancesFine =
        chances != nullptr || enemy.find("chances") == nullptr;
    const std::set<std::string>* named =
        moves != nullptr && chancesFine ? &plannable : nullptr;
    const nlohmann::json* pattern =
        enemy.list("pattern", "a list of its moves' and chances' ids",
                   "\"pattern\" must name at least one move or chance");
    if (pattern != nullptr)
    {
        made.pattern = enemy.ids("pattern", *pattern, named,
                                 "one of its moves or chances");
    }

    // What it does at moments, and its rules, either of which it may leave
    // out, for none. Its rules are asked in their order
    readTriggers(enemy.optionalList("triggers", "a list of triggers"), known,
                 made.triggers, notes);
    const nlohmann::json* ruleList =
        enemy.optionalList("rules", "a list of rules");
    if (ruleList != nullptr)
    {
        for (std::size_t place = 1; place <= ruleList->size(); ++place)
        {
            made.rules.push_back(
                readRule((*ruleList)[place - 1], place, named, notes));
        }
    }
    return made;
}

}

void readEnemies(const Parsed& file, const KnownIds& known,
                 rules::Catalog& catalog, std::vector<Problem>& problems)
{
    std::set<std::string> usableIds;
    for (std::size_t place = 1; place <= file.value.size(); ++place)
    {
        std::vector<std::string> notes;
        const rules::EnemyDef enemy =
            readEnemy(file.value[place - 1], usableIds, known, notes);
        catalog.enemies[enemy.id] = enemy;
        addProblems(file, "enemies.json", place, notes, problems);
    }
}

}
