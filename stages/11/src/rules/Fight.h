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
#include "View.h"

namespace rules
{

// The Stamina the hero has at the start of each turn
constexpr int STAMINA_PER_TURN = 3;

// How many cards the hero draws at the start of each turn
constexpr int HAND_SIZE = 5;

// How much more damage each hit an enemy makes on the hero deals in the
// Dark: the design's fixed number
constexpr int DARK_EXTRA_DAMAGE = 2;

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
};

// An enemy in a fight
struct Enemy
{
    std::string id;
    int health = 0;
    int maxHealth = 0;
    int guard = 0;          // lost as the enemies' turn starts
    int patternPlace = 0;   // its place in its pattern, from 0: its next
                            // move is the one named there
    StatusPoints statuses;  // a dead enemy keeps the ones it died with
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

    // From left to right. An enemy that dies keeps its place, at 0 health,
    // so the others keep theirs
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
    // everything else that's random. So picking a random enemy never
    // changes the order of the deck
    std::uint32_t seed = 0;
    Rng shuffleStream{0};
    Rng fightStream{0};

    // The whole fight as text, for tests. States that differ in anything
    // are described differently, which for a stream means in how many
    // numbers it has used, as Rng::used() says. The layout is the code's to
    // choose, and later chapters add to it. A fight with none of Chapter
    // 11's things in it, no finds, no statuses, and no card added, used up
    // or in play, is described just as it was before them
    std::string describe() const;
};

// One fight, from its start to a win or a loss. Each choice is carried out
// whole, in the steps below, and each step adds the events that say what it
// changed.
//
// The fight starts with FightStarted. The deck becomes the draw pile, in its
// order, and unless the setup's shuffleDeck is false, the draw pile is then
// shuffled with the shuffle stream, with a Shuffled event, if it holds any
// cards. Then the FightStart moment comes, and then the first turn starts,
// with the Light at the setup's, or wherever the FightStart moment left it.
//
// Each turn starts with TurnStarted. From the second turn on, the hero's
// Guard is lost, and then the lamp burns down: the Light drops by 1, unless
// it's 0. Then the hero has STAMINA_PER_TURN Stamina, HAND_SIZE cards are
// drawn from the top of the draw pile, and the TurnStart moment comes. When
// a card is to be drawn and the draw pile is empty, the discard pile becomes
// the draw pile, with a DrawPileRefilled event, and is shuffled, with a
// Shuffled event, unless shuffleDeck is false; then its cards keep the
// order they went there in. When both piles are empty, the drawing stops.
//
// Playing a card takes it out of the hand, and the cards after it move up a
// place. The hero pays its cost, its effects are carried out in order, the
// CardPlayed moment comes, and then the card goes where a played card goes:
// Gear in play, at the end of inPlay; a used-up card on the used-up pile;
// and any other card on the discard pile. Its events are Played,
// StaminaChanged unless it costs 0, its effects' events, the CardPlayed
// moment's, and then PutInPlay, UsedUp or Discarded. A card in play or used
// up never comes back into the deck.
//
// Ending the turn makes TurnEnded and puts the rest of the hand on the
// discard pile, in order, but for Kept cards, which stay in the hand, in
// their order. The Stamina left unspent is lost. Then the hero's statuses
// tick, and the TurnEnd moment comes. Then comes the enemies' turn. Each
// living enemy's Guard is lost, from left to right. Then each living enemy,
// from left to right, makes the move named at its place in its pattern:
// EnemyMoved, then the move's effects, in order, with the enemy as Self.
// Then its place moves on to the next, or back to the first after the last.
// An enemy with no pattern does nothing. Then each living enemy's statuses
// tick, from left to right, and the next turn starts.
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
// When a moment comes, the triggers that act at it act one at a time: the
// hero's finds' first, in the order of the hero's finds; then the Gear's,
// in the order it was put in play; then each living enemy's, from left to
// right. Each holder's triggers go in its definition's order. A find acts
// only if it isn't broken, and an enemy only if it's alive, when its turn
// comes. A trigger acts by carrying out its effects, in order, with its
// holder as Self. As a find's trigger acts, FindWoke comes just before the
// first of its effects whose condition holds, so a trigger none of whose
// effects can act makes no event.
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
// and FightLost is the choice's last event. The fight is won when the last
// enemy has died and the step it died in is done, and no later step comes,
// not even the rest of the turn or the first turn. The steps are the
// FightStart moment; the hero's Guard lost and the lamp burning down; the
// TurnStart moment; playing a card; the hero's statuses ticking; the TurnEnd
// moment; an enemy's move; and an enemy's statuses ticking. Then the
// FightEnd moment comes, and FightWon is the choice's last event, or if the
// FightEnd moment beats the hero, FightLost is. Either way, the fight is
// then over, and no choice is allowed.
//
// The Light never goes below 0 or above MAX_LIGHT, and LightChanged says how
// much it changed. A change that can't happen, such as a gain at MAX_LIGHT,
// makes no event, and so no LightChanged or LightFell moment.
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
    // needs a target, as needsTarget() says, and with NO_TARGET if not
    bool canApply(const Choice& choice) const;

    // The one door in: makes a choice. Returns false, and changes nothing,
    // if the choice isn't allowed
    bool apply(const Choice& choice);

    // Everything about the fight as it is now
    const FightState& state() const;

    // Everything that's happened, in order
    const std::vector<Event>& events() const;

    // Every choice that was allowed, in order
    const std::vector<Choice>& choices() const;

    // What the player can see now: the state, as a FightView holds it, with
    // the draw pile sorted by number, and each enemy's intention as
    // seenIntention() gives it
    FightView view() const;

    // How much the Light lets the player see now: Bright from BRIGHT_LIGHT
    // up, Dim from 1 to BRIGHT_LIGHT - 1, and Dark at 0
    Visibility visibility() const;

    // What the player can see of the next move of the enemy at this place:
    // its kind and its number in the Bright, and in the Dim if the hero has
    // SeeIntentionsInDim; only its kind in the Dim otherwise; and nothing in
    // the Dark. Nothing, too, for an enemy that's dead or has no pattern,
    // and for a place with no enemy. View.h says what its number counts
    Intention seenIntention(int enemy) const;

    // The setup's seed, which a record of the fight keeps
    std::uint32_t seed() const;

    // The FNV-1a hash, from Hash.h, of the whole fight as text: the state,
    // as describe() gives it, and every field of every event, in order. The
    // same setup and the same choices give the same hash on every computer
    // and in every build, so a replay proves it reached the same end by
    // matching it. As with describe(), the text's layout is the code's, but
    // a fight with none of Chapter 11's things in it hashes just as it did
    // before them, so the golden record keeps its hash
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
};

// Empty if the setup only names enemies, cards and finds the catalog has,
// has at least one enemy, and starts the Light from 0 to MAX_LIGHT.
// Otherwise, what's wrong
std::string checkSetup(const Catalog& catalog, const FightSetup& setup);

}
