// chapter12Catalog(), which makes Chapter 12's made-up enemies, cards and
// finds, as Chapter12Helpers.h lists them. It's apart from the other
// helpers, as Chapter 11's is
#include "Chapter12Helpers.h"

using namespace rules;

namespace
{

// An effect that hits or guards this target this much
Effect hitting(EffectKind kind, int amount, Target target)
{
    return Effect{kind, amount, 1, target};
}

// An effect that calls this many of an enemy into the fight
Effect calling(const std::string& enemy, int amount)
{
    Effect effect{EffectKind::Summon, amount, 1, Target::Self};
    effect.enemy = enemy;
    return effect;
}

// A move with this id, name, kind and effects
MoveDef moveOf(const std::string& id, const std::string& name, MoveKind kind,
               const std::vector<Effect>& effects = {})
{
    MoveDef move;
    move.id = id;
    move.name = name;
    move.kind = kind;
    move.effects = effects;
    return move;
}

// An attack that deals this much damage to the hero
MoveDef attack(const std::string& id, const std::string& name, int damage)
{
    return moveOf(id, name, MoveKind::Attack,
                  {hitting(EffectKind::Damage, damage, Target::Hero)});
}

// A guard move that gives its enemy this much Guard
MoveDef guarding(const std::string& id, const std::string& name, int guard)
{
    return moveOf(id, name, MoveKind::Guard,
                  {hitting(EffectKind::Guard, guard, Target::Self)});
}

// An enemy to add to the catalog: everything about it
struct MadeEnemy
{
    std::string id;
    std::string name;
    int health = 1;
    std::vector<MoveDef> moves;
    std::vector<std::string> pattern;
    std::vector<ChanceDef> chances;
    std::vector<RuleDef> rules;
    std::vector<Trigger> triggers;
};

// Adds a made-up enemy
void add(Catalog& catalog, const MadeEnemy& made)
{
    EnemyDef enemy;
    enemy.id = made.id;
    enemy.name = made.name;
    enemy.health = made.health;
    enemy.moves = made.moves;
    enemy.pattern = made.pattern;
    enemy.chances = made.chances;
    enemy.rules = made.rules;
    enemy.triggers = made.triggers;
    catalog.enemies[enemy.id] = enemy;
}

// Chapter 12's made-up enemies that call others in, and the Brewer
void addCallers(Catalog& catalog)
{
    add(catalog, {"rat", "Rat", 6, {attack("nip", "Nip", 2)}, {"nip"}});
    add(catalog, {"piper", "Piper", 30,
                  {moveOf("pipe", "Pipe", MoveKind::Trick,
                          {calling("rat", 2)})},
                  {"pipe"}});
    add(catalog, {"beacon", "Beacon", 30, {}, {}, {}, {},
                  {Trigger{Moment::TurnStart, {calling("rat", 1)}}}});
    add(catalog, {"warren", "Warren", 30, {}, {}, {}, {},
                  {Trigger{Moment::TurnEnd, {calling("lurker", 1)}}}});

    Effect brew{EffectKind::ApplyStatus, 2, 1, Target::AllEnemies};
    brew.status = Status::Bleed;
    add(catalog, {"brewer", "Brewer", 30,
                  {moveOf("brew", "Brew", MoveKind::Trick, {brew})},
                  {"brew"}});
}

// Chapter 12's made-up enemies with chances and rules
void addChoosers(Catalog& catalog)
{
    add(catalog, {"gambler", "Gambler", 30,
                  {attack("jab", "Jab", 3), guarding("cover", "Cover", 5),
                   moveOf("taunt", "Taunt", MoveKind::Trick)},
                  {"whim", "jab"},
                  {ChanceDef{"whim", {{"jab", 2}, {"cover", 1},
                                      {"taunt", 1}}}}});
    add(catalog, {"mole", "Mole", 20,
                  {attack("scratch", "Scratch", 3), guarding("dig", "Dig", 10)},
                  {"scratch"}, {},
                  {RuleDef{When::HealthBelowHalf, "dig"}}});
    add(catalog, {"howler", "Howler", 20,
                  {attack("growl", "Growl", 2), attack("howl", "Howl", 9)},
                  {"growl"}, {}, {RuleDef{When::Alone, "howl"}}});
    add(catalog, {"shade", "Shade", 20,
                  {attack("brush", "Brush", 1),
                   attack("smother", "Smother", 7)},
                  {"brush"}, {}, {RuleDef{When::InDark, "smother"}}});
    add(catalog, {"warlock", "Warlock", 20,
                  {attack("zap", "Zap", 1),
                   moveOf("hex", "Hex", MoveKind::Trick),
                   moveOf("curse", "Curse", MoveKind::Trick)},
                  {"zap"}, {},
                  {RuleDef{When::Alone, "hex"},
                   RuleDef{When::InDark, "curse"}}});
    add(catalog, {"brooder", "Brooder", 20,
                  {attack("peck", "Peck", 1), attack("rage", "Rage", 8),
                   guarding("sulk", "Sulk", 4)},
                  {"peck"},
                  {ChanceDef{"tantrum", {{"rage", 1}, {"sulk", 1}}}},
                  {RuleDef{When::Alone, "tantrum"}}});
    add(catalog, {"drummer", "Drummer", 40,
                  {attack("one", "One", 1), attack("two", "Two", 2),
                   attack("three", "Three", 3), attack("roll", "Roll", 9)},
                  {"one", "two", "three"}, {},
                  {RuleDef{When::HealthBelowHalf, "roll"}}});
}

// Chapter 12's made-up cards and finds
void addCardsAndFinds(Catalog& catalog)
{
    CardDef lure;
    lure.id = "lure";
    lure.name = "Lure";
    lure.text = "Call a Rat";
    lure.kind = CardKind::Skill;
    lure.effects = {calling("rat", 1)};
    catalog.cards[lure.id] = lure;

    CardDef bait;
    bait.id = "bait";
    bait.name = "Bait";
    bait.text = "Deal 9 damage, then call a Rat";
    bait.kind = CardKind::Attack;
    bait.effects = {hitting(EffectKind::Damage, 9, Target::Chosen),
                    calling("rat", 1)};
    catalog.cards[bait.id] = bait;

    // Adds a made-up find with one trigger
    const auto addFind = [&](const std::string& id, const std::string& name,
                             const std::string& text, const Trigger& trigger)
    {
        FindDef find;
        find.id = id;
        find.name = name;
        find.text = text;
        find.triggers = {trigger};
        catalog.finds[id] = find;
    };
    addFind("rat_bell", "Rat Bell", "At the start of each fight, call a Rat",
            Trigger{Moment::FightStart, {calling("rat", 1)}});
    addFind("funeral_bell", "Funeral Bell", "After each fight, call a Rat",
            Trigger{Moment::FightEnd, {calling("rat", 1)}});
    addFind("thorn_ring", "Thorn Ring",
            "At the start of each of your turns, deal 11 damage to every "
            "enemy",
            Trigger{Moment::TurnStart,
                    {hitting(EffectKind::Damage, 11, Target::AllEnemies)}});
    addFind("snuffer", "Snuffer",
            "At the start of each of your turns, put the lamp out",
            Trigger{Moment::TurnStart,
                    {Effect{EffectKind::SetLight, 0, 1, Target::Self}}});
}

}

Catalog chapter12Catalog()
{
    Catalog catalog = chapter11Catalog();
    addCallers(catalog);
    addChoosers(catalog);
    addCardsAndFinds(catalog);
    return catalog;
}
