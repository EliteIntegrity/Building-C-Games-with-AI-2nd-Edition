// The front of a fight: its choices, its events, its View and its record.
#pragma once
#include <cstdint>   // std::uint32_t and std::uint64_t, for the seed and hash
#include <string>    // std::string, for ids and describe()
#include <vector>    // std::vector, for the enemies, piles, events and choices
#include "Card.h"
#include "Catalog.h"
#include "Choice.h"
#include "Event.h"
#include "Find.h"
#include "Rng.h"
#include "Status.h"
#include "TakeBack.h"
#include "View.h"

namespace rules
{

// How many cards the hero draws at the start of each turn
constexpr int HAND_SIZE = 5;

// What the hero brings into a fight, and what it's against
struct FightSetup
{
    std::vector<std::string> enemies;   // enemy ids, from left to right

    // Card ids. Each card's number in the fight is its place here, from 0
    std::vector<std::string> deck;

    int health = 50;
    int maxHealth = 50;

    // The Light the fight starts at, from 0 to MAX_LIGHT: the lamp's level,
    // which is 6 as a run starts
    int light = 6;

    // Where the fight's random numbers come from. The same setup and the
    // same choices make the same fight, on every computer
    std::uint32_t seed = 0;

    // Whether the fight shuffles: the deck as the fight starts, and the
    // discard pile whenever it becomes the draw pile. Tests turn it off to
    // keep a deck's order. Then the deck is drawn in its order, from the
    // first, and the discard pile in the order its cards went there
    bool shuffleDeck = true;

    // The ids of the hero's finds, in the order they act. The same find may
    // be there more than once
    std::vector<std::string> finds;

    // From Chapter 16: whether choices can be taken back, which a run's
    // fights can't. Nothing else about the fight goes by it, its hash too
    bool takeBacks = true;

    // From Chapter 31: the ids of the hero's supplies, in order, each a card
    // marked Used up, which come into the hand as the fight starts, as
    // below. A run's fight has the run's pack, and a practice fight and one
    // the dev screen sets up have none
    std::vector<std::string> supplies;
};

// An enemy in a fight: one the setup named, or from Chapter 12, one called
// into it
struct Enemy
{
    std::string id;
    int health = 0;
    int maxHealth = 0;
    int guard = 0;          // lost as the enemies' turn starts
    int patternPlace = 0;   // its place in its pattern, from 0: what the
                            // pattern names there plans its next move,
                            // unless a rule does. It moves on as the enemy
                            // makes a move it planned
    StatusPoints statuses;  // a dead enemy keeps the ones it died with

    // From Chapter 12: the id of the move it has planned to make in the
    // enemies' turn, as below. Empty when it won't move: when it's dead,
    // when it arrived after the turn began, and when it had nothing to plan
    std::string planned;

    // From Chapter 12: the places in its definition's rules, from 0, of
    // those that have acted, in the order they did. Each acts only once
    std::vector<int> rulesUsed;
};

// Everything about a fight as it is now. Tests may read all of it, but the
// screen and the bot see only the View
struct FightState
{
    int health = 0;
    int maxHealth = 0;
    int guard = 0;     // the hero's Guard
    int stamina = 0;
    int light = 0;
    int turn = 0;
    bool over = false;
    bool won = false;
    StatusPoints statuses;   // the hero's

    // From left to right, the setup's first and then those called in, in
    // the order they arrived. An enemy that dies keeps its place, at 0
    // health, so the others keep theirs
    std::vector<Enemy> enemies;

    std::vector<Card> drawPile;      // the next card to be drawn first
    std::vector<Card> hand;          // in the order the cards came to it
    std::vector<Card> discardPile;   // in the order they arrived, the latest
                                     // last
    std::vector<Card> usedUpPile;    // in the order they arrived, the latest
                                     // last
    std::vector<Card> inPlay;        // the Gear in play, in the order it was
                                     // put there

    // The hero's finds, in the setup's order, each noting whether it's
    // broken
    std::vector<Find> finds;

