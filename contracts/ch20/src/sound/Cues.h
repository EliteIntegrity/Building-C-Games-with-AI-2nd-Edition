#pragma once
#include <array>         // std::array, for every cue at once
#include <string_view>   // std::string_view, for the cues' names

// The cues the screens play, by name. Each is "group.name", and its files
// are sounds/<group>/<name>_01.wav, and so on, as Sound.h says. The order
// sent to the Sound Engineer lists the same names, with what each sound is
namespace sound::cue
{

// The screens' own: a button pressed, a card picked up from the hand or
// put back, and a pile, the log or the deck opened
constexpr std::string_view UI_CLICK = "ui.click";
constexpr std::string_view UI_PICK_UP = "ui.pick_up";
constexpr std::string_view UI_PUT_BACK = "ui.put_back";
constexpr std::string_view UI_PAGE = "ui.page";

// Cards in a fight: drawn, shuffled into the draw pile, played as an
// attack or a skill, put into play as Gear, discarded as the turn ends,
// used up, and added by an effect
constexpr std::string_view CARDS_DRAW = "cards.draw";
constexpr std::string_view CARDS_SHUFFLE = "cards.shuffle";
constexpr std::string_view CARDS_PLAY_ATTACK = "cards.play_attack";
constexpr std::string_view CARDS_PLAY_SKILL = "cards.play_skill";
constexpr std::string_view CARDS_GEAR = "cards.gear";
constexpr std::string_view CARDS_DISCARD = "cards.discard";
constexpr std::string_view CARDS_USED_UP = "cards.used_up";
constexpr std::string_view CARDS_ADDED = "cards.added";

// A fight's blows and turns. The caver's hit lands on an enemy, heavier
// at HEAVY_HIT or more, unless the enemy's Guard stops it whole. An
// enemy's hit lands on the caver, unless the caver's Guard stops it whole.
// The caver's Guard is gained and lost, health is gained by anyone, and
// each side's turn begins. Last, the fight is won or lost
constexpr std::string_view COMBAT_HIT = "combat.hit";
constexpr std::string_view COMBAT_HIT_HEAVY = "combat.hit_heavy";
constexpr std::string_view COMBAT_HIT_BLOCKED = "combat.hit_blocked";
constexpr std::string_view COMBAT_HURT = "combat.hurt";
constexpr std::string_view COMBAT_BLOCKED = "combat.blocked";
constexpr std::string_view COMBAT_GUARD = "combat.guard";
constexpr std::string_view COMBAT_GUARD_LOST = "combat.guard_lost";
constexpr std::string_view COMBAT_HEAL = "combat.heal";
constexpr std::string_view COMBAT_TURN = "combat.turn";
constexpr std::string_view COMBAT_ENEMIES_TURN = "combat.enemies_turn";
constexpr std::string_view COMBAT_WON = "combat.won";
constexpr std::string_view COMBAT_LOST = "combat.lost";

// A status rising on anyone, and Bleed taking health as a turn ends
constexpr std::string_view STATUS_MIGHT = "status.might";
constexpr std::string_view STATUS_FOOTING = "status.footing";
constexpr std::string_view STATUS_BLEED = "status.bleed";
constexpr std::string_view STATUS_BLEED_TICK = "status.bleed_tick";
constexpr std::string_view STATUS_SHAKEN = "status.shaken";
constexpr std::string_view STATUS_EXPOSED = "status.exposed";

// An enemy starting an attack, a guard or a trick, arriving, and dying
constexpr std::string_view ENEMIES_ATTACK = "enemies.attack";
constexpr std::string_view ENEMIES_GUARD = "enemies.guard";
constexpr std::string_view ENEMIES_TRICK = "enemies.trick";
constexpr std::string_view ENEMIES_ARRIVE = "enemies.arrive";
constexpr std::string_view ENEMIES_DIE = "enemies.die";

// The lamp: the Light rising, falling, going out, a flicker in the Dim,
// and its hiss, which loops while it's lit
constexpr std::string_view LAMP_UP = "lamp.up";
constexpr std::string_view LAMP_DOWN = "lamp.down";
constexpr std::string_view LAMP_OUT = "lamp.out";
constexpr std::string_view LAMP_FLICKER = "lamp.flicker";
constexpr std::string_view LAMP_HISS = "lamp.hiss";

// A find acting, and a find breaking
constexpr std::string_view FINDS_WAKE = "finds.wake";
constexpr std::string_view FINDS_BREAK = "finds.break";

// The run, outside fights: taking a passage, silver gained and paid, a
// card joining the deck or left behind, a card mended, a find taken, the
// lamp trimmed, a rest, health lost at a place, and the run won or lost
constexpr std::string_view RUN_STEP = "run.step";
constexpr std::string_view RUN_COINS_IN = "run.coins_in";
constexpr std::string_view RUN_COINS_OUT = "run.coins_out";
constexpr std::string_view RUN_CARD_GAINED = "run.card_gained";
constexpr std::string_view RUN_CARD_REMOVED = "run.card_removed";
constexpr std::string_view RUN_MEND = "run.mend";
constexpr std::string_view RUN_FIND = "run.find";
constexpr std::string_view RUN_TRIM = "run.trim";
constexpr std::string_view RUN_REST = "run.rest";
constexpr std::string_view RUN_HURT = "run.hurt";
constexpr std::string_view RUN_WON = "run.won";
constexpr std::string_view RUN_LOST = "run.lost";

// The ambience under each zone's music, which loops
constexpr std::string_view AMBIENCE_UPPER = "ambience.upper";
constexpr std::string_view AMBIENCE_MIDDLE = "ambience.middle";
constexpr std::string_view AMBIENCE_DEEP = "ambience.deep";

// The damage at which the caver's hit sounds heavy
constexpr int HEAVY_HIT = 10;

// Every cue, for the checks
constexpr std::array ALL{
    UI_CLICK, UI_PICK_UP, UI_PUT_BACK, UI_PAGE,
    CARDS_DRAW, CARDS_SHUFFLE, CARDS_PLAY_ATTACK, CARDS_PLAY_SKILL,
    CARDS_GEAR, CARDS_DISCARD, CARDS_USED_UP, CARDS_ADDED,
    COMBAT_HIT, COMBAT_HIT_HEAVY, COMBAT_HIT_BLOCKED, COMBAT_HURT,
    COMBAT_BLOCKED, COMBAT_GUARD, COMBAT_GUARD_LOST, COMBAT_HEAL, COMBAT_TURN,
    COMBAT_ENEMIES_TURN, COMBAT_WON, COMBAT_LOST,
    STATUS_MIGHT, STATUS_FOOTING, STATUS_BLEED, STATUS_BLEED_TICK,
    STATUS_SHAKEN, STATUS_EXPOSED,
    ENEMIES_ATTACK, ENEMIES_GUARD, ENEMIES_TRICK, ENEMIES_ARRIVE,
    ENEMIES_DIE,
    LAMP_UP, LAMP_DOWN, LAMP_OUT, LAMP_FLICKER, LAMP_HISS,
    FINDS_WAKE, FINDS_BREAK,
    RUN_STEP, RUN_COINS_IN, RUN_COINS_OUT, RUN_CARD_GAINED,
    RUN_CARD_REMOVED, RUN_MEND, RUN_FIND, RUN_TRIM, RUN_REST, RUN_HURT,
    RUN_WON, RUN_LOST,
    AMBIENCE_UPPER, AMBIENCE_MIDDLE, AMBIENCE_DEEP,
};

}
