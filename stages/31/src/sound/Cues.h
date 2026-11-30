// The cues, from Chapter 20: every sound the game plays, each named as
// its file is.
#pragma once
#include <array>         // std::array, for the table of cues
#include <cstddef>       // std::size_t, for a cue's place in the table
#include <string_view>   // std::string_view, for names and files

// From Chapter 20: every sound the game plays, its cues, each named as its
// file is. The Sound Engineer named each cue as a folder and a name, as in
// ui.click, and delivered it as that folder's file of that name, the first
// of its kind, as in assets/sounds/ui/click_01.wav. Here each cue is the
// folder and the name together, as in Cue::UiClick, and CUES gives each
// one's name and file, so a cue and its file can't drift apart.
//
// The sound part knows nothing about cards or fights, so nothing here does
// either: what plays each cue is said beside it, in the words of the
// fight's and the run's events, in src/rules/Event.h, since the screens
// play them, as they show what each event did. Unless it says otherwise, a
// cue that an event plays is played by the screen that shows the event, as
// that event's beat starts, once for each event. An event that no cue
// names plays nothing. The screens' own cues, ui.*, are played as the
// player does what each says. The loops, lamp.hiss and the ambiences, are
// played by the mood, as Mood.h says, and never by a screen.

namespace sound
{

// The game's sounds, each named as its file is, as CUES gives it, in the
// order of the Sound Engineer's folders
enum class Cue
{
    // The screens' own, for what the player does, on any screen
    UiClick,          // a button pressed and let go over it, on any screen
    UiPickUp,         // a card picked up from the hand, the first of the
                      // card table's two steps to play one
    UiPutBack,        // a card picked up put back in the hand, unplayed
    UiPage,           // the fight's log, the expedition log or the dev
                      // screen opened, or turned to another page

    // A fight's cards
    CardsDraw,        // Drew
    CardsShuffle,     // Shuffled. A DrawPileRefilled plays nothing, since
                      // the shuffle after it carries it
    CardsPlayAttack,  // Played, for an Attack card
    CardsPlaySkill,   // Played, for a Skill card. A Gear card's Played
                      // plays nothing, since its PutInPlay carries it
    CardsGear,        // PutInPlay
    CardsDiscard,     // Discarded
    CardsUsedUp,      // UsedUp
    CardsAdded,       // CardAdded

    // A fight's blows, Guard and turns
    CombatHit,        // Damaged, for an enemy, by a hit that cost it health,
                      // whose parts come to less than HEAVY_HIT
    CombatHitHeavy,   // the same, for a hit whose parts come to HEAVY_HIT
                      // or more
    CombatHitBlocked, // Damaged, for an enemy, by a hit that cost it no
                      // health: its Guard stopped all of it, or there was
                      // nothing to stop
    CombatHurt,       // Damaged, for the hero, by a hit that cost health
    CombatBlocked,    // Damaged, for the hero, by a hit that cost no health,
                      // the hero's Guard holding
    CombatGuard,      // GuardGained, for the hero
    CombatGuardLost,  // GuardLost, for the hero. An enemy's plays nothing
    CombatHeal,       // Healed, for anyone
    CombatTurn,       // TurnStarted
    CombatEnemiesTurn, // TurnEnded, as the enemies are about to act
    CombatWon,        // FightWon
    CombatLost,       // FightLost

    // Statuses, as they're gained: a StatusChanged with an amount above 0,
    // for anyone. One that falls plays nothing
    StatusMight,      // StatusChanged, Might
    StatusFooting,    // StatusChanged, Footing
    StatusBleed,      // StatusChanged, Bleed
    StatusBleedTick,  // Damaged by a Bleed, for anyone, in place of a hit's
                      // cue: one whose parts have no Base part, as
                      // src/rules/Part.h says a Bleed's haven't
    StatusShaken,     // StatusChanged, Shaken
    StatusExposed,    // StatusChanged, Exposed

    // Enemies: EnemyMoved plays the cue of its move's kind, from the
    // catalog, and the Guard the move gives, a GuardGained for an enemy,
    // plays nothing more
    EnemiesAttack,    // EnemyMoved, for an Attack move
    EnemiesGuard,     // EnemyMoved, for a Guard move
    EnemiesTrick,     // EnemyMoved, for a Trick move
    EnemiesArrive,    // Arrived
    EnemiesDie,       // Died

    // Finds
    FindsWake,        // FindWoke
    FindsBreak,       // FindBroke

