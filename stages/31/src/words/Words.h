// The words a player is told, from Chapter 28: what the screens and the
// runner's show both say of a fight, a run and the cards, made from the
// Views and the catalog alone, as docs/WORDS.md says.
#pragma once
#include <string>    // std::string, for the words
#include "rules/Card.h"
#include "rules/Catalog.h"
#include "rules/Event.h"
#include "rules/Find.h"
#include "rules/RunView.h"
#include "rules/Status.h"
#include "rules/View.h"
#include "Journal.h"

namespace words
{

// From Chapter 28, the words part holds the words a player reads that the
// screens and the runner's show both say, so they're written once: until
// then the show copied them from the screens. Each is made from a View,
// an event and the catalog alone, never a front, and its words are the
// card table's, the run's screens' and the show's alike, as docs/WORDS.md
// says. The screens draw them, and the show prints them

// What the player calls the enemy at this place in a fight, alone, as its
// box names it: its name, or with another of the same name, "left" or
// "right" before it, or its number after it among three or more, as in
// "left Drip Bat"
std::string enemyName(const rules::FightView& view, int place,
                      const rules::Catalog& catalog);

// The enemy at this place as a sentence names it, such as "the left Drip
// Bat", with a capital at a sentence's start, and never "the" twice
std::string theEnemy(const rules::FightView& view, int place,
                     const rules::Catalog& catalog,
                     bool startsSentence = false);

// What the enemy at this place will do, as far as the lamp shows it, as
// its intention's tip says, such as "The Pale Crawler's Bite will hit you
// for 6. Your Guard takes it first." From Chapter 28, where the lamp shows
// the move in full and the Field Journal has seen it, as hasSeen() says,
// the words end with a space and the move's words, moveWords()
std::string intentionWords(const rules::FightView& view, int place,
                           const rules::Catalog& catalog,
                           const Journal& journal);

// From Chapter 28: what a move does, made from its effects in the catalog,
// one sentence each, with every number the effects hold, such as "It deals
// 4 damage to you, and lowers the Light by 1." for the Wick Moth's Bite.
// The Field Journal shows them for each move it has seen, and the move's
// tip ends with them once it has
std::string moveWords(const rules::MoveDef& move);

// What a status does to its holder, you or an enemy, as its tip says, such
// as "Might 2: each hit you make deals 2 more damage, for the whole fight."
std::string statusWords(rules::Status status, int points, bool hero);

// A find, as its tip says: its name, what's printed on it, and whether it
// has broken
std::string findWords(const rules::Find& find, const rules::Catalog& catalog);

// A piece of Gear in play, as its tip says
std::string gearWords(const rules::Card& card, const rules::Catalog& catalog);

// The Light, and what it lets you see, as the lamp's tip says. From Chapter
// 28, its second sentence is bandWords(), where the bands begin
std::string lightWords(const rules::FightView& view);

// From Chapter 28: where each of the lamp's three bands begins, as the
// design's table gives them, exactly "The Bright is Light 4 to 10, the Dim
// 1 to 3, and the Dark 0."
std::string bandWords();

// From Chapter 28: a band as the card table labels it beside the Light:
// "Bright 4-10", "Dim 1-3" or "Dark 0"
std::string bandLabel(rules::Visibility band);

// From Chapter 28: what changed the Light, and why, for a LightChanged
// event, from its by and id, as docs/WORDS.md says: "The lamp burns down
// by 1, as your turn starts." when it's the lamp, or else what changed it,
// "raises" or "lowers", and by how much, as in "Trim the Wick raises the
// Light by 1." or "The left Wick Moth's Bite lowers the Light by 1." The
// View names the enemies, as it is now. Any other event has no words, ""
std::string lightChangeWords(const rules::Event& event,
                             const rules::FightView& view,
                             const rules::Catalog& catalog);

// Your Guard, your Stamina and your health in a fight, as their tips say
std::string guardWords(const rules::FightView& view);
std::string staminaWords(const rules::FightView& view);
std::string healthWords(const rules::FightView& view);

// A card's name, from the catalog, or its id if the catalog hasn't it
std::string cardName(const std::string& id, const rules::Catalog& catalog);

// A find's name, from the catalog, or its id if the catalog hasn't it
std::string findName(const std::string& id, const rules::Catalog& catalog);

// A card as its face shows it: its name, cost, kind and keywords, and its
// text, as in "Pick Swing: 1 Stamina, Attack. Deal 5 damage."
std::string cardWords(const std::string& id, const rules::Catalog& catalog);

// From Chapter 28: what mending the card with this id makes of it, as a
// camp offers it: "Mend ", its name, " into ", and its mended form as
// cardWords() gives it, as in "Mend Pick Swing into Pick Swing+: 1
// Stamina, Attack. Deal 8 damage." A card with no mended form has none, ""
std::string mendWords(const std::string& id, const rules::Catalog& catalog);

// From Part 5's review: why taking none of a reward's cards can be the
// better choice, as the reward's screen and the show both say it: "Your
// deck has no limit, but a smaller deck draws its best cards more often,
// so taking none can be the better choice."
std::string skipWords();

// From Chapter 31, with the owner's OK, the supplies' words, as
// docs/WORDS.md says: the label of the reward's button that packs a card,
// exactly "Pack", and the mark the card table puts on each supply in the
// hand, exactly "Supply"
constexpr const char* PACK = "Pack";
constexpr const char* SUPPLY = "Supply";

// From Chapter 31: what the pack holds, from the run's View, as the cards
// offered and the runner's show say it. With nothing in it, "Your pack is
// empty. It holds 2."; with something, "In your pack: ", its supplies'
// names, in the order they were packed, with " and " before the last and
// ", " between the others, and then ". Room for 1 more." while it has
// room, with however many more it has room for, or ". It's full." once it
// hasn't, as in "In your pack: Lamp Oil. Room for 1 more." and "In your
// pack: Lamp Oil and Flare. It's full." Its numbers are rules::PACK_SIZE's
std::string packWords(const rules::RunView& view,
                      const rules::Catalog& catalog);

// From Chapter 31: what packing does, as the cards offered say it after
// packWords(), and the runner's show at an offer: exactly "A Used-up card
// can go in your pack instead: it's in your hand as every fight starts,
// until you play it, once."
std::string packingWords();

// From Chapter 31: a card packed, for a CardPacked event, as the map and
// the runner's show say it: its card's name and " goes in your pack.", as
// in "Lamp Oil goes in your pack." Any other event has no words, ""
std::string packedWords(const rules::Event& event,
                        const rules::Catalog& catalog);

// From Chapter 30: the card table's first-turn help, its two lines, as the
// table shows them under the bar on a fight's first turn while no card is
// picked up, as docs/WORDS.md says: exactly "Click a card to pick it up, or
// drag it to play it." and "Over each enemy is the move it makes when you
// end your turn."
std::string playHelp();
std::string nextMoveHelp();

// From Chapter 30: the card table's aim line, what the card with this id
// will do to the enemy at this place, as the table shows it over the
// enemy a card picked up is aimed at: its name, " at ", the enemy as a
// sentence names it, as theEnemy() does, ": " and the card's own text, as
// in "Pick Swing at the Pale Crawler: Deal 5 damage". A card the catalog
// hasn't, or an enemy the View hasn't, has none, ""
std::string aimWords(const std::string& id, const rules::FightView& view,
                     int place, const rules::Catalog& catalog);

// The zone a level is in, as the map says it, as in "the upper caves", or
// below the last level, "the bottom of the cave"
std::string zoneName(int level);

// A place's kind as the map labels it, as in "Hard fight", or "?" where the
// lamplight doesn't reach
std::string placeLabel(const rules::PlaceView& place);

}
