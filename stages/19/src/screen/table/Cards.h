#pragma once
#include <vector>    // std::vector, for a pile's cards
#include "rules/Card.h"
#include "rules/Catalog.h"
#include "screen/draw/Canvas.h"

namespace screen::table
{

// How the card table draws a card, wherever it is, and a pile looked
// through. What's printed on a card comes from the catalog

// Draws a card in this box: its leather face, lighter while it's lifted,
// and its brass edge, bright when it can be played and dull when it
// can't; its cost in Stamina's color, its name, in two Tiny lines when one
// won't hold it, its kind and keywords, its picture, shorter under a name
// of two lines, and its text, wrapped to the card, in Tiny text when Small
// won't fit. A box of another size than the hand's draws the same card at
// that size
void drawCard(draw::Canvas& canvas, const draw::Box& box,
              const rules::Card& card, const rules::Catalog& catalog,
              bool playable, bool lifted);

// The piles that can be looked through
enum class PileKind
{
    None,
    Draw,      // shows only what's in it, as the order is secret
    Discard,   // shows its cards in the order they went there
    UsedUp,    // shows its cards in the order they went there
};

// Draws a pile being looked through, over the whole table: a veil, a
// heading, and the cards. The discard pile and the used-up pile show each
// card in the order it went there, the latest last, and the draw pile
// shows each kind of card it holds once, by name, with how many, so its
// order stays secret. A click anywhere closes it
void drawPileView(draw::Canvas& canvas, PileKind kind,
                  const std::vector<rules::Card>& pile,
                  const rules::Catalog& catalog);

// The draw pile's cards as the pile view shows them: one of each kind, by
// name, with how many of it there are. Its order is the names', so it says
// nothing of the pile's own order
struct CardCount
{
    rules::Card card;
    int count = 0;
};
std::vector<CardCount> countByName(const std::vector<rules::Card>& pile,
                                   const rules::Catalog& catalog);

}
