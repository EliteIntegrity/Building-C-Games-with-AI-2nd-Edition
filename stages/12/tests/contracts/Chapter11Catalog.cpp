// chapter11Catalog(), which makes Chapter 11's made-up cards, enemies and
// finds, as Chapter11Helpers.h lists them. It's apart from the other
// helpers, which together with it would make one file too long
#include "Chapter11Helpers.h"

using namespace rules;

namespace
{

// An effect that hits or guards this target this much, this many times
Effect hitting(EffectKind kind, int amount, Target target, int times = 1)
{
    return Effect{kind, amount, times, target};
}

// An effect that gives the target this many points of a status
Effect giving(Status status, int amount, Target target)
{
    Effect effect{EffectKind::ApplyStatus, amount, 1, target};
    effect.status = status;
    return effect;
}

// An effect that isn't aimed at anyone, of this kind and amount
Effect plain(EffectKind kind, int amount)
{
    return Effect{kind, amount, 1, Target::Self};
}

// An effect that adds this many copies of a card to a pile
Effect adding(const std::string& card, int amount, Pile pile)
{
    Effect effect{EffectKind::AddCard, amount, 1, Target::Self};
    effect.card = card;
    effect.pile = pile;
    return effect;
}

// The effect, carried out only when this condition holds
Effect when(Effect effect, Condition condition, int amount = 0)
{
    effect.condition = condition;
    effect.conditionAmount = amount;
    return effect;
}

// A card to add to the catalog: its id, name, text, kind and cost, and all
// it does
struct MadeCard
{
    std::string id;
    std::string name;
    std::string text;
    CardKind kind = CardKind::Skill;
    int cost = 0;
    std::vector<Effect> effects;
    bool usedUp = false;
    bool kept = false;
    std::vector<Trigger> triggers;
    std::vector<Perk> perks;
};

// Adds a made-up card
void add(Catalog& catalog, const MadeCard& made)
{
    CardDef card;
    card.id = made.id;
    card.name = made.name;
    card.text = made.text;
    card.kind = made.kind;
    card.cost = made.cost;
    card.effects = made.effects;
    card.usedUp = made.usedUp;
    card.kept = made.kept;
    card.triggers = made.triggers;
    card.perks = made.perks;
    catalog.cards[card.id] = card;
}

// Adds a made-up enemy with one move, or none if the move has no id
void addEnemy(Catalog& catalog, const std::string& id,
              const std::string& name, int health, const MoveDef& move,
              const std::vector<Trigger>& triggers = {})
{
    EnemyDef enemy;
    enemy.id = id;
    enemy.name = name;
    enemy.health = health;
    if (!move.id.empty())
    {
        enemy.moves = {move};
        enemy.pattern = {move.id};
    }
    enemy.triggers = triggers;
    catalog.enemies[id] = enemy;
}

// A move with this id, name, kind and effects
MoveDef moveOf(const std::string& id, const std::string& name, MoveKind kind,
               const std::vector<Effect>& effects)
{
    MoveDef move;
    move.id = id;
    move.name = name;
    move.kind = kind;
    move.effects = effects;
    return move;
}

// Adds a made-up find
void addFind(Catalog& catalog, const std::string& id, const std::string& name,
             const std::string& text, const std::vector<Trigger>& triggers,
             const std::vector<Perk>& perks = {})
{
    FindDef find;
    find.id = id;
    find.name = name;
    find.text = text;
    find.triggers = triggers;
    find.perks = perks;
    catalog.finds[id] = find;
}

// Chapter 11's made-up cards like the design's own, and those that give
// statuses
void addDesignsAndStatuses(Catalog& catalog)
{
    using K = EffectKind;
    using T = Target;
    add(catalog, {"chisel_strike", "Chisel Strike",
                  "Deal 3 damage and apply 3 Bleed", CardKind::Attack, 1,
                  {hitting(K::Damage, 3, T::Chosen),
                   giving(Status::Bleed, 3, T::Chosen)}});
    add(catalog, {"blind_swing", "Blind Swing",
                  "Deal 5 damage, or 12 in the Dark", CardKind::Attack, 1,
                  {when(hitting(K::Damage, 5, T::Chosen), Condition::NotDark),
                   when(hitting(K::Damage, 12, T::Chosen),
                        Condition::InDark)}});
    add(catalog, {"lamp_oil", "Lamp Oil", "Gain 3 Light. Used up",
                  CardKind::Skill, 1, {plain(K::ChangeLight, 3)}, true});
    add(catalog, {"flare", "Flare",
                  "Set the Light to 10, and every enemy is Exposed for 1 "
                  "turn. Used up",
                  CardKind::Skill, 1,
                  {plain(K::SetLight, 10),
                   giving(Status::Exposed, 1, T::AllEnemies)},
                  true});
    add(catalog, {"chalk_the_wall", "Chalk the Wall", "Gain 2 Guard. Kept",
                  CardKind::Skill, 0, {hitting(K::Guard, 2, T::Self)}, false,
                  true});
    add(catalog, {"douse", "Douse", "Set the Light to 0, and gain 2 Stamina",
                  CardKind::Skill, 0,
                  {plain(K::SetLight, 0), plain(K::GainStamina, 2)}});
    add(catalog, {"belay_rig", "Belay Rig",
                  "At the start of each of your turns, gain 3 Guard",
                  CardKind::Gear, 2, {}, false, false,
                  {Trigger{Moment::TurnStart,
                           {hitting(K::Guard, 3, T::Self)}}}});
    add(catalog, {"night_eyes", "Night Eyes",
                  "The Dark's extra damage no longer hits you, and in the "
                  "Dark your hits deal 2 more",
                  CardKind::Gear, 2, {}, false, false, {},
                  {Perk{PerkKind::IgnoreDarkDamage, 0},
                   Perk{PerkKind::DarkHitsHarder, 2}}});

    add(catalog, {"war_cry", "War Cry", "Gain 2 Might", CardKind::Skill, 0,
                  {giving(Status::Might, 2, T::Self)}});
    add(catalog, {"stance", "Stance", "Gain 2 Footing", CardKind::Skill, 0,
                  {giving(Status::Footing, 2, T::Self)}});
    add(catalog, {"rattle", "Rattle",
                  "An enemy you choose is Shaken for 2 turns",
                  CardKind::Skill, 0, {giving(Status::Shaken, 2, T::Chosen)}});
    add(catalog, {"expose", "Expose",
                  "An enemy you choose is Exposed for 2 turns",
                  CardKind::Skill, 0,
                  {giving(Status::Exposed, 2, T::Chosen)}});
    add(catalog, {"tremble", "Tremble", "You're Shaken for 1 turn",
                  CardKind::Skill, 0, {giving(Status::Shaken, 1, T::Self)}});
    add(catalog, {"lower_guard", "Lower Guard", "You're Exposed for 1 turn",
                  CardKind::Skill, 0, {giving(Status::Exposed, 1, T::Self)}});
    add(catalog, {"open_vein", "Open Vein", "Gain 3 Bleed", CardKind::Skill,
                  0, {giving(Status::Bleed, 3, T::Self)}});
    add(catalog, {"open_wound", "Open Wound", "Apply 4 Bleed",
                  CardKind::Skill, 0, {giving(Status::Bleed, 4, T::Chosen)}});
    add(catalog, {"bad_omen", "Bad Omen",
                  "Gain 5 Bleed, and be Shaken and Exposed for 2 turns",
                  CardKind::Skill, 0,
                  {giving(Status::Bleed, 5, T::Self),
                   giving(Status::Shaken, 2, T::Self),
                   giving(Status::Exposed, 2, T::Self)}});
    add(catalog, {"curse_all", "Curse All",
                  "Every enemy gains 3 Bleed, and is Shaken and Exposed for "
                  "2 turns",
                  CardKind::Skill, 0,
                  {giving(Status::Bleed, 3, T::AllEnemies),
                   giving(Status::Shaken, 2, T::AllEnemies),
                   giving(Status::Exposed, 2, T::AllEnemies)}});
}

// Chapter 11's other made-up cards
void addOtherCards(Catalog& catalog)
{
    using K = EffectKind;
    using T = Target;
    add(catalog, {"poke", "Poke", "Deal 1 damage", CardKind::Attack, 0,
                  {hitting(K::Damage, 1, T::Chosen)}});
    add(catalog, {"tap", "Tap", "Deal 0 damage", CardKind::Attack, 0,
                  {hitting(K::Damage, 0, T::Chosen)}});
    add(catalog, {"crouch", "Crouch", "Gain 0 Guard", CardKind::Skill, 0,
                  {hitting(K::Guard, 0, T::Self)}});
    add(catalog, {"layered_guard", "Layered Guard", "Gain 2 Guard twice",
                  CardKind::Skill, 0, {hitting(K::Guard, 2, T::Self, 2)}});
    add(catalog, {"bandage", "Bandage", "Heal 5 health", CardKind::Skill, 0,
                  {hitting(K::Heal, 5, T::Self)}});
    add(catalog, {"mend_foe", "Mend Foe", "An enemy you choose heals 4",
                  CardKind::Skill, 0, {hitting(K::Heal, 4, T::Chosen)}});
    add(catalog, {"rock", "Rock", "Deal 2 damage. Used up", CardKind::Attack,
                  0, {hitting(K::Damage, 2, T::Chosen)}, true});
    add(catalog, {"gather_rocks", "Gather Rocks", "Add 2 Rocks to your hand",
                  CardKind::Skill, 0, {adding("rock", 2, Pile::Hand)}});
    add(catalog, {"scatter_rocks", "Scatter Rocks",
                  "Add a Rock to your discard pile", CardKind::Skill, 0,
                  {adding("rock", 1, Pile::DiscardPile)}});
    add(catalog, {"muck", "Muck", "Does nothing", CardKind::Skill, 1, {}});
    add(catalog, {"gust", "Gust", "Lose 3 Light", CardKind::Skill, 0,
                  {plain(K::ChangeLight, -3)}});
    add(catalog, {"keepsake", "Keepsake", "Gain 1 Light. Kept. Used up",
                  CardKind::Skill, 0, {plain(K::ChangeLight, 1)}, true,
                  true});
    add(catalog, {"lamp_test", "Lamp Test", "Gain Guard by the Light",
                  CardKind::Skill, 0,
                  {hitting(K::Guard, 1, T::Self),
                   when(hitting(K::Guard, 2, T::Self), Condition::InDark),
                   when(hitting(K::Guard, 4, T::Self), Condition::NotDark),
                   when(hitting(K::Guard, 8, T::Self),
                        Condition::LightAtLeast, 5),
                   when(hitting(K::Guard, 16, T::Self),
                        Condition::LightAtMost, 3),
                   when(hitting(K::Guard, 32, T::Self), Condition::LightIs,
                        3)}});
    add(catalog, {"dark_lunge", "Dark Lunge",
                  "Put out the lamp, then deal 9 damage in the Dark",
                  CardKind::Attack, 0,
                  {plain(K::SetLight, 0),
                   when(hitting(K::Damage, 9, T::Chosen), Condition::InDark)}});
    add(catalog, {"dark_flurry", "Dark Flurry",
                  "In the Dark, deal 4 damage twice", CardKind::Attack, 0,
                  {when(hitting(K::Damage, 4, T::Chosen, 2),
                        Condition::InDark)}});
    add(catalog, {"dark_throw", "Dark Throw",
                  "In the Dark, deal 3 damage to a random enemy",
                  CardKind::Attack, 0,
                  {when(hitting(K::Damage, 3, T::RandomEnemy),
                        Condition::InDark)}});
    add(catalog, {"finishing_blow", "Finishing Blow",
                  "Deal 5 damage, then heal 3 health", CardKind::Attack, 0,
                  {hitting(K::Damage, 5, T::Chosen),
                   hitting(K::Heal, 3, T::Self)}});
    add(catalog, {"blood_oath", "Blood Oath",
                  "Deal 10 damage to yourself. Used up", CardKind::Skill, 0,
                  {hitting(K::Damage, 10, T::Self)}, true});
    add(catalog, {"tally", "Tally", "Whenever you play a card, gain 1 Guard",
                  CardKind::Gear, 0, {}, false, false,
                  {Trigger{Moment::CardPlayed,
                           {hitting(K::Guard, 1, T::Self)}}}});
    add(catalog, {"ember_trap", "Ember Trap",
                  "At the end of each of your turns, deal 2 damage to every "
                  "enemy",
                  CardKind::Gear, 0, {}, false, false,
                  {Trigger{Moment::TurnEnd,
                           {hitting(K::Damage, 2, T::AllEnemies)}}}});
    add(catalog, {"pitons", "Pitons",
                  "Gain 2 Guard, and at the start of each of your turns, "
                  "gain 2 Guard",
                  CardKind::Gear, 1, {hitting(K::Guard, 2, T::Self)}, false,
                  false,
                  {Trigger{Moment::TurnStart,
                           {hitting(K::Guard, 2, T::Self)}}}});
    add(catalog, {"lantern_lens", "Lantern Lens",
                  "In the Dim, intentions show in full", CardKind::Gear, 0,
                  {}, false, false, {},
                  {Perk{PerkKind::SeeIntentionsInDim, 0}}});
}

// Chapter 11's made-up enemies
void addEnemies(Catalog& catalog)
{
    using K = EffectKind;
    using T = Target;
    using M = MoveKind;
    const MoveDef none;

    EnemyDef spider;
    spider.id = "spider";
    spider.name = "Spider";
    spider.health = 8;
    spider.moves = {moveOf("bite", "Bite", M::Attack,
                           {hitting(K::Damage, 2, T::Hero),
                            giving(Status::Bleed, 3, T::Hero)}),
                    moveOf("skitter", "Skitter", M::Trick, {})};
    spider.pattern = {"bite", "skitter"};
    catalog.enemies["spider"] = spider;

    addEnemy(catalog, "shaker", "Shaker", 30,
             moveOf("rattle", "Rattle", M::Attack,
                    {hitting(K::Damage, 4, T::Hero),
                     giving(Status::Shaken, 1, T::Hero)}));
    addEnemy(catalog, "marker", "Marker", 30,
             moveOf("mark", "Mark", M::Trick,
                    {giving(Status::Exposed, 1, T::Hero)}));
    addEnemy(catalog, "rager", "Rager", 30,
             moveOf("slam", "Slam", M::Attack,
                    {hitting(K::Damage, 5, T::Hero)}),
             {Trigger{Moment::FightStart,
                      {giving(Status::Might, 3, T::Self)}}});
    addEnemy(catalog, "warden", "Warden", 30,
             moveOf("wall", "Wall", M::Guard,
                    {hitting(K::Guard, 6, T::Self)}),
             {Trigger{Moment::FightStart,
                      {giving(Status::Footing, 2, T::Self)}}});
    addEnemy(catalog, "eel", "Eel", 30,
             moveOf("lunge", "Lunge", M::Attack,
                    {when(hitting(K::Damage, 4, T::Hero), Condition::NotDark),
                     when(hitting(K::Damage, 9, T::Hero),
                          Condition::InDark)}));
    addEnemy(catalog, "burster", "Burster", 30,
             moveOf("burst", "Burst", M::Attack,
                    {hitting(K::Damage, 4, T::AllEnemies),
                     hitting(K::Damage, 4, T::Hero)}));
    addEnemy(catalog, "slime", "Slime", 30,
             moveOf("ooze", "Ooze", M::Trick,
                    {adding("muck", 1, Pile::DiscardPile)}));
    addEnemy(catalog, "leech", "Leech", 20,
             moveOf("drain", "Drain", M::Attack,
                    {hitting(K::Damage, 3, T::Hero),
                     hitting(K::Heal, 3, T::Self)}));
    addEnemy(catalog, "glowworm", "Glowworm", 12,
             moveOf("nibble", "Nibble", M::Attack,
                    {hitting(K::Damage, 1, T::Hero)}),
             {Trigger{Moment::Hurt, {plain(K::ChangeLight, 1)}}});
    addEnemy(catalog, "stoker", "Stoker", 30, none,
             {Trigger{Moment::CardPlayed,
                      {giving(Status::Might, 1, T::Self)}}});
    addEnemy(catalog, "turtle", "Turtle", 30, none,
             {Trigger{Moment::TurnStart, {hitting(K::Guard, 3, T::Self)}}});
    addEnemy(catalog, "lurker", "Lurker", 30, none,
             {Trigger{Moment::TurnEnd, {plain(K::ChangeLight, -1)}}});
    addEnemy(catalog, "wisp", "Wisp", 2, none,
             {Trigger{Moment::TurnEnd, {plain(K::ChangeLight, -1)}}});
    addEnemy(catalog, "hexer", "Hexer", 30, none,
             {Trigger{Moment::TurnEnd,
                      {giving(Status::Exposed, 1, T::Hero)}}});
    addEnemy(catalog, "mourner", "Mourner", 5, none,
             {Trigger{Moment::EnemyDied, {plain(K::ChangeLight, -1)}}});
}

// Chapter 11's made-up finds
void addFinds(Catalog& catalog)
{
    using K = EffectKind;
    using T = Target;
    addFind(catalog, "tin_of_tea", "Tin of Tea",
            "At the start of each of your turns, gain 1 Stamina",
            {Trigger{Moment::TurnStart, {plain(K::GainStamina, 1)}}});
    addFind(catalog, "echo_shell", "Echo Shell",
            "Whenever you play a card, gain 1 Light",
            {Trigger{Moment::CardPlayed, {plain(K::ChangeLight, 1)}}});
    addFind(catalog, "scar_charm", "Scar Charm",
            "Whenever you're hurt, gain 2 Guard",
            {Trigger{Moment::Hurt, {hitting(K::Guard, 2, T::Self)}}});
    addFind(catalog, "trophy_tooth", "Trophy Tooth",
            "Whenever an enemy dies, heal 2 health",
            {Trigger{Moment::EnemyDied, {hitting(K::Heal, 2, T::Self)}}});
    addFind(catalog, "up_charm", "Up Charm",
            "Whenever the Light changes, gain 1 Light",
            {Trigger{Moment::LightChanged, {plain(K::ChangeLight, 1)}}});
    addFind(catalog, "down_charm", "Down Charm",
            "Whenever the Light changes, lose 1 Light",
            {Trigger{Moment::LightChanged, {plain(K::ChangeLight, -1)}}});
    addFind(catalog, "flicker_charm", "Flicker Charm",
            "Whenever the Light changes, gain 1 Guard",
            {Trigger{Moment::LightChanged, {hitting(K::Guard, 1, T::Self)}}});
    addFind(catalog, "watch_fire", "Watch Fire",
            "At the end of each of your turns, gain 3 Guard",
            {Trigger{Moment::TurnEnd, {hitting(K::Guard, 3, T::Self)}}});
    addFind(catalog, "blasting_cap", "Blasting Cap",
            "At the start of each fight, deal 3 damage to every enemy",
            {Trigger{Moment::FightStart,
                     {hitting(K::Damage, 3, T::AllEnemies)}}});
    addFind(catalog, "hobnail_boots", "Hobnail Boots",
            "Start each fight with 2 Footing",
            {Trigger{Moment::FightStart,
                     {giving(Status::Footing, 2, T::Self)}}});
    addFind(catalog, "dark_charm", "Dark Charm",
            "In the Dark, your hits deal 1 more", {},
            {Perk{PerkKind::DarkHitsHarder, 1}});
    addFind(catalog, "waystone", "Waystone",
            "Whenever you arrive at a place, heal 3 health",
            {Trigger{Moment::PlaceEntered, {hitting(K::Heal, 3, T::Self)}}});
    addFind(catalog, "cursed_coin", "Cursed Coin",
            "After each fight, deal 5 damage to yourself",
            {Trigger{Moment::FightEnd, {hitting(K::Damage, 5, T::Self)}}});
}

}

Catalog chapter11Catalog()
{
    Catalog catalog = testCatalog();
    addDesignsAndStatuses(catalog);
    addOtherCards(catalog);
    addEnemies(catalog);
    addFinds(catalog);
    return catalog;
}
