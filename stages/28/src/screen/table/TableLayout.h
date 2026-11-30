// Where everything on the card table goes, in game units, so that drawing
// it and finding what a point is on agree.
#pragma once
#include <cstddef>   // std::size_t, for counts and places
#include <string>    // std::string, for a chip's words
#include <vector>    // std::vector, for boxes and chips
#include "rules/Status.h"
#include "screen/draw/Canvas.h"

namespace screen::table
{

// Where everything on the card table goes, in game units, so that drawing
// it and finding what a point is on agree. The table is the screen's
// whole 1280 by 720: a bar along the top with the turn, the lamp and the
// log's button; the caver's panel on the left, and beside it the caver,
// standing on the cave's floor; the enemies on the right, in one row or
// two, each with its panel over its figure, standing on the same floor;
// the buttons under them; and along the bottom, the hand, between the draw
// pile and the discard pile, from Chapter 28 fanned as a hand of cards is
// held. From Chapter 21, the cave's painting fills the screen behind it
// all, and its floor is where the art orders put it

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

// From Chapter 21: how far down the screen the cave's floor is, where the
// caver and the creatures stand, as the art orders painted the caves: 452,
// 63% of the way down, with the hand below it
constexpr int FLOOR = 452;

// From Chapter 21: where the caver stands, in the left third, beside its
// panel, on the floor, in a box of its picture's shape, 2 by 3
constexpr draw::Box CAVER_BOX = {276, FLOOR - 216, 144, 216};

// Where the enemies go, in the right two-thirds, down to the floor: up to
// ROOMY_ENEMIES in one row of tall boxes, and more in two rows of short
// ones
constexpr draw::Box ENEMY_REGION = {432, 60, 832, FLOOR - 60};
constexpr std::size_t ROOMY_ENEMIES = 3;
constexpr int ENEMY_WIDTH = 256;
constexpr int ENEMY_GAP = 32;
constexpr int ROW_GAP = 12;

// The buttons under the enemies, Undo beside End Turn, and where the reason
// Undo can't be used goes, to their left
constexpr draw::Box END_TURN_BUTTON = {1096, 458, 168, 44};
constexpr draw::Box UNDO_BUTTON = {916, 458, 168, 44};
constexpr draw::Box UNDO_REASON = {288, 458, 616, 44};

// The hand, along the bottom, from Chapter 28 fanned as a hand of cards is
// held, as the first build's was: cards CARD_WIDTH by CARD_HEIGHT, their
// middles CARD_STEP apart, which leaves every name in a hand of six whole,
// or closer once the fan's ends would be more than FAN_WIDTH apart, so a
// full hand still fits between the piles, each card's name showing. They
// lie on an arc FAN_RADIUS from its middle, each turned as the arc turns
// where it rests, and lower toward the ends, each over the one before it.
// The middle of the hand is HAND_MIDDLE across, and its top HAND_TOP down,
// and the ends rest partly below the screen's edge, never their names.
// Above HAND_TOP is where a card that needs no target is played. The card
// the pointer is on, and the card picked up, rise out of the fan upright,
// whole on the screen, their tops LIFT above HAND_TOP, and RISE_MARGIN at
// least in from its sides
constexpr int HAND_TOP = 508;
constexpr int HAND_MIDDLE = 640;
constexpr int CARD_WIDTH = 150;
constexpr int CARD_HEIGHT = 200;
constexpr int CARD_STEP = 146;
constexpr int FAN_WIDTH = 780;
constexpr int FAN_RADIUS = 1600;
constexpr int LIFT = 36;
constexpr int RISE_MARGIN = 8;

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

// From playtest 7: how far an enemy rises where it stands as it makes its
// move, which never takes it toward the caver, so only a blow looks like
// one; how far a hit shakes what it lands on, from side to side, how far an
// enemy arriving drops in from, and its figure from further, above the
// screen's top, and how far a float rises as it fades
constexpr int RISE = 14;
constexpr int SHAKE_DISTANCE = 8;
constexpr int ARRIVE_DROP = 60;
constexpr int FIGURE_DROP = 320;
constexpr int FLOAT_RISE = 44;

// From playtest 4: how far an enemy's float sinks as it fades instead. It
// starts under the enemy's panel, over its figure, and sinks away from the
// panel, so it never covers the enemy's name, as rising from its health
// bar did
constexpr int FLOAT_SINK = 24;

// From Chapter 21: how far the one who strikes a blow lunges toward what it
// strikes, as the blow crosses the table
constexpr int BLOW_LUNGE = 40;

// A status chip: from playtest 7, a swatch of the status's color, and its
// name and points in words, as in "Bleed 3", never its first letter alone
struct Chip
{
    rules::Status status = rules::Status::Might;
    draw::Box box;
};

// From Part 5's review: the step from one Tiny line of a next move's parts
// to the next, and how much wider than an enemy's text its plate is, on
// each side
constexpr int PART_ROW = 18;
constexpr int PLATE_SIDE = 6;

// From Part 5's review: a piece of a line of a next move's parts: which of
// intentionParts()'s pieces it's of, and its words on the line, with a
// space before them where it follows another on the line
struct PartPiece
{
    std::size_t piece = 0;
    std::string text;
};

// From Part 5's review: a line of a next move's parts
using PartLine = std::vector<PartPiece>;

// From Part 5's review: what an enemy's next move's plate says under its
// kind, which its box must find room for: its move's name and parts, as
// intentionParts() gives them, and how many times it hits. None once it
// has moved, or where the lamp hides its move
struct NextMove
{
    std::vector<std::string> pieces;
    int hits = 1;
};

// The parts of an enemy's box: where its figure stands, which the lamp
// lights, its panel of what's true of it now, which stays clear, with the
// rows in the panel, and from playtest 7, under the panel, the plate of
// what it will do next. From Chapter 21, in a tall box the panel is at the
// top and the figure stands under it, on the floor. From playtest 7, the
// panel holds only what's true now, as the caver's does: the name, health,
// Guard and statuses; and what the enemy will do next is on a plate of its
// own under it, captioned "Next move", so the two can't be mistaken for
// each other
struct EnemyParts
{
    draw::Box box;         // the whole box: the panel, the plate and figure
    draw::Box figure;      // where the figure stands, as figureBox() says
    draw::Box panel;       // what's true now, as tall as its rows
    draw::Box name;
    draw::Box health;
    draw::Box guard;       // from playtest 7: its Guard now, as "Guard 3"
    draw::Point statuses;  // from playtest 7: where its statuses' chips
                           // start, under its Guard
    int nextTop = 0;       // from playtest 7: the top of the next move's
                           // plate, under the panel
    draw::Box caption;     // from playtest 7: the plate's "Next move"
    draw::Box intention;   // what the lamp shows of its move, in words
    int partsTop = 0;      // where the move's name and parts start
    int left = 0;          // the left edge of the panel's text
    int width = 0;         // how wide the panel's text can be
    bool compact = false;  // whether it's one of two rows' short boxes

