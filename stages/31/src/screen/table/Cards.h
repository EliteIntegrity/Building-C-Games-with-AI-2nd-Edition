// How the card table draws a card, wherever it is, and a pile looked
// through.
#pragma once
#include <cstdint>   // std::uint8_t, for how see-through a frame is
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
// can't. From Chapter 21, its picture is on top, at its own shape, as
// cardPicture() names it, so a mended card shows its card's, with its cost
// in Stamina's color over the picture's top left corner, its kind over the
// top right, and its name on a banner across the picture's foot, in two
// Tiny lines when one won't hold it; and under it, its text, wrapped to the
// card, in Tiny text when Small won't fit. A box of another size than the
// hand's draws the same card at that size, its picture smaller if its text
// needs the room, and a box too small for a picture, as the card played at
// an enemy is, has its name and kind at the top, and no picture
void drawCard(draw::Canvas& canvas, const draw::Box& box,
              const rules::Card& card, const rules::Catalog& catalog,
              bool playable, bool lifted);

// From Chapter 31: draws the mark of a supply on the face of a card drawn
// in this box, as drawCard() draws a card in the hand: a tag under its
// cost's badge that says words::SUPPLY, in the lamp's color, so a supply
// is never mistaken for the same card drawn from the deck. It's drawn
// turned with the card, in whatever turn the card was drawn in
void drawSupplyMark(draw::Canvas& canvas, const draw::Box& box);

// From the look survey's Job 6: the leather of the banner a card's name is
// on, by its kind, as the first build's were, so an attack and a skill are
// told apart at a glance, which from the look survey's seams the reward's
// and the trader's cards are drawn with too
draw::Color cardBanner(rules::CardKind kind);

// From Chapter 30: draws the frame a fight's end is in, from playtest 11,
// round this box: filled dark, edged in brass, with a duller brass line
// inside it, its corners rounded, so the title, the settings and the
// expedition log frame what they hold as the card table does. From Part
// 6's look check, its fill is as see-through as this says, from 255, as a
// fight's end's is, to 0, so the title's lets its painting through
void drawFrame(draw::Canvas& canvas, const draw::Box& box,
               std::uint8_t fillAlpha = 255);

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
// order stays secret. A click anywhere closes it. Its cards are the
// hand's size while they fit, and from playtest 12, small when they
// don't, as the deck picker's small cards are: each its name and as many
// lines of its words as fit, so none runs out of its card. In
// PileView.cpp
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
