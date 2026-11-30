#pragma once
#include <cstddef>   // std::size_t, for counts and places
#include <vector>    // std::vector, for boxes and chips
#include "rules/Status.h"
#include "screen/draw/Canvas.h"

namespace screen::table
{

// Where everything on the card table goes, in game units, so that drawing
// it and finding what a point is on agree. The table is the screen's
// whole 1280 by 720: a bar along the top with the turn, the lamp and the
// log's button; the caver on the left; the enemies in the middle and on the
// right, in one row or two; the buttons under them; and along the bottom,
// the hand, between the draw pile and the discard pile

// The bar along the top: the turn, the lamp's Light, a note, such as where
// the fight was saved, and the button that opens the fight's log
constexpr draw::Box TURN_AREA = {24, 6, 240, 40};
constexpr draw::Box LIGHT_AREA = {448, 6, 384, 40};
constexpr draw::Box NOTE_AREA = {844, 4, 244, 44};
constexpr draw::Box LOG_BUTTON = {1096, 8, 168, 36};

// The caver's panel, on the left: health, Guard, Stamina, statuses, finds
// and the Gear in play
constexpr draw::Box HERO_AREA = {16, 60, 248, 432};

// Inside the caver's panel: the name, the health bar, Guard and Stamina,
// where the statuses start, and where the finds and the Gear start
constexpr draw::Box HERO_NAME = {28, 66, 224, 28};
constexpr draw::Box HERO_HEALTH = {28, 98, 224, 24};
constexpr draw::Box HERO_GUARD = {28, 128, 224, 30};
constexpr draw::Box HERO_STAMINA = {28, 162, 224, 30};
constexpr draw::Point HERO_STATUSES = {28, 200};
constexpr int HERO_LIST_TOP = 256;
constexpr int HERO_LIST_BOTTOM = 486;

// How wide the panel's text can be, and the step from one row of its lists
// to the next
constexpr int HERO_WIDTH = 224;
constexpr int HERO_ROW = 22;

// Where the enemies go: up to ROOMY_ENEMIES in one row of tall boxes, and
// more in two rows of short ones
constexpr draw::Box ENEMY_REGION = {288, 60, 976, 380};
constexpr std::size_t ROOMY_ENEMIES = 3;
constexpr int ENEMY_WIDTH = 304;
constexpr int ENEMY_GAP = 32;
constexpr int ROW_GAP = 12;

// The buttons under the enemies, Undo beside End Turn, and where the reason
// Undo can't be used goes, to their left
constexpr draw::Box END_TURN_BUTTON = {1096, 450, 168, 48};
constexpr draw::Box UNDO_BUTTON = {916, 450, 168, 48};
constexpr draw::Box UNDO_REASON = {288, 450, 616, 48};

// The hand, along the bottom. Above its top is where a card that needs no
// target is played. A picked-up card rises by LIFT
constexpr int HAND_TOP = 508;
constexpr draw::Box HAND_AREA = {152, HAND_TOP, 976, 200};
constexpr int CARD_WIDTH = 150;
constexpr int CARD_HEIGHT = 200;
constexpr int CARD_GAP = 16;
constexpr int LIFT = 36;

// The piles: the draw pile on the left, the discard pile on the right, and
// under it, the cards used up
constexpr draw::Box DRAW_PILE = {24, 524, 112, 150};
constexpr draw::Box DISCARD_PILE = {1144, 524, 112, 150};
constexpr draw::Box USED_UP_PILE = {1144, 680, 112, 32};

// Where a card that needs no target goes as it's played, in the middle,
// on its way to its pile
constexpr draw::Box PLAY_SPOT = {565, 250, CARD_WIDTH, CARD_HEIGHT};

// How far a press must move before it's dragging what it's on, and no
// longer a long press
constexpr int DRAG_DISTANCE = 12;

// How far an enemy lunges toward the caver as it moves, how far a hit
// shakes what it lands on, from side to side, how far an enemy arriving
// drops in from, and how far a float rises as it fades
constexpr int LUNGE = 28;
constexpr int SHAKE_DISTANCE = 8;
constexpr int ARRIVE_DROP = 60;
constexpr int FLOAT_RISE = 44;

// The parts of an enemy's box: its figure, which the lamp lights, and its
// panel of numbers over it, which stays clear, with the rows in the panel
struct EnemyParts
{
    draw::Box figure;
    draw::Box panel;
    draw::Box name;
    draw::Box health;
    draw::Box intention;   // its icon, and what the lamp shows of its move
    int partsTop = 0;      // where the move's name and parts start
    int left = 0;          // the left edge of the panel's text
    int width = 0;         // how wide the panel's text can be
    bool compact = false;  // whether it's one of two rows' short boxes
};

// A status chip: the status's icon, with its points beside it
struct Chip
{
    rules::Status status = rules::Status::Might;
    draw::Box box;
};

// How wide and tall a status chip is
constexpr int CHIP_WIDTH = 52;
constexpr int CHIP_HEIGHT = 22;

// The boxes of this many enemies on the table, in their order, which is
// reading order: one row of tall boxes for up to ROOMY_ENEMIES, and two
// rows of short ones for more, the first row holding the extra one, each
// row in the middle of the region, so the living always fit
std::vector<draw::Box> enemyBoxes(std::size_t count);

// Whether this many enemies have two rows of short boxes
bool compactRows(std::size_t count);

// The parts of an enemy's box: in a tall box, the figure above the panel,
// and in a short one, the figure to its left
EnemyParts enemyParts(const draw::Box& box, bool compact);

// The box of the card at this place in a hand of this many, raised by LIFT
// when it's lifted: side by side while they fit, and overlapping once
// they don't, in the middle of the hand's area
draw::Box cardBox(std::size_t place, std::size_t count, bool lifted);

// The chips of someone's statuses, those above 0, in the order of
// rules::STATUSES, from this point, in rows as wide as this
std::vector<Chip> statusChips(const rules::StatusPoints& points,
                              draw::Point at, int width);

// Whether a point has moved further than DRAG_DISTANCE from where a press
// began, across or down, so the press drags what it's on
bool movedFar(draw::Point from, draw::Point to);

// The box of this size with its middle at this point
draw::Box centeredAt(draw::Point middle, int width, int height);

// The middle of a box
draw::Point middleOf(const draw::Box& box);

// The box this many thousandths of the way from one box to another, in
// place and in size
draw::Box between(const draw::Box& from, const draw::Box& to,
                  int thousandths);

// The box moved by this much
draw::Box moved(const draw::Box& box, int dx, int dy);

}