    // The lamp, in a fight
    LampUp,           // LightChanged, with an amount above 0
    LampDown,         // LightChanged, with an amount below 0, to a Light
                      // above 0
    LampOut,          // LightChanged, to a Light of 0, in place of LampDown.
                      // The mood stops the hiss as it starts
    LampFlicker,      // the Sound itself, now and then, while the mood says
                      // the lamp flickers, as Mood.h says
    LampHiss,         // a loop: the mood, under everything, while the lamp
                      // is lit

    // The run, outside a fight, played by the run's screens
    RunStep,          // Moved, as the hero goes down to a place
    RunCoinsIn,       // SilverChanged, with an amount above 0
    RunCoinsOut,      // SilverChanged, with an amount below 0
    RunCardGained,    // CardGained, and from Chapter 31 CardPacked
    RunCardRemoved,   // CardLeftBehind
    RunMend,          // CardMended
    RunFind,          // FindGained
    RunTrim,          // LampChanged, with an amount above 0. One below 0
                      // plays LampDown
    RunRest,          // HealthChanged, with an amount above 0
    RunHurt,          // HealthChanged, with an amount below 0
    RunWon,           // RunWon
    RunLost,          // RunLost

    // Loops: the mood, under everything, in each zone, as Mood.h says
    AmbienceUpper,    // the dry upper caves
    AmbienceMiddle,   // the flooded middle
    AmbienceDeep,     // the deep, and the boss's fight below it
};

// How many cues there are
constexpr int CUE_COUNT = 57;

// The least that a hit on an enemy comes to, all its parts together, as
// src/rules/Event.h says, for it to play CombatHitHeavy rather than
// CombatHit, as the Heavy Hammer's 11 does and a Pick Swing's 5 doesn't
constexpr int HEAVY_HIT = 10;

// A cue's name and file: the cue; its name, as the Sound Engineer named it,
// its folder and its name with a point between; its file, as a path from
// the game's assets folder, assets/ in this folder; and whether it loops,
// as only the mood's cues do. A loop is Ogg Vorbis, and the rest are WAV
struct CueFile
{
    Cue cue = Cue::UiClick;
    std::string_view name;
    std::string_view file;
    bool loops = false;
};

// Every cue's name and file, in the order of Cue, so CUES[n] is the cue
// whose value is n
inline constexpr std::array<CueFile, CUE_COUNT> CUES = {{
    {Cue::UiClick, "ui.click", "sounds/ui/click_01.wav"},
    {Cue::UiPickUp, "ui.pick_up", "sounds/ui/pick_up_01.wav"},
    {Cue::UiPutBack, "ui.put_back", "sounds/ui/put_back_01.wav"},
    {Cue::UiPage, "ui.page", "sounds/ui/page_01.wav"},
    {Cue::CardsDraw, "cards.draw", "sounds/cards/draw_01.wav"},
    {Cue::CardsShuffle, "cards.shuffle", "sounds/cards/shuffle_01.wav"},
    {Cue::CardsPlayAttack, "cards.play_attack",
     "sounds/cards/play_attack_01.wav"},
    {Cue::CardsPlaySkill, "cards.play_skill",
     "sounds/cards/play_skill_01.wav"},
    {Cue::CardsGear, "cards.gear", "sounds/cards/gear_01.wav"},
    {Cue::CardsDiscard, "cards.discard", "sounds/cards/discard_01.wav"},
    {Cue::CardsUsedUp, "cards.used_up", "sounds/cards/used_up_01.wav"},
    {Cue::CardsAdded, "cards.added", "sounds/cards/added_01.wav"},
    {Cue::CombatHit, "combat.hit", "sounds/combat/hit_01.wav"},
    {Cue::CombatHitHeavy, "combat.hit_heavy",
     "sounds/combat/hit_heavy_01.wav"},
    {Cue::CombatHitBlocked, "combat.hit_blocked",
     "sounds/combat/hit_blocked_01.wav"},
    {Cue::CombatHurt, "combat.hurt", "sounds/combat/hurt_01.wav"},
    {Cue::CombatBlocked, "combat.blocked", "sounds/combat/blocked_01.wav"},
    {Cue::CombatGuard, "combat.guard", "sounds/combat/guard_01.wav"},
    {Cue::CombatGuardLost, "combat.guard_lost",
     "sounds/combat/guard_lost_01.wav"},
    {Cue::CombatHeal, "combat.heal", "sounds/combat/heal_01.wav"},
    {Cue::CombatTurn, "combat.turn", "sounds/combat/turn_01.wav"},
    {Cue::CombatEnemiesTurn, "combat.enemies_turn",
     "sounds/combat/enemies_turn_01.wav"},
    {Cue::CombatWon, "combat.won", "sounds/combat/won_01.wav"},
    {Cue::CombatLost, "combat.lost", "sounds/combat/lost_01.wav"},
    {Cue::StatusMight, "status.might", "sounds/status/might_01.wav"},
    {Cue::StatusFooting, "status.footing", "sounds/status/footing_01.wav"},
    {Cue::StatusBleed, "status.bleed", "sounds/status/bleed_01.wav"},
    {Cue::StatusBleedTick, "status.bleed_tick",
     "sounds/status/bleed_tick_01.wav"},
    {Cue::StatusShaken, "status.shaken", "sounds/status/shaken_01.wav"},
    {Cue::StatusExposed, "status.exposed", "sounds/status/exposed_01.wav"},
    {Cue::EnemiesAttack, "enemies.attack", "sounds/enemies/attack_01.wav"},
    {Cue::EnemiesGuard, "enemies.guard", "sounds/enemies/guard_01.wav"},
    {Cue::EnemiesTrick, "enemies.trick", "sounds/enemies/trick_01.wav"},
    {Cue::EnemiesArrive, "enemies.arrive", "sounds/enemies/arrive_01.wav"},
    {Cue::EnemiesDie, "enemies.die", "sounds/enemies/die_01.wav"},
    {Cue::FindsWake, "finds.wake", "sounds/finds/wake_01.wav"},
    {Cue::FindsBreak, "finds.break", "sounds/finds/break_01.wav"},
    {Cue::LampUp, "lamp.up", "sounds/lamp/up_01.wav"},
    {Cue::LampDown, "lamp.down", "sounds/lamp/down_01.wav"},
    {Cue::LampOut, "lamp.out", "sounds/lamp/out_01.wav"},
    {Cue::LampFlicker, "lamp.flicker", "sounds/lamp/flicker_01.wav"},
    {Cue::LampHiss, "lamp.hiss", "sounds/lamp/hiss_01.ogg", true},
    {Cue::RunStep, "run.step", "sounds/run/step_01.wav"},
    {Cue::RunCoinsIn, "run.coins_in", "sounds/run/coins_in_01.wav"},
    {Cue::RunCoinsOut, "run.coins_out", "sounds/run/coins_out_01.wav"},
    {Cue::RunCardGained, "run.card_gained",
     "sounds/run/card_gained_01.wav"},
    {Cue::RunCardRemoved, "run.card_removed",
     "sounds/run/card_removed_01.wav"},
    {Cue::RunMend, "run.mend", "sounds/run/mend_01.wav"},
    {Cue::RunFind, "run.find", "sounds/run/find_01.wav"},
    {Cue::RunTrim, "run.trim", "sounds/run/trim_01.wav"},
    {Cue::RunRest, "run.rest", "sounds/run/rest_01.wav"},
    {Cue::RunHurt, "run.hurt", "sounds/run/hurt_01.wav"},
    {Cue::RunWon, "run.won", "sounds/run/won_01.wav"},
    {Cue::RunLost, "run.lost", "sounds/run/lost_01.wav"},
    {Cue::AmbienceUpper, "ambience.upper", "sounds/ambience/upper_01.ogg",
     true},
    {Cue::AmbienceMiddle, "ambience.middle",
     "sounds/ambience/middle_01.ogg", true},
    {Cue::AmbienceDeep, "ambience.deep", "sounds/ambience/deep_01.ogg",
     true},
}};

// The cue's name and file, from CUES
constexpr const CueFile& cueFile(Cue cue)
{
    return CUES[static_cast<std::size_t>(cue)];
}

// The cue's name, as the Sound Engineer named it, such as "ui.click"
constexpr std::string_view cueName(Cue cue)
{
    return cueFile(cue).name;
}

// The cue's file, as a path from the game's assets folder, such as
// "sounds/ui/click_01.wav"
constexpr std::string_view cuePath(Cue cue)
{
    return cueFile(cue).file;
}

// Whether the cue is a loop, which the mood plays, and never a screen
constexpr bool loops(Cue cue)
{
    return cueFile(cue).loops;
}

}