    // The setup's seed, and the fight's two streams of random numbers, made
    // from it as the fight starts: Rng(streamSeed(seed, Stream::Shuffles))
    // for the shuffles, and Rng(streamSeed(seed, Stream::Fights)) for
    // everything else that's random, the enemies' chances among it. So
    // picking a random enemy, or an enemy's move, never changes the order
    // of the deck
    std::uint32_t seed = 0;
    Rng shuffleStream{0};
    Rng fightStream{0};

    // From Chapter 31: the numbers of the cards that came into the fight as
    // its supplies, in the setup's order, wherever those cards are now
    std::vector<int> supplies;

    // The whole fight as text, for tests. States that differ in anything
    // are described differently, which for a stream means in how many
    // numbers it has used, as Rng::used() says. The layout is the code's to
    // choose, and later chapters add to it. A fight with none of Chapter
    // 11's things in it, no finds, no statuses, and no card added, used up
    // or in play, is described just as it was before them. An enemy's plan
    // is written only while it has one, and its rules used only once one
    // has acted, so a fight that's over with every enemy dead, as the
    // golden records' fights are, is described as it was before Chapter 12.
    // From Chapter 31, a fight with no supplies is described just as it was
    // before them
    std::string describe() const;
};

// From Chapter 31, why a take-back is refused, TakeBackReason and
// TakeBackRefusal, is in TakeBack.h, which this includes

// One fight, from its start to a win or a loss. Each choice is carried out
// whole, in the steps below, and each step adds the events that say what it
// changed.
//
// The fight starts with FightStarted. The deck becomes the draw pile, in its
// order, and unless the setup's shuffleDeck is false, the draw pile is then
// shuffled with the shuffle stream, with a Shuffled event, if it holds any
// cards. From Chapter 31, each of the setup's supplies then comes into the
// hand, in order, as a new card of its id, numbered as the cards an AddCard
// effect adds are, as below, with CardAdded to the hand. So the first
// supply's number is the setup's deck size, and the first card added after
// them has the next. Then the FightStart moment comes, and then the first
// turn starts, with the Light at the setup's, or wherever the FightStart
// moment left it.
//
// Each turn starts with TurnStarted. From the second turn on, the hero's
// Guard is lost, and then the lamp burns down: the Light drops by 1, unless
// it's 0. From Chapter 27, from turn COLD_TURN on, in View.h, the cold
// takes coldLoss() of the turn, as a Damaged event at the hero, by the hero,
// with no id and one Cold part, which Guard doesn't stop and SurviveOnce
// can. Then the hero has STAMINA_PER_TURN Stamina, HAND_SIZE cards are
// drawn from the top of the draw pile, and the TurnStart moment comes. Then
// the enemies plan their moves, as below. When a card is to be drawn and
// the draw pile is empty, the discard pile becomes the draw pile, with a
// DrawPileRefilled event, and is shuffled, with a Shuffled event, unless
// shuffleDeck is false; then its cards keep the order they went there in.
// When both piles are empty, the drawing stops.
//
// From Chapter 12, each enemy plans its move as the turn starts, once the
// TurnStart moment is done, unless the fight has ended. Each enemy that's
// alive, and was in the fight as the turn's TurnStarted came, plans, from
// left to right, and its planned becomes the id of the move it plans.
// Planning makes no event:
// - First, its rules are asked, in their order. The first that hasn't
//   acted and whose condition holds now acts: it plans its move, and it
//   never acts again. A rule is asked only as its enemy plans, so it acts
//   the first time its condition holds then. HealthBelowHalf holds when
//   the enemy's health is less than half its most health, rounded down,
//   Alone when no other enemy is alive, and InDark when the Light is 0.
// - If no rule acts, the move or chance its pattern names at its pattern
//   place plans its move. An enemy with no pattern then plans nothing.
// - Where a chance is named, the move is picked from it then, with
//   fightStream.pick() and its picks' weights, in their order, and nowhere
//   else. That's the one number planning draws.
// An enemy keeps its plan until it moves, whatever changes before then, so
// the move its intention shows is the move it makes. As it makes it, the
// plan is spent: planned is empty from its EnemyMoved event on. An enemy
// that dies loses its plan.
//
// Playing a card takes it out of the hand, and the cards after it move up a
// place. The hero pays its cost, its effects are carried out in order, the
// CardPlayed moment comes, and then the card goes where a played card goes:
// Gear in play, at the end of inPlay; a used-up card on the used-up pile;
// and any other card on the discard pile. Its events are Played,
// StaminaChanged unless it costs 0, its effects' events, the CardPlayed
// moment's, and then PutInPlay, UsedUp or Discarded. A card in play or used
// up never comes back into the deck. From Chapter 31, a supply is played as
// any card is, and goes where its card goes: every supply's card is marked
// Used up, so it goes on the used-up pile.
//
// From Chapter 14, the dev screen's commands are choices too, so a fight
// they changed still replays, as Record.h says. GiveCard makes a new copy of
// the card the choice's id names, numbered just as the cards an AddCard
// effect adds are, and puts it at the end of the hand, with CardAdded.
// SetHealth sets the health of the enemy at the choice's target, or with
// NO_TARGET the hero's, to the choice's amount, with HealthSet, even when
// it's that already. Each makes that one event and nothing more: no Stamina
// is paid, no moment comes, so no trigger acts, and no find breaks. Neither
// can end the fight, since the health SetHealth sets is never 0. An enemy
// whose health is set keeps the plan it has, and plans by its new health as
// the next turn starts.
//
// Ending the turn makes TurnEnded and puts the rest of the hand on the
// discard pile, in order, but for Kept cards and from Chapter 31 the
// supplies, which stay in the hand, in their order. The Stamina left unspent
// is lost. Then the hero's statuses
// tick, and the TurnEnd moment comes. Then comes the enemies' turn. Each
// living enemy's Guard is lost, from left to right. Then each living enemy
// that has a move planned makes it, from left to right: EnemyMoved, then
// the move's effects, in order, with the enemy as Self. Then, if it has a
// pattern, its place moves on to the next, or back to the first after the
// last, whether its pattern or a rule planned the move. An enemy with no
// move planned does nothing, and its place stays. Then each living enemy's
// statuses tick, from left to right, those called in during the enemies'
// turn too, and the next turn starts.
//
// Statuses tick as their holder's turn ends: the hero's as the hero's turn
// ends, and an enemy's as the enemies' turn does. First, if its Bleed is
// above 0, its holder loses that much health, ignoring Guard, with Damaged.
// Then, if it lives, its Bleed halves, rounding down, and its Shaken, and
// then its Exposed, each drop by 1, if they're above 0. Each change is a
// StatusChanged event. One its Bleed kills keeps the statuses it died
// with. Might and Footing never drop. Bleed isn't a hit, so nothing that
// changes a hit's damage changes it.
//
// An effect is carried out only if its condition holds as it starts, and
// then once for each of its times, as Effect.h says. Damage, Guard, Heal
// and ApplyStatus land on their targets, and nothing lands on someone with
// no health left. An effect aimed at RandomEnemy picks one of the living
// enemies, counted from 0 from left to right, with
// fightStream.range(0, living - 1), even when only one is alive. It picks
// again for each of its times, and draws no number when none is alive.
// Whoever carries an effect out is its attacker, or its giver: the hero,
// for a card, a find or Gear, and the enemy, for its move or its trigger.
//
// A hit, one time of a Damage effect, deals its amount, plus the attacker's
// Might, minus SHAKEN_LESS if the attacker is Shaken, plus EXPOSED_MORE if
// the target is Exposed. In the Dark, each hit an enemy makes on the hero
// deals DARK_EXTRA_DAMAGE more, unless the hero has IgnoreDarkDamage, and
// each hit the hero makes deals the amounts of the hero's DarkHitsHarder
// perks more, whoever it lands on. It's all added up first, and then a hit
// never deals less than 0. Guard takes it first, and then health, which
// never goes below 0. In the Dark means at Light 0 as the hit lands.
//
// One time of a Guard effect gives its amount in Guard, plus the giver's
// Footing. One time of a Heal gives its amount in health, but never more
// than takes the healed to their most health. One time of an ApplyStatus
// gives the target its amount in points of its status. One time of an
// AddCard makes its amount in new cards, one at a time, each with
// CardAdded: the first card added in a fight has the setup's deck size as
// its number, and each after it one more.
//
// From Chapter 14, what a hit deals, what a Bleed takes and what a Guard
// gives come with their parts, as Part.h says, worked out here, once, so no
// screen has to work them out again. A hit's Damaged event carries the parts
// of all the hit dealt, a Bleed's the parts of all it would take, and a
// GuardGained event the parts of the Guard given, as Event.h says. Each also
// says where its number came from.
// Its by is whoever carried the effect out, its attacker or its giver. Its
// id is the id of what the effect is part of: the card, for a card being
// played; the move, for an enemy's move; the find, for a find's trigger;
// and the Gear card, for a piece of Gear's trigger. An enemy's trigger has
// no id, since no card, move or find made it. A Bleed's Damaged has its
// holder as its by, no id, and one part, its Bleed. An intention's parts are
// counted as a hit's or a Guard's are, as View.h says. From Chapter 28, a
// LightChanged event says where its change came from in the same way, with
// its by and id, and no parts, so a player can be told what changed the
// Light and why: the lamp burning down as a turn starts is the hero's, with
// no id, and it's the only LightChanged that is.
//
// From Chapter 12, one time of a Summon calls its amount in new enemies,
// one at a time, each of them the effect's enemy, while fewer than
// MOST_ENEMIES enemies are alive. Each takes the next place, at the
// right-hand end, after the dead as well as the living, with Arrived. It
// arrives as the setup's enemies start: with its definition's health,
// which is its most, no Guard and no statuses, at place 0 in its pattern,
// with no rule acted and no move planned. Those that can't come, once
// MOST_ENEMIES are alive, make no event. An enemy that arrives first plans
// as the next turn starts, so it moves in the turn after the one it
// arrived in, or in the first turn, if it arrived at the FightStart
// moment. Nothing joins the fight at its FightEnd moment, which comes once
// the fight is won.
//
// When a moment comes, the triggers that act at it act one at a time: the
// hero's finds' first, in the order of the hero's finds; then the Gear's,
// in the order it was put in play; then each living enemy's, from left to
// right, of the enemies in the fight as the moment came, so one called in
// while it's dealt with doesn't act at it. Each holder's triggers go in its
// definition's order. A find acts only if it isn't broken, and an enemy
// only if it's alive, when its turn comes. A trigger acts by carrying out
// its effects, in order, with its holder as Self. As a find's trigger acts,
// FindWoke comes just before the first of its effects whose condition
// holds, so a trigger none of whose effects can act makes no event.
//
// A moment is dealt with as it comes: its triggers act before anything else
// goes on, even the next time of the effect that made it. So a moment can
// come while triggers are acting, and its own triggers act inside theirs.
// But a trigger never acts while it's acting already: a moment that comes
// during its effects, or during anything they set off, passes it by. So
// every choice ends. The moments come:
// - FightStart: once, after the deck's shuffle, before the first turn.
// - TurnStart: as each turn starts, once its cards are drawn.
// - TurnEnd: as each turn ends, once the hero's statuses have ticked.
// - CardPlayed: once a played card's effects are done, before it goes where
//   a played card goes.
// - LightChanged: just after each LightChanged event.
// - LightFell: just after the LightChanged moment, when the Light fell, so
//   after LightChanged's triggers have acted. A rise has no LightFell.
// - Hurt: just after each Damaged event in which someone lost health and
//   lives, from a hit or a Bleed. Only the hurt one's triggers act: the
//   hero's finds' and Gear's for the hero, or the enemy's own.
// - EnemyDied: just after each Died event. The hero's finds and Gear act at
//   it, and so do the other living enemies.
// - FightEnd: once, as the fight is won, just before FightWon.
// - PlaceEntered never comes in a fight.
//
// The hero has the perks of each find that isn't broken and each piece of
// Gear in play, and perks of one kind add up their amounts. In the Dim, the
// hero with SeeIntentionsInDim sees intentions in full. When the hero's
// health would reach 0, from a hit or a Bleed, and the hero has a find with
// SurviveOnce that isn't broken, the hero's health is left at 1 instead,
// and the first such find breaks, with FindBroke, just after the Damaged
// event, before the Hurt moment.
//
// The fight is lost when the hero's health reaches 0. Then nothing more is
// carried out, not even the rest of the card, move, trigger or status that
// did it, though a card being played still goes where a played card goes,
// and FightLost is the choice's last event. The fight is won when a step is
// done and no enemy is alive: the last has died in it, and no enemy called
// in during it lives. No later step comes, not even the rest of the turn or
// the first turn. The steps are the FightStart moment; the hero's Guard
// lost and the lamp burning down; from Chapter 27, the cold; the TurnStart
// moment; playing a card; the hero's statuses ticking; the TurnEnd moment;
// an enemy's move; and an enemy's statuses ticking. Then the FightEnd
// moment comes, and FightWon is the choice's last event, or if the FightEnd
// moment beats the hero, FightLost is. Either way, the fight is then over,
// and no choice is allowed.
//
// The Light never goes below 0 or above MAX_LIGHT, and LightChanged says how
// much it changed. A change that can't happen, such as a gain at MAX_LIGHT,
// makes no event, and so no LightChanged or LightFell moment.
//
// From Chapter 16, the last choice that stands can be taken back, if it
// showed the player nothing new: a card played, or a dev screen's command,
// which never shows anything new. Taking it back puts the fight exactly as
// it was before it: its state, as describe() gives it, its events, its
// choices, and the number the next card added gets. So it has the hash it
// had then, and goes on as if the choice had never been made. A take-back
// isn't a choice and makes no event, so no record holds it. Ending the
// turn is final, so nothing before it can be taken back, and so is a won
// or lost fight. A card can't be taken back if playing it drew a card, used
// a random number or raised the Light, whatever did it, its effects or the
// triggers that acted at the moments they brought: if the choice's events
// hold a Drew, or a LightChanged above 0, or it drew a number from either
// stream, as Rng::used() counts. What happened is what counts, so a draw
// from two empty piles, a random effect whose condition didn't hold, and a
// gain at MAX_LIGHT don't stop it. Since the last goes first, nothing
// before such a card can be taken back.
class Fight
{
public:
    // Starts the fight and its first turn. The catalog must outlive the
    // fight, and the setup must be one that checkSetup() passes
    Fight(const Catalog& catalog, const FightSetup& setup);
    // A temporary catalog would be gone before the fight is, so the
    // compiler refuses one
    Fight(Catalog&& catalog, const FightSetup& setup) = delete;

