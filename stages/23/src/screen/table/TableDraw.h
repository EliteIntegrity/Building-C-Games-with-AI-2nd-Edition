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
    bool dragging = false;    // whether it's being dragged, at pointer
    draw::Point pointer;
    bool pointing = false;    // from playtest 4: whether pointer is on
                              // the table, so what it's on is lit
    std::vector<int> playable;    // the numbers of the cards in the hand
                                  // that can be played now
    std::vector<bool> targets;    // for each enemy, whether the card
                                  // picked up can be played at it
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

// The Light the lamp lights the screen by at this time: the shown Light,
// but flickering between the old and the new while it changes
int lightAt(const Scene& scene);

// How far an enemy's box is moved at this time, by a hit's shake, and its
// drop as it arrives
draw::Point enemyOffset(const Scene& scene, std::size_t place);

// From Chapter 21: how far an enemy's figure is moved toward the caver at
// this time, as it moves, and further as its blow crosses the table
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

// How far the caver's panel is moved by a hit's shake at this time
draw::Point heroOffset(const Scene& scene);

// How strong an enemy's panel is drawn at this time, in thousandths: less
// as it arrives and as it falls
int enemyStrength(const Scene& scene, std::size_t place);

// Draws the figures of the enemies on the table, which the lamp lights:
// each one's picture, sinking as it falls
void drawFigures(draw::Canvas& canvas, const Scene& scene);

// Draws the panels of the enemies on the table: each one's name, health,
// Guard, intention with its icon and parts, and statuses
void drawEnemyPanels(draw::Canvas& canvas, const Scene& scene);

// The things on an enemy's panel that can be explained: its intention and
// its statuses
std::vector<Tip> enemyTips(const Scene& scene);

// Draws the bar along the top: the turn, the lamp, the note and the log's
// button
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
// the card being played, where it waits
void drawHand(draw::Canvas& canvas, const Scene& scene);

// Draws what's moving: cards flying, numbers floating up from where they
// changed, a hit's flash, and the banners of a turn starting and the fight
// ending
void drawEffects(draw::Canvas& canvas, const Scene& scene);

// Draws the card picked up, lifted over the rest, or while it's dragged,
// under the pointer
void drawPicked(draw::Canvas& canvas, const Scene& scene);

}
