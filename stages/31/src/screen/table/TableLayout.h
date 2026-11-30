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
// log's button; from the look survey's Job 2, the caver standing free on
// the cave's floor at the left, with a slim block of its words beside it,
// and the enemies on the right, in one row on the same floor, each at its
// own size, with its next move over its head and what's true of it now
// under its feet, as the caver's health is; the buttons; and along the
// bottom, the hand, between the draw pile and the discard pile, from
// Chapter 28 fanned as a hand of cards is held. From Chapter 21, the cave's
// painting fills the screen behind it all, and its floor is where the art
// orders put it

// The bar along the top: the turn, the lamp's Light, a note, such as where
// the fight was saved, and the button that opens the fight's log
constexpr draw::Box TURN_AREA = {24, 6, 240, 40};
constexpr draw::Box LIGHT_AREA = {448, 6, 384, 40};
constexpr draw::Box NOTE_AREA = {844, 4, 244, 44};
constexpr draw::Box LOG_BUTTON = {1096, 8, 168, 36};

// From Chapter 21: how far down the screen the cave's floor is, where the
// caver and the creatures stand, as the art orders painted the caves: 452,
// 63% of the way down, with the hand below it
constexpr int FLOOR = 452;

// From the look survey's Job 2: under each figure's feet, the caver's and
// every enemy's, its health bar, BAR_DOWN below them and BAR_HEIGHT tall,
// and under that, ROW_DOWN below them, a row of its Guard and statuses,
// ROW_HEIGHT tall, which ends UNDER_FEET below them, above the hand
constexpr int BAR_DOWN = 6;
constexpr int BAR_HEIGHT = 22;
constexpr int ROW_DOWN = 30;
constexpr int ROW_HEIGHT = 22;
constexpr int UNDER_FEET = ROW_DOWN + ROW_HEIGHT;

// From the look survey's Job 2, the caver has no panel. Its words are in a
// slim block at the top left, inside HERO_AREA, with no more behind them
// than they need: its Stamina, in HERO_STAMINA, and its finds and the Gear
// in play, in rows HERO_ROW apart, from HERO_LIST_TOP down as far as
// HERO_LIST_BOTTOM, HERO_WIDTH wide. Its rows start at HERO_NAME's left,
// which the floats still find them by, though the caver's name isn't
// written, as the caver is plainly the player
constexpr draw::Box HERO_AREA = {16, 60, 184, 392};
constexpr draw::Box HERO_NAME = {24, 64, 176, 28};
constexpr draw::Box HERO_STAMINA = {24, 64, 176, 28};
constexpr int HERO_LIST_TOP = 98;
constexpr int HERO_LIST_BOTTOM = 444;
constexpr int HERO_WIDTH = 176;
constexpr int HERO_ROW = 22;

// From the look survey's Job 2: where the caver stands, free, beside its
// block, on the floor, in a box of its picture's shape, 2 by 3, at the
// first build's size, 162 tall, which the creatures' sizes are measured
// against, as CreatureSizes.h says
constexpr draw::Box CAVER_BOX = {224, FLOOR - 162, 108, 162};

// From the look survey's Job 2: under the caver's feet, its health bar,
// with the damage the enemies' shown attacks would take marked on it, and
// under that, its Guard, with room for "Guard 99", and its statuses after
// it, in one row, a chip saying how many more where they don't fit
constexpr draw::Box HERO_HEALTH = {158, FLOOR + BAR_DOWN, 240, BAR_HEIGHT};
constexpr draw::Box HERO_GUARD = {158, FLOOR + ROW_DOWN, 120, ROW_HEIGHT};
constexpr draw::Point HERO_STATUSES = {284, FLOOR + ROW_DOWN};

// From the look survey's Job 2: where the enemies go, in the right
// two-thirds, from under the bar to above the hand, in one row of places,
// each ENEMY_WIDTH wide at the most, ENEMY_GAP apart, together in the
// middle of the region, however many there are
constexpr draw::Box ENEMY_REGION = {412, 60, 852, FLOOR + UNDER_FEET - 60};
constexpr int ENEMY_WIDTH = 256;
constexpr int ENEMY_GAP = 12;

// From the look survey's Job 2: when the row is crowded, so that two
// creatures side by side would come nearer than FIGURE_GAP, every second
// one stands further back, BACK_RISE higher, and drawn BACK_SCALE
// thousandths as big, as the first build's did, so none hides another
constexpr int FIGURE_GAP = 4;
constexpr int BACK_RISE = 64;
constexpr int BACK_SCALE = 800;

