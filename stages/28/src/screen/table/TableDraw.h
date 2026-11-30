// How the card table draws each of its pieces, through a Canvas, from the
// fight as it's shown and the animations still running.
#pragma once
#include <cstddef>   // std::size_t, for places
#include <string>    // std::string, for the note and Undo's reason
#include <vector>    // std::vector, for the beats and what can be played
#include "Playback.h"
#include "Shown.h"
#include "TableLayout.h"
#include "Tips.h"
#include "rules/Catalog.h"
#include "rules/View.h"
#include "screen/draw/Canvas.h"

namespace screen::table
{

// How the card table draws each of its pieces, through a Canvas, from the
// fight as it's shown, which is its View but while a choice's events are
// played out, and the animations of the beats still running. Where each
// piece goes is in TableLayout.h

// Everything the table's pieces are drawn from, as one frame has it
struct Scene
{
    const Shown& shown;
    const rules::FightView& view;   // the View now, which names enemies
    const rules::Catalog& catalog;
    const std::vector<Beat>& beats; // the beats that have come
    Ms now = 0;
    bool playing = false;           // whether a choice is being played out

    int picked = -1;          // the place of the card picked up, or -1
    int risen = -1;           // from Chapter 28: the place of the card
                              // the pointer is on, risen out of the fan,
                              // or -1
    bool dragging = false;    // whether it's being dragged, at pointer
    draw::Point pointer;
    bool pointing = false;    // from playtest 4: whether pointer is on
                              // the table, so what it's on is lit
    bool onCard = false;      // from the fan's seams: whether pointer is
                              // on a card in the hand, which is drawn over
                              // the buttons, so none is lit under it
    std::vector<int> playable;    // the numbers of the cards in the hand
                                  // that can be played now
    std::vector<bool> targets;    // for each enemy, whether the card
                                  // picked up can be played at it
    int aimed = -1;           // from playtest 7: the place of the enemy
                              // the card picked up is aimed at, where the
                              // pointer is, which it would hit, or -1
    bool canEndTurn = false;
    bool canUndo = false;
    std::string undoReason;   // the rules' reason Undo can't be used
    std::string note;         // such as where the fight was saved
    std::string leave;        // the label of the button that leaves the
                              // fight once it's over
    std::string pressed;      // the label of the button being pressed
};

// How far through its animation a beat is at this time, in thousandths,
// or -1 if it isn't running
int progressOf(const Beat& beat, Ms now);

// Whether a card is flying into the hand at this time, so the hand leaves
// a gap for it until it lands, and from the fan's seams, a press finds
// nothing there until then
bool flyingIn(const Scene& scene, const rules::Card& card);

// The Light the lamp lights the screen by at this time: the shown Light,
// but flickering between the old and the new while it changes
int lightAt(const Scene& scene);

// How far an enemy's box is moved at this time, by a hit's shake, and its
// drop as it arrives
draw::Point enemyOffset(const Scene& scene, std::size_t place);

// From Chapter 21: how far an enemy's figure is moved at this time: from
// playtest 7, up where it stands, by RISE, as it makes its move, and toward
// the caver only as its blow crosses the table, so only a blow looks like
// one
draw::Point figureLunge(const Scene& scene, std::size_t place);

// From Chapter 21: the box the figure of the enemy at this place is drawn
// in at this time: its figureBox(), moved with its box and its lunge,
// dropping in from above the screen as it arrives, and shrinking into the
// floor as it falls
draw::Box enemyFigureNow(const Scene& scene, std::size_t place);

// From Chapter 21: whether an event is a blow that crosses the table: a
// hit, a Damaged whose attacker isn't its target, as a Bleed's holder is
bool isBlow(const rules::Event& event);

// From Chapter 21: how far a blow's crossing is at this time, in
// thousandths, from when it leaves its attacker, BLOW before its hit's beat,
// to when it lands, as that beat starts; or -1 when it isn't crossing
int blowProgress(const Beat& beat, Ms now);

// From Chapter 21: how far the attacker leans into its blow at this time,
// in thousandths: forward as the blow crosses, and back as it lands
int blowLean(const Beat& beat, Ms now);

// From Chapter 21: the box the caver is drawn in at this time, shaken by a
// hit and lunging as its blows cross the table
draw::Box caverNow(const Scene& scene);

// From Chapter 21: draws the caver, standing on the floor at the left,
// which the lamp lights, as the enemies' figures are
void drawCaver(draw::Canvas& canvas, const Scene& scene);

// From Chapter 21: draws each blow crossing the table, from the one who
// struck it to what it strikes, the caver's in the lamp's color and the
// enemies' in the color of damage, over everything the lamp lights. From
// playtest 4, each is drawn as the kind of blow it is, as Blows.h says,
// and leaves its mark where it lands for IMPACT, and they're drawn over the
// panels and the hand, so the card played at an enemy never hides one
void drawBlows(draw::Canvas& canvas, const Scene& scene);

// The parts of the box of the enemy at this place, where it's drawn at
// this time, moved as enemyOffset() says
EnemyParts enemyPartsNow(const Scene& scene, std::size_t place);

// From Part 5's review: the place of the enemy on the table at this time
// whose box, where it's drawn, as enemyPartsNow() says, holds this point,
// the one drawn last where two do, or -1, so a click, a drop and the enemy
// a card is aimed at land on the enemy drawn there, even as a fallen one
// leaves the row while a choice plays out
int enemyAt(const Scene& scene, draw::Point point);

// How far the caver's panel is moved by a hit's shake at this time
draw::Point heroOffset(const Scene& scene);

// How strong an enemy's panel is drawn at this time, in thousandths: less
// as it arrives and as it falls
int enemyStrength(const Scene& scene, std::size_t place);

// Draws the figures of the enemies on the table, which the lamp lights:
// each one's picture, sinking as it falls
void drawFigures(draw::Canvas& canvas, const Scene& scene);

// Draws the panels of the enemies on the table: each one's name, health,
// Guard and statuses, what's true of it now, and from playtest 7, under
// the panel, on a plate of its own captioned "Next move", its intention in
// words, with its parts. The enemy a card is aimed at, as the scene's
// aimed says, is lit all round, panel, plate and figure, in the lamp's
// color, so it's plain where the blow will land
void drawEnemyPanels(draw::Canvas& canvas, const Scene& scene);

// The things on an enemy's panel that can be explained: its intention, on
// its plate, and its statuses
std::vector<Tip> enemyTips(const Scene& scene);

// Draws the bar along the top: the turn, the lamp, the note and the log's
// button. From Chapter 28, the lamp has the three bands' labels under its
// pips, as words::bandLabel() gives them, each under the pips of its band,
// the one the shown Light is in lit and the others dimmed
void drawBar(draw::Canvas& canvas, const Scene& scene);

// Draws the caver's panel: health, Guard, Stamina, statuses, finds and the
// Gear in play
void drawHero(draw::Canvas& canvas, const Scene& scene);

// The things on the caver's panel and the bar that can be explained
std::vector<Tip> heroTips(const Scene& scene);

// Draws the draw pile, the discard pile and the used-up pile, each with
// how many cards it holds
void drawPiles(draw::Canvas& canvas, const Scene& scene);

// Draws End Turn, or once the fight is over, the button that leaves it,
// New Fight or Continue, as the scene says, and Undo beside
// it, greyed out with the rules' reason when it can't be used
void drawButtons(draw::Canvas& canvas, const Scene& scene);

// Draws the hand, but for cards flying into it and the one picked up, and
// the card being played, where it waits. From Chapter 28 the hand is a fan:
// each card at rest is turned as cardTurn() says, about its middle, each
// over the one before it, and the card the pointer is on is drawn over them
// all, risen out of the fan upright, as cardBox() lifts it
void drawHand(draw::Canvas& canvas, const Scene& scene);

// Draws what's moving: cards flying, from Chapter 28 turning as they go
// from their beat's turnFrom to its turnTo, numbers floating up from where
// they changed, a hit's flash, and the banners of a turn starting and the
// fight ending
void drawEffects(draw::Canvas& canvas, const Scene& scene);

// Draws the card picked up, lifted over the rest, or while it's dragged,
// under the pointer
void drawPicked(draw::Canvas& canvas, const Scene& scene);

// From Chapter 28: once a LightChanged's beat comes, draws what changed the
// Light, and why, as words::lightChangeWords() says it, with the View
// naming the enemies, beside the Light, over everything, as the lamp's tip
// is drawn, until the next LightChanged's beat comes, or the playing out
// ends, as the owner decided, so there's time to read it
void drawLightChange(draw::Canvas& canvas, const Scene& scene);

}
