// The bot, from Chapter 26: a player in code, which picks one of the legal
// Choices from what a player sees, by the rules of thumb in docs/BOT.md.
#pragma once
#include <string>    // std::string, for the ids of the cards it leans on
#include <vector>    // std::vector, for the legal Choices and the leanings
#include "rules/Catalog.h"
#include "rules/Choice.h"
#include "rules/RunView.h"
#include "rules/View.h"

namespace bot
{

// From Chapter 26: the bot plays as a careful beginner would, by a few
// plain rules of thumb, which docs/BOT.md gives, each by its name, in the
// order it weighs them, from Chapter 28 as that chapter changed three of
// them. It sees only what a player sees: a fight's View, a run's View
// and the catalog, never the state behind them, as the include check
// makes sure. It keeps nothing between Choices, and uses no clock and
// no chance of its own, so the same View and the same list always give the
// same Choice, and a run it plays is a record like any other, which
// replays. The runner plays whole runs with it, in batches, as docs/BOT.md
// says.

// The most turns a batch lets a fight go on for: a fight still going as
// its turn MOST_TURNS + 1 starts is stopped, and the run named, as
// docs/BOT.md says
constexpr int MOST_TURNS = 100;

// The most choices a batch lets one turn of a fight take: a turn still
// going after this many is stopped as a fight that never ends is, since a
// fight whose turn never ends never reaches MOST_TURNS
constexpr int MOST_TURN_CHOICES = 1000;

// The bot's rules of thumb, each by its name in docs/BOT.md, in the order
// it weighs them: the first that picks a Choice decides. The first five are
// a fight's, the rest a run's
enum class Rule
{
    Finish,   // play an attack that kills an enemy now
    Block,    // when what's coming would hurt, play the most Guard
    Ready,    // put Gear in play, or gain Might or Footing; from Chapter 28,
              // or play for the Light, for the Dark or for a draw
    Hit,      // play what harms the enemy nearest death the most
    Light,    // below MAX_LIGHT, play a card that raises the Light
    Lean,     // take a card it leans towards, wherever it's offered, or
              // Gear that acts as each turn starts, from Chapter 28
    Path,     // go where suits the health it has
    Suit,     // buy a find, or take the card that suits the deck
    Camp,     // rest when hurt, else mend a card, from Chapter 28 one
              // that isn't a starting card, else trim the lamp
    Option,   // take a discovery's first option, sparing health when hurt
};

// Every rule, in the order the bot weighs them, as Rule lists them
inline constexpr Rule RULES[] = {Rule::Finish, Rule::Block, Rule::Ready,
                                 Rule::Hit,    Rule::Light, Rule::Lean,
                                 Rule::Path,   Rule::Suit,  Rule::Camp,
                                 Rule::Option};

// The cards the bot leans towards or away from, by id, for Chapter 27's
// balance batches: what it takes whenever it's offered, and what it never
// takes, as docs/BOT.md says. A card in both is never taken. Leanings{},
// leaning on nothing, is the bot as its rules make it
struct Leanings
{
    std::vector<std::string> take;    // taken whenever offered
    std::vector<std::string> never;   // never taken

    bool operator==(const Leanings&) const = default;
};

// The Choice the bot makes in a fight, by its fight's rules, from the
// fight's View and the catalog: one of the legal Choices, which the caller
// gives it, as Fight's allowed() lists them. The list must not be empty,
// and the fight mustn't be over. Where no rule picks one, it's the first
// in the list
rules::Choice chooseInFight(const rules::FightView& view,
                            const std::vector<rules::Choice>& legal,
                            const rules::Catalog& catalog);

// The Choice the bot makes in a run, outside its fights, by its run's
// rules and its leanings, from the run's View and the catalog: one of the
// legal Choices, which the caller gives it, as Run's allowed() lists them.
// The list must not be empty, and the run mustn't be over. Where no rule
// picks one, it's the first in the list that takes no card it never takes,
// or the first, if every one does. In the Fight phase, the caller asks
// chooseInFight() with the fight's View; asked here, no rule picks
rules::Choice chooseInRun(const rules::RunView& view,
                          const std::vector<rules::Choice>& legal,
                          const rules::Catalog& catalog,
                          const Leanings& leanings = {});

// A rule's name, as docs/BOT.md gives it, in lower case, such as "finish"
const char* ruleName(Rule rule);

}