// From the look survey's Job 2, the buttons are in the corner right of the
// hand, clear of the enemies' feet and of the fan, at rest or risen: End
// Turn, and Undo under it; and where the reason Undo can't be used goes,
// across the middle under the bar, as the first build's line about Undo
// was, from the look survey's seams with its middle at the screen's, under
// the lamp's, as the first turn's help lines are under it
constexpr draw::Box END_TURN_BUTTON = {1128, 514, 136, 44};
constexpr draw::Box UNDO_BUTTON = {1128, 562, 136, 40};
constexpr draw::Box UNDO_REASON = {356, 54, 568, 26};

// From the look survey's Job 6, a lost fight's end, and from playtest 11 a
// won fight's too, is a framed box. In it are its heading, in END_HEADING's
// size, and under that, the button that leaves the fight, END_BUTTON,
// which End Turn's place is no longer, as in the first build. From
// playtest 11, the box is as big as they need, by endBox(), END_MARGIN
// from the heading's letters, END_LETTERS high, and the button all round,
// and between them, so it's END_HEIGHT tall, whatever its heading. From
// playtest 12, its middle is the screen's, over the cave, where it looks
// tidy, and the final hand stays in sight below it, where it was over the
// hand, below every creature's feet
constexpr int END_MARGIN = 24;
constexpr draw::TextSize END_HEADING = draw::TextSize::Huge;
constexpr int END_LETTERS = draw::fontSize(END_HEADING) * 3 / 4;
constexpr int END_BUTTON_HEIGHT = 52;
constexpr int END_HEIGHT =
    3 * END_MARGIN + END_LETTERS + END_BUTTON_HEIGHT;
constexpr draw::Box END_BUTTON = {
    530, (draw::SCREEN_HEIGHT - END_HEIGHT) / 2 + 2 * END_MARGIN + END_LETTERS,
    220, END_BUTTON_HEIGHT};

// From playtest 11: a fight's end's frame, and its heading's line in it
struct EndBox
{
    draw::Box frame;     // the box, edged, around the heading and button
    draw::Box heading;   // the heading's line, as tall as the canvas's
};

// From playtest 11: a fight's end's box, for a heading this wide and its
// line this tall, as the canvas measures them in END_HEADING's size, around
// it and END_BUTTON, with END_MARGIN between each and the box's edge, and
// between them. A margin is measured to the heading's letters, which stand
// the middle three quarters of an em of its line high, as Roboto Mono's
// capitals and tall letters do, not to its line's own room above and below
EndBox endBox(int wide, int tall);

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
// least in from its sides. From the look survey's Job 6, LIFT leaves them 4
// units under the health bars on the floor, so a risen card never hides
// any figure's health
constexpr int HAND_TOP = 508;
constexpr int HAND_MIDDLE = 640;
constexpr int CARD_WIDTH = 150;
constexpr int CARD_HEIGHT = 200;
constexpr int CARD_STEP = 146;
constexpr int FAN_WIDTH = 780;
constexpr int FAN_RADIUS = 1600;
constexpr int LIFT = HAND_TOP - (FLOOR + BAR_DOWN + BAR_HEIGHT) - 4;
constexpr int RISE_MARGIN = 8;

// The piles: the draw pile on the left, and under it, from the look
// survey's Job 2, the cards used up; and the discard pile on the right,
// under the buttons
constexpr draw::Box DRAW_PILE = {24, 524, 112, 150};
constexpr draw::Box DISCARD_PILE = {1144, 608, 112, 100};
constexpr draw::Box USED_UP_PILE = {24, 680, 112, 32};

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
// starts over its figure, from the look survey's Job 2 at the top of what's
// painted of it, under its name, and sinks away from the name, so it never
// covers it, as rising from its health bar did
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
// to the next, and how much wider than its text a next move's plate is, on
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

// From the look survey's Job 2: what's under a figure's feet, the caver's
// or an enemy's, which is what's true of it now: its health bar, and under
// it, its Guard and, after that, the chips of its statuses there's room
// for in that one row, the rest stood for by one chip saying how many, as
// in "+2", with how many it stands for and the first of them
struct UnderFeet
{
    draw::Box panel;        // all of it, the bar and the row under it
    draw::Box health;
    draw::Box guard;        // its Guard now, as "Guard 3"
    draw::Point statuses;   // where its statuses' chips start
    std::vector<Chip> chips;
    draw::Box more;
    int hidden = 0;
    rules::Status firstHidden = rules::Status::Might;
};

