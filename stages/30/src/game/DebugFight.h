// The practice fights, which the title opens: one fight at a time, on the
// card table, away from any run.
#pragma once
#include <cstddef>   // std::size_t, for the events a choice made
#include <cstdint>   // std::uint32_t, for the last fight's seed, and
                     // std::uint64_t, for the data's fingerprint
#include <optional>  // std::optional, for a fight that's still to be chosen
#include <string>    // std::string, for the notes
#include <SDL3/SDL.h>
#include "content/Load.h"
#include "platform/Saves.h"
#include "rules/Catalog.h"
#include "rules/Choice.h"
#include "rules/Fight.h"
#include "rules/StarterFight.h"
#include "screen/debug/DevScreen.h"
#include "screen/debug/FightChoice.h"
#include "screen/debug/FightLog.h"
#include "screen/debug/FightScreen.h"
#include "screen/Device.h"
#include "screen/Pace.h"
#include "screen/draw/Canvas.h"
#include "sound/Sound.h"
#include "words/Journal.h"

namespace game
{

// The practice fights, which the title opens: one fight at a time, on the
// card table, away from any run. It wires the parts together: the rules'
// fight, the screens that show it and turn clicks into what they ask, and
// the saves. It starts with the choice of fight, FightChoice, offering the
// foes in rules::FOES, the starting deck or one of every card, and a find
// or none, as fightOffer() makes them. Then it shows the fight on the card
// table, through FightScreen, and makes the choices it asks for. A fight on
// its own can take its cards back, so Undo and Ctrl+Z take back the last
// one, when the fight allows it. The fight's log, FightLog, opens from its
// button, or with L, at any time, and F1 opens the dev screen, DevScreen,
// which also shows the seed, and whose commands it makes as choices too.
//
// Escape closes the log or the dev screen, or a pile being looked through,
// and otherwise goes back a step: from the fight to the choice, and from
// the choice to the title, which the game shows. When the fight ends, it's
// saved in the saves folder, in a file named after its foe and its seed,
// saying how it began, and the table's New Fight goes back to the choice,
// where each fight gets a new seed. From Part 5's review, a save's record
// says which data the fight was played with, by its fingerprint, so the
// runner replays it only with that data. The seed would give away the draw
// pile's order, so while a fight is on, only the dev screen shows it, and
// the line saying where the fight was saved is the first thing to show it
// to the player. From Chapter 23, in a browser, which keeps no records, it
// saves nothing, and says nothing of a save, but that the dev screen's Save
// keeps none. From Chapter 28, it notes in the game's Field Journal what a
// practice fight shows, as a run's fight does, as docs/JOURNAL.md says: the
// fight's first View as it starts, and each choice made in it, the dev
// screen's commands among them, and tells the game when that put anything
// new in it, for the game to keep. From Chapter 30, its saves never wait,
// as docs/SHIP.md says, and from Chapter 30's seams, a save's note says so
// once it has failed, and the fight in play is what the game tells the
// platform is in play, for a crash log: as it starts, after each choice
// and each card taken back, and as it ends, when nothing is
class DebugFight
{
public:
    // Starts at the choice of fight, with this catalog and tuning from the
    // data files, which must outlive it, measuring text with this canvas,
    // which must too, and from Chapter 23, saving its fights if the device
    // keeps records, as Windows does and a browser doesn't. Every foe's
    // fight, as rules::starterFight() makes it from the tuning, must be one
    // that checkSetup() passes. From Chapter 28, it notes in this journal,
    // which must outlive it, and its card table says the seen moves from it.
    // From Part 5's review, each save says the data's fingerprint, this one
    DebugFight(const rules::Catalog& catalog, const content::Tuning& tuning,
               std::uint64_t fingerprint, const screen::draw::Canvas& canvas,
               bool keepsRecords, words::Journal& journal);

    // The fight points to the catalog, and the screens do too, so there are
    // no copies
    DebugFight(const DebugFight&) = delete;
    DebugFight& operator=(const DebugFight&) = delete;

    // Hands each event to the screen that shows now, and does what it asks:
    // starting fights, making choices, taking them back, opening and
    // closing the log and the dev screen, saving, and going back to the
    // choice. Returns false when Escape on the choice asks to go back to the
    // title
    bool handle(const SDL_Event& event);

    // Draws the choice of fight, or the fight as it is now, or its log or
    // the dev screen, when one of them is open
    void draw(screen::draw::Canvas& canvas);

    // Goes back to the choice of fight, as it was left, as the title opens
    // the practice fights again. From Chapter 30's seams, the fight in play
    // ends, so nothing is, for a crash log
    void toChoice();

    // From Chapter 20: plays through this sound, which must outlive it: its
    // screens' cues, and from Part 4's review as it carries on, the mood
    void playThrough(sound::Sound& sound);

    // From Chapter 30: plays its fights out on the card table at this pace,
    // as the settings keep it
    void setPace(screen::Pace pace);