    // Whether a choice is allowed now. Nothing is once the fight is over.
    // Until then, ending the turn is, and so is playing a card in the hand
    // that costs no more than the Stamina left: at a living enemy if it
    // needs a target, as needsTarget() says, and with NO_TARGET if not. From
    // Chapter 14, so are the dev screen's commands: giving a card the
    // catalog has, and setting the health of the hero, with NO_TARGET, or of
    // a living enemy, at its place, to an amount from 1 to their most health
    bool canApply(const Choice& choice) const;

    // From Chapter 26: every choice canApply() allows now but the dev
    // screen's commands, each once, in order: ending the turn, then each
    // card in the hand, with NO_TARGET, or if it needs one, at each living
    // enemy from the left. Empty once the fight is over
    std::vector<Choice> allowed() const;

    // The one door in: makes a choice. Returns false, and changes nothing,
    // if the choice isn't allowed
    bool apply(const Choice& choice);

    // From Chapter 16: whether the last choice that stands can be taken back
    // now, as above, which is whether takeBackRefusal() gives None
    bool canTakeBack() const;
    // From Chapter 16: takes back the last choice that stands, and puts the
    // fight exactly as it was before it, as above. Returns false, and
    // changes nothing, if it can't be taken back
    bool takeBack();
    // From Chapter 16: why the last choice can't be taken back now, the
    // first of these that holds: the setup allows none; the fight is over;
    // no choice made since the turn started stands; or it's a card, and
    // playing it drew a card, used a random number or raised the Light, in
    // that order, so Trim the Wick, which raises the Light and then draws,
    // drew a card. None, with no card and no text, when it can be taken back
    TakeBackRefusal takeBackRefusal() const;