// The parts of an enemy's place on the table, from the look survey's Job 2
// in one row, as the first build's were: its next move over its head, on a
// plate the bubble is drawn in, then its name, then the figure itself,
// standing on the floor, or above it if it flies, and under its feet what's
// true of it now, as the caver's is. So what it will do next and what's
// true of it now are never mistaken for each other. When the row is
// crowded, every second one stands further back, higher up and smaller,
// with its name and the rest higher up with it
struct EnemyParts
{
    draw::Box box;         // where it is: its place, from the region's top
                           // down past its feet, as wide as its place, and
                           // its figure's square, wherever that reaches
    draw::Box square;      // the square its picture is drawn in, at rest
    draw::Box figure;      // what of the square its painting fills, from
                           // its head to its feet, where its numbers float
                           // from and a card played at it waits
    bool back = false;     // whether it stands further back, as when the
                           // row is crowded
    draw::Box name;        // over its head
    draw::Box tab;         // under its name, where "Arrived" goes

    // What's true of it now, under its feet, as UnderFeet says
    draw::Box panel;
    draw::Box health;
    draw::Box guard;
    draw::Point statuses;
    std::vector<Chip> chips;
    draw::Box more;
    int hidden = 0;
    rules::Status firstHidden = rules::Status::Might;

    // Its next move's plate, over its name, from Part 5's review as deep as
    // what it says: its caption, "Next move", its kind in words, where its
    // move's name and parts start, the lines of them there's room for, each
    // piece whole, and whether it says how many times it hits, under them.
    // Its text starts at left and is width wide, as wide as the widest of
    // it, but no wider than its place leaves room for
    int nextTop = 0;
    draw::Box caption;
    draw::Box intention;
    int partsTop = 0;
    int left = 0;
    int width = 0;
    std::vector<PartLine> lines;
    bool hits = false;
    draw::Box plate;
};

// What an enemy's place is laid out from, besides the creatures on the
// table: its statuses, its Guard now, what its next move says, and how far
// its place is moved at this time, by a hit's shake or its drop as it
// arrives
struct EnemyLook
{
    rules::StatusPoints statuses;
    int guard = 0;
    NextMove next;
    draw::Point offset;
};

// How tall a status chip is, and from playtest 7, how wide its swatch is,
// and each character of its words, in Tiny text, whose every character
// Roboto Mono draws 3/5 of its size wide
constexpr int CHIP_HEIGHT = ROW_HEIGHT;
constexpr int CHIP_SWATCH = 10;
constexpr int CHIP_CHARACTER = draw::fontSize(draw::TextSize::Tiny) * 3 / 5;

// From playtest 7: a status chip's words, its name and points, as in
// "Bleed 3", and how wide a chip with them is
std::string chipWords(rules::Status status, int points);
int chipWidth(rules::Status status, int points);

// From Part 5's review: the words of the chip that stands for the statuses
// there's no room for, how many, as in "+2"
std::string moreWords(int hidden);

// From the look survey's Job 2: the places of this many enemies on the
// table, in their order, from left to right, in one row in the middle of
// the region, each ENEMY_WIDTH wide or as wide as the row leaves room for,
// and as tall as the region, so the living always fit
std::vector<draw::Box> enemyBoxes(std::size_t count);

// From the look survey's Job 2: the parts of the enemy at this place among
// these on the table, by their ids, in order, laid out from this, as
// EnemyParts says: each creature at its own size, as CreatureSizes.h has
// it, in the middle of its place; every second one further back when the
// row is crowded, and all smaller alike if even that leaves two too near;
// the names of a row level, over its tallest creature, with room under
// them for "Arrived"; its next move's plate over its name; and what's true
// of it now under its feet. None for a place past the row's end
EnemyParts enemyParts(const std::vector<std::string>& row, std::size_t at,
                      const EnemyLook& look = {});

// From the look survey's Job 2: what's under the feet of a figure whose
// health bar is this box: its Guard, as wide as its words with this many
// characters, and the chips of these statuses, in one row under the bar
UnderFeet underFeet(const draw::Box& bar, int guardCharacters,
                    const rules::StatusPoints& statuses);

// From the look survey's Job 2: what's under the caver's feet, with these
// statuses: its health bar, HERO_HEALTH, its Guard, HERO_GUARD, and its
// statuses from HERO_STATUSES
UnderFeet heroFeet(const rules::StatusPoints& statuses);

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
