// The helpers for Chapter 28's tests of the Field Journal, the words a
// player is told and the bot's changed rules: fights from the real data,
// the events of one choice, runs played by the bot to a moment, and the
// made-up cards of the bot's tests.
#pragma once
#include <cstdint>   // std::uint32_t, for seeds
#include <string>    // std::string, for ids and words
#include <vector>    // std::vector, for decks, enemies, events and finds
#include "rules/Catalog.h"
#include "rules/Choice.h"
#include "rules/Event.h"
#include "rules/Fight.h"
#include "rules/Run.h"
#include "rules/RunView.h"
#include "rules/View.h"
#include "screen/draw/Canvas.h"
#include "RecordingCanvas.h"

// The helpers for Chapter 28's tests. The journal and the words are tried
// on the real data, whose catalog names everything as the game does, and
// on Views made by hand, where the lamp must show or hide a move; the bot,
// on chapter28Catalog()'s made-up cards, as Chapter 26's tests are

// A fight from the real data against these enemies, with this deck drawn
// in its order, and these finds, at this Light
rules::Fight fightAgainst(const std::vector<std::string>& enemies,
                          const std::vector<std::string>& deck,
                          const std::vector<std::string>& finds = {},
                          int light = 6);

// Makes the choice, which the fight must allow, and returns its events
std::vector<rules::Event> made(rules::Fight& fight,
                               const rules::Choice& choice);

// The LightChanged events among these
std::vector<rules::Event> lightChanges(const std::vector<rules::Event>& events);

// An enemy of the real data as a View shows it, at its most health, with
// this intention
rules::EnemyView met(const std::string& id, const rules::Intention& intention);

// The intention of a move of the real data's enemy as the Bright shows it,
// the move named, with this kind and number; and as the Dim shows it, the
// kind alone
rules::Intention named(const std::string& move, rules::MoveKind kind,
                       int amount);
rules::Intention unnamed(rules::MoveKind kind);

// A fight's View, at Light 6, in the Bright, with these enemies
rules::FightView viewOf(const std::vector<rules::EnemyView>& enemies);

// The EnemyMoved event of the enemy at this place, making this move of its
// definition's moves, by its place there, from 0
rules::Event moved(int place, int move);

// Every text a canvas drew, joined with a space between them, so words
// wrapped across lines are found whole
std::string drawnText(const screen::draw::RecordingCanvas& canvas);

// What a run played by the bot is like at the first moment this asks for,
// in the first seed from 1 that reaches it: its seed, its choices and its
// record as text, its View, the fight's View if it's in one, and the events
// of its last choice
struct Reached
{
    std::uint32_t seed = 0;
    std::vector<rules::Choice> choices;
    std::string record;
    rules::RunView view;
    rules::FightView fight;
    std::vector<rules::Event> events;
};

// The moments a run can be played to: just after it ends a turn in a fight
// that goes on, and just after it arrives at a camp
enum class Stop
{
    TurnEnded,
    AtCamp,
};

// The setup of the run the game starts from this seed, with the real data
rules::RunSetup runSetup(std::uint32_t seed);

// A run of the real data played by the bot to this moment, as Reached says
Reached playedTo(Stop moment);

// What runner show says of this record, written to a file by this name in
// the build folder, which it must show with nothing refused
std::string shown(const std::string& record, const std::string& name);

// chapter26Catalog(), with Chapter 28's made-up cards added: Peek (0: draw
// a card), Scout (1: draw 2 cards), Oil (1: gain 3 Light), Douse (0: set
// the Light to 0 and gain 2 Stamina), Lights (1: set the Light to 0), Dim
// Peek (0: lose 1 Light, then draw a card), Trumpet (1, Gear: in the Dim,
// intentions show in full, a perk alone), Pick (1, a starting card: deal 5
// damage), Rare Blow (2, rare: deal 9 damage) and Dear Blow (2, common:
// deal 7 damage), each of the last three with its mended form, + after its
// name
rules::Catalog chapter28Catalog();