    // Everything about the fight as it is now
    const FightState& state() const;
    // Everything that's happened, in order, but from Chapter 16, for what
    // the choices taken back made
    const std::vector<Event>& events() const;
    // Every choice that was allowed, in order, but from Chapter 16, for
    // those taken back: the choices that stand, which a record holds, so
    // replaying it gives the fight as it is
    const std::vector<Choice>& choices() const;

    // What the player can see now: the state, as a FightView holds it, with
    // the draw pile sorted by number, and each enemy's intention as
    // seenIntention() gives it
    FightView view() const;

    // How much the Light lets the player see now: Bright from BRIGHT_LIGHT
    // up, Dim from 1 to BRIGHT_LIGHT - 1, and Dark at 0
    Visibility visibility() const;
    // What the player can see of the move the enemy at this place has
    // planned: whether it will move at all, whatever the Light, and of the
    // move, its kind and its number in the Bright, and in the Dim if the
    // hero has SeeIntentionsInDim; only its kind in the Dim otherwise; and
    // nothing in the Dark. Nothing at all, Intention{}, for an enemy with
    // no move planned, such as one that's dead, and for a place with no
    // enemy. View.h says what its number counts
    Intention seenIntention(int enemy) const;

    // The setup's seed, which a record of the fight keeps
    std::uint32_t seed() const;

