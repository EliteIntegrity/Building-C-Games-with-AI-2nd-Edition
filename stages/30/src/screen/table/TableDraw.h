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
    bool hasUndo = true;      // from the look survey's Job 6: whether Undo
                              // is shown at all, which it isn't in a run,
                              // where every play stands, as the owner
                              // decided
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
// which the lamp lights, as the enemies' figures are, and from the look
// survey's Job 4, tinted darker as the Light falls, as figureTint() in
// TableLamp.h says
void drawCaver(draw::Canvas& canvas, const Scene& scene);

// From Chapter 21: draws each blow crossing the table, from the one who
// struck it to what it strikes, the caver's in the lamp's color and the
// enemies' in the color of damage, over everything the lamp lights. From
// playtest 4, each is drawn as the kind of blow it is, as Blows.h says,
// and leaves its mark where it lands for IMPACT, and they're drawn over the
// words and the hand, so the card played at an enemy never hides one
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

// How far what's under the caver's feet is moved by a hit's shake at this
// time
draw::Point heroOffset(const Scene& scene);

// How strong an enemy's words are drawn at this time, in thousandths: less
// as it arrives and as it falls
int enemyStrength(const Scene& scene, std::size_t place);

// Draws the figures of the enemies on the table, which the lamp lights:
// each one's picture, sinking as it falls, and from the look survey's Job
// 2, those standing further back first, and from its Job 4, each tinted
// darker as the Light falls, to a silhouette in the Dark, as figureTint()
// in TableLamp.h says
void drawFigures(draw::Canvas& canvas, const Scene& scene);

// Draws what's written of the enemies on the table: from the look survey's
// Job 2, each one's name over its head, and under its feet its health,
// Guard and statuses, what's true of it now; and over its name, from
// playtest 7 on a plate of its own captioned "Next move", its intention in
// words, with its parts, which from the look survey's seams drawNextMove()
// draws, in TableBubble.h, in the box the layout puts it in. The enemy a
// card is aimed at, as the scene's aimed says, is lit all round, plate,
// figure and all, in the lamp's color, so it's plain where the blow will
// land
void drawEnemyPanels(draw::Canvas& canvas, const Scene& scene);

// The things written of an enemy that can be explained: its intention, on
// its plate, and its statuses
std::vector<Tip> enemyTips(const Scene& scene);

// Draws the bar along the top: the turn, the lamp, the note and the log's
// button. From the look survey's seams, the lamp is drawn in LIGHT_AREA by
// drawLamp(), in TableLamp.h, which from Chapter 28 has the three bands'
// labels under its pips
void drawBar(draw::Canvas& canvas, const Scene& scene);

// Draws what's written of the caver: from the look survey's Job 2, with no
// panel, its Stamina, finds and the Gear in play in a slim block at the top
// left, and its health, Guard and statuses under its feet, the health the
// enemies' shown attacks would take marked on its health bar
void drawHero(draw::Canvas& canvas, const Scene& scene);

// The things written of the caver, and on the bar, that can be explained
std::vector<Tip> heroTips(const Scene& scene);

// Draws the draw pile, the discard pile and the used-up pile, each with
// how many cards it holds, from the look survey's seams in TablePiles.cpp:
// from its Job 6, the draw pile and the discard pile as stacks of card
// backs, more of them the more it holds, up to three, or an empty slot,
// with its name, and its count in Huge text on a plate over the top back
void drawPiles(draw::Canvas& canvas, const Scene& scene);

// Draws End Turn, while the fight isn't over, and Undo beside it, greyed
// out while it can't be used, with the rules' reason in the middle of
// UNDO_REASON, on a plate, from the look survey's seams in TablePiles.cpp.
// From its Job 6, a run has no Undo, nor its reason, as the scene's
// hasUndo says, and from playtest 11, the button that leaves a fight that's
// over, won or lost, is in its end's box, drawEnd()'s
void drawButtons(draw::Canvas& canvas, const Scene& scene);

// From the look survey's Job 6: whether Undo's reason is shown, under the
// bar: where there's an Undo, while it can't be used
bool reasonShown(const Scene& scene);

// From the look survey's Job 6: whether the fight as shown is over, so its
// end's box is over the table: from playtest 11, a won fight's as a lost
// one's
bool endShown(const Scene& scene);

// From the look survey's Job 6, in TableHelp.cpp: on a fight's first turn,
// while no card is picked up, two help lines under the bar, how to play a
// card and what's over each enemy, each on a plate, under Undo's reason
// where it shows, and each only where it covers no enemy's next move or
// name; and while a card picked up is aimed at an enemy, a line beside the
// lit target, over its next move, saying what the card will do to whom, as
// in "Pick Swing at the Pale Crawler: Deal 5 damage"
void drawHelp(draw::Canvas& canvas, const Scene& scene);

// From the look survey's Job 6, in TableHelp.cpp: once the fight as shown
// is lost, and from playtest 11 won too, the table dimmed, coming in as its
// FightLost or FightWon beat does, and over it a framed box, "You lost" or
// "You won", with the button that leaves the fight, END_BUTTON, as big as
// endBox() says for its heading, and from playtest 12 in the middle of the
// screen, over the cave, with the final hand in sight below it. Returns
// the box's frame, where a press finds nothing but its button, or an empty
// box while the fight isn't over
draw::Box drawEnd(draw::Canvas& canvas, const Scene& scene);

// Draws one of the table's buttons in this box with this label, in the
// state the scene has it in, as Buttons.h draws every button: pressed while
// a press is on it, and from playtest 4, lit while it's pointed at and
// nothing's pressed or dragged, nor a card in the hand pointed at over it.
// From the look survey's seams, it's in TablePiles.cpp, with End Turn and
// Undo, and the bar draws the log's button with it
void drawTableButton(draw::Canvas& canvas, const Scene& scene,
                     const draw::Box& box, const std::string& label,
                     bool allowed);

// Draws the hand, but for cards flying into it and the one picked up, and
// the card being played, where it waits. From Chapter 28 the hand is a fan:
// each card at rest is turned as cardTurn() says, about its middle, each
// over the one before it, and the card the pointer is on is drawn over them
// all, risen out of the fan upright, as cardBox() lifts it
void drawHand(draw::Canvas& canvas, const Scene& scene);

// Draws what's moving: cards flying, from Chapter 28 turning as they go
// from their beat's turnFrom to its turnTo, numbers floating up from where
// they changed, a hit's flash, and the banner of a turn starting; from the
// look survey's Job 6 a lost fight's end, and from playtest 11 a won
// fight's too, is its box, drawEnd()'s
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