    // From Part 5's review, the panel and the plate are laid out together,
    // so drawing them and pointing at them agree: the chips there's room
    // for, and the chip standing for the rest, with how many it stands for
    // and the first of them; the lines of the next move's parts there's
    // room for, whether it says how many times it hits, under them, and
    // the plate, from nextTop down past its last line
    std::vector<Chip> chips;
    draw::Box more;
    int hidden = 0;
    rules::Status firstHidden = rules::Status::Might;
    std::vector<PartLine> lines;
    bool hits = false;
    draw::Box plate;
};

// How tall a status chip is, and from playtest 7, how wide its swatch is,
// and each character of its words, in Tiny text, whose every character
// Roboto Mono draws 3/5 of its size wide
constexpr int CHIP_HEIGHT = 22;
constexpr int CHIP_SWATCH = 10;
constexpr int CHIP_CHARACTER = draw::fontSize(draw::TextSize::Tiny) * 3 / 5;

// From playtest 7: a status chip's words, its name and points, as in
// "Bleed 3", and how wide a chip with them is
std::string chipWords(rules::Status status, int points);
int chipWidth(rules::Status status, int points);

// From Part 5's review: the words of the chip that stands for the statuses
// a short panel has no room for, how many, as in "+2"
std::string moreWords(int hidden);

// The boxes of this many enemies on the table, in their order, which is
// reading order: one row of tall boxes for up to ROOMY_ENEMIES, and two
// rows of short ones for more, the first row holding the extra one, each
// row in the middle of the region, so the living always fit
std::vector<draw::Box> enemyBoxes(std::size_t count);

// Whether this many enemies have two rows of short boxes
bool compactRows(std::size_t count);

// The parts of an enemy's box: in a tall box, the panel above the figure,
// and in a short one, the figure to its left. From playtest 7, the panel
// is as tall as the rows its statuses, these, take, and the next move's
// plate starts under it, as deep as what it says of this next move. From
// Part 5's review, a short box holds them all: the plate's caption, kind
// and hits come first, then as many chips as leave room for them, the rest
// stood for by one chip saying how many, then the lines of the move's
// parts there's room for, each piece whole
EnemyParts enemyParts(const draw::Box& box, bool compact,
                      const rules::StatusPoints& statuses = {},
                      const NextMove& next = {});

// From Chapter 21: the box an enemy's figure is drawn in, inside where it
// stands: square, as every enemy's picture is, standing on the bottom edge
// in the middle across, and bigger the more health the enemy has at most,
// from 70% of the most that fits, at no health, to all of it at 30 or more,
// so a Drip Bat is small and a boss fills its place
draw::Box figureBox(const draw::Box& area, int mostHealth);

// The box of the card at this place in a hand of this many, from Chapter
// 28 in the fan: where it rests, before it's turned by cardTurn(), on the
// fan's arc, lower the further it is from the hand's middle; or once it's
// lifted, as the card the pointer is on and the card picked up are, risen
// out of the fan upright, its top LIFT above HAND_TOP, whole on the screen
draw::Box cardBox(std::size_t place, std::size_t count, bool lifted);

// From Chapter 28: how far the card at this place in a hand of this many
// is turned where it rests, in thousandths of a radian, clockwise on the
// screen, about its box's middle, as the fan's arc turns there: none in the
// middle, the left end leaning left and the right end right
int cardTurn(std::size_t place, std::size_t count);

// From Chapter 28: whether a point is on a card drawn in this box, turned
// by this many thousandths of a radian about the box's middle, as the
// hand's cards are, so a press finds a card where it's drawn: inside the
// box, once the point is turned back about its middle
bool onCard(draw::Point point, const draw::Box& box, int turn);

// The chips of someone's statuses, those above 0, in the order of
// rules::STATUSES, from this point, in rows as wide as this, each as wide
// as its words, from playtest 7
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