    // The FNV-1a hash, from Hash.h, of the whole fight as text: the state,
    // as describe() gives it, and every field of every event, in order, but
    // for Chapter 14's parts, by and id, which only explain the numbers the
    // other fields hold. The same setup and the same choices give the same
    // hash on every computer and in every build, so a replay proves it
    // reached the same end by matching it. As with describe(), the text's
    // layout is the code's, but a fight with none of Chapter 11's things in
    // it hashes just as it did before them, and so, once it's over with
    // every enemy dead, does a fight with none of Chapter 12's. With the
    // parts, by and id left out, every fight with none of Chapter 14's dev
    // commands hashes just as it did before Chapter 14, so the golden
    // records keep their hashes. From Chapter 31, a fight with no supplies
    // hashes just as it did before them, after every choice
    std::uint64_t hash() const;

private:
    // Yours to add to: your implementation may add private members, but
    // the public part above is the contract, and doesn't change
    const Catalog* catalog_ = nullptr;
    FightState state_;
    std::vector<Event> events_;
    std::vector<Choice> choices_;
    bool shuffles_ = true;   // the setup's shuffleDeck, which every refill
                             // of the draw pile goes by
    int nextNumber_ = 0;     // the number the next card added gets: the
                             // setup's deck size, and one more for each
    bool takeBacks_ = true;  // the setup's takeBacks, which a run's aren't

    // From Chapter 16: the fight just before a choice, for takeBack()
    struct Before
    {
        FightState state;
        std::vector<Event>::size_type events = 0;   // its events_.size()
        int nextNumber = 0;                         // its nextNumber_
    };
    std::vector<Before> before_;   // one for each choice made since the
                                   // turn started that stands, in order
};

// Empty if the setup only names enemies, cards and finds the catalog has,
// names at least one enemy and no more than MOST_ENEMIES, and starts the
// Light from 0 to MAX_LIGHT, and from Chapter 31, if each of its supplies
// is a card the catalog has that's marked Used up, so a fight never has a
// supply that isn't. Otherwise, what's wrong
std::string checkSetup(const Catalog& catalog, const FightSetup& setup);
}