    // From Chapter 23: the screen that shows now, for the game to tell when
    // the pointer leaves
    screen::Pressable* shown();

    // From Part 4's review: what goes on every frame, whether it's drawn or
    // the note to turn a phone shows in its place: the fight plays on, and
    // the mood follows it, the title's on the choice, and in a fight, the
    // upper caves' at the Light the card table shows
    void carryOn();

    // From Chapter 28: whether anything new has gone in the journal since
    // this was last asked, so the game can keep it, which this forgets
    bool takeNoted();

    // From Part 6's review, for the release check alone: starts the fight
    // against the Pale Crawler, from the starting deck with no find, at
    // this seed, and ends its first turn, as platform::App's
    // startCheckFight() says. Returns whether the fight allowed it
    bool startCheckFight(std::uint32_t seed);

private:
    // What a fight shows: the fight itself, or its log or the dev screen
    // over it
    enum class Mode
    {
        Fight,
        Log,
        Dev,
    };

    // Opens or closes the log or the dev screen for a key pressed during a
    // fight: L the log, F1 the dev screen, and Escape whichever is open, or
    // a pile being looked through, or else the fight, for the choice
    void pressKey(SDL_Keycode key);

    // Shows this, the fight, the log or the dev screen, opening the log or
    // the dev screen on the fight as it is now
    void show(Mode mode);

    // Does what a click on the fight, or Ctrl+Z, asks
    void act(const screen::debug::FightScreen::Asked& asked);

    // Does what a click on the dev screen asks
    void act(const screen::debug::DevScreen::Asked& asked);

    // Makes a choice in the fight, if it's allowed, and saves the fight if
    // that ended it. Returns whether it was allowed
    bool choose(const rules::Choice& choice);

    // Asks for the fight to be saved, saying how it began, in the saves
    // folder, in a file with this name, and returns the save's number, as
    // game::saveFollowed() does. From Chapter 30, it never waits
    platform::SaveNumber save(const std::string& name) const;

    // From Chapter 30's seams: tells the platform the fight is what's in
    // play, with its record so far, for a crash log
    void noteInPlay() const;

    // From Chapter 30's seams: follows the fight's save and the record so
    // far's, so a note that says where one is saved says, once it has
    // failed, what went wrong, as the run's dev record's note does. It's
    // followed every frame, as carryOn() is called
    void followSaves();

    // Saves the fight once it's over, in a file named after its foe and its
    // seed, and notes where, or, from Chapter 30's seams, once it has
    // failed, why it couldn't
    void saveFight();

    // Saves the record so far, from the dev screen, in a file named after
    // its foe, its seed and how many choices it has, as in
    // crawler-7-dev-12.txt, and notes where on the dev screen, or why it
    // couldn't. The runner's events command replays it
    void saveSoFar();

    // Starts a fight as the choice says it begins, with a seed the last one
    // didn't have
    void startFight(const rules::FightStart& start);

    // Starts a fight as this says it begins, with this seed, as
    // startFight() does, and from Part 6's review, startCheckFight()
    void startFightAt(const rules::FightStart& start, std::uint32_t seed);

    // From Chapter 28: notes in the journal what the fight showed of the
    // choice just made, from before, its View as it was made, and its
    // events from this place on, to its View now
    void note(const rules::FightView& before, std::size_t from);

    const rules::Catalog& catalog_;       // which fight_ and the screens
                                          // point to
    const content::Tuning& tuning_;       // each fight's deck and health
    std::uint64_t fingerprint_ = 0;       // from Part 5's review: the
                                          // data's, which each save says
    const screen::draw::Canvas& canvas_;  // to measure the log's lines
    screen::debug::FightChoice choice_;   // the choice before each fight
    std::optional<rules::Fight> fight_;   // none while it's being chosen
    rules::FightStart start_;             // how the fight began
    std::optional<std::uint32_t> lastSeed_;   // the last fight's seed
    Mode mode_ = Mode::Fight;                 // what the fight shows
    screen::debug::FightScreen screen_;       // the fight itself
    screen::debug::FightLog log_;             // its log, when it's open
    screen::debug::DevScreen dev_;            // the dev screen, when open
    std::string note_;      // where the fight was saved, once it is
    std::string devNote_;   // where the dev screen last saved the record so
                            // far, in this fight
    platform::SaveNumber fightSave_ = 0;   // from Chapter 30's seams: the
    platform::SaveNumber devSave_ = 0;     // saves the notes follow, until
                                           // they've finished, or 0
    std::string fightFile_;   // and the files they name, from the saves
    std::string devFile_;     // folder
    sound::Sound* sound_ = nullptr;   // what it sets the mood of, if any
    bool keepsRecords_ = true;        // from Chapter 23: whether it saves
    words::Journal& journal_;         // from Chapter 28: what it notes in
    bool noted_ = false;              // whether anything new went in it
};

}
