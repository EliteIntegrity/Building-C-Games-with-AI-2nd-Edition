// The journal builder's own tests of the Field Journal, from Chapter 28,
// beside the contract's in contracts/Chapter28Tests.cpp: what it notes of
// enemies that arrive and moves the catalog doesn't know, a move's words,
// and the settings' save that keeps it, as docs/JOURNAL.md says.
#include <cstddef>   // std::size_t, for places among the moves
#include <string>    // std::string, for ids and words
#include <vector>    // std::vector, for the moves and their words
#include "doctest/doctest.h"
#include "rules/Enemy.h"
#include "screen/run/Volumes.h"
#include "words/Journal.h"
#include "words/Words.h"
#include "../contracts/Chapter28Helpers.h"
#include "../contracts/DataHelpers.h"

using namespace rules;
using words::Journal;
using words::JournalEntry;

namespace
{

// A move of the real data's enemy, which must be there
const MoveDef& realMove(const std::string& enemy, const std::string& move)
{
    const EnemyDef* def = realData().catalog.findEnemy(enemy);
    REQUIRE(def != nullptr);
    const MoveDef* found = def->findMove(move);
    REQUIRE(found != nullptr);
    return *found;
}

}

TEST_CASE("An enemy that arrives as a choice is made is met, but a move it "
          "makes then isn't seen, since no View named it")
{
    Journal journal;
    const FightView before = viewOf(
        {met("swarm_mother", named("sting", MoveKind::Attack, 8))});
    FightView after = before;
    after.enemies.push_back(met("drip_bat", named("swoop", MoveKind::Attack,
                                                  3)));
    CHECK(words::noteFight(journal, before, {moved(1, 0)}, after,
                           realData().catalog));
    CHECK(journal == Journal{{JournalEntry{"swarm_mother", {}},
                              JournalEntry{"drip_bat", {}}}});
}

TEST_CASE("An enemy or a move the catalog doesn't have is met, but its move "
          "is never seen, and nothing past its moves is")
{
    Journal journal;
    FightView view = viewOf(
        {met("pale_crawler", named("bite", MoveKind::Attack, 6))});
    view.enemies[0].id = "gone_beast";
    words::noteFight(journal, view, {moved(0, 0)}, view, realData().catalog);
    CHECK(journal == Journal{{JournalEntry{"gone_beast", {}}}});

    // A move's place past its enemy's moves names none
    Journal past;
    const FightView bright = viewOf(
        {met("pale_crawler", named("bite", MoveKind::Attack, 6))});
    words::noteFight(past, bright, {moved(0, 7), moved(0, -1)}, bright,
                     realData().catalog);
    CHECK(past == Journal{{JournalEntry{"pale_crawler", {}}}});
}

TEST_CASE("A move's words read as a sentence of what it does")
{
    CHECK(words::moveWords(realMove("wick_moth", "bite")) ==
          "It deals 4 damage to you, and lowers the Light by 1.");
    CHECK(words::moveWords(realMove("pale_crawler", "hunker")) ==
          "It gains 8 Guard.");
    CHECK(words::moveWords(realMove("tunnel_worm", "lash")) ==
          "It deals 6 damage to you 2 times.");
    CHECK(words::moveWords(realMove("swarm_mother", "call")) ==
          "It calls 2 Drip Bats into the fight.");
    CHECK(words::moveWords(realMove("swarm_mother", "shelter")) ==
          "It gives every enemy 6 Guard.");
    CHECK(words::moveWords(realMove("cave_cricket", "chirp")) ==
          "It leaves you Shaken for 2 turns.");
    CHECK(words::moveWords(realMove("cave_spider", "fang")) ==
          "It deals 3 damage to you, and gives you 2 Bleed.");
    CHECK(words::moveWords(realMove("blind_eel", "snap")) ==
          "It deals 8 damage to you out of the Dark, and deals 12 damage "
          "to you in the Dark.");
    CHECK(words::moveWords(realMove("lamp_thief", "grab")) ==
          "It deals 7 damage to you, gains 1 Might out of the Dark, and "
          "lowers the Light by 2.");
    CHECK(words::moveWords(realMove("unlit", "smother")) ==
          "It sets the Light to 0.");
    CHECK(words::moveWords(MoveDef{"wait", "Wait", MoveKind::Trick, {}}) ==
          "It does nothing.");
}

TEST_CASE("Every two moves in the data whose effects differ have words that "
          "differ")
{
    std::vector<const MoveDef*> moves;
    for (const auto& [id, enemy] : realData().catalog.enemies)
    {
        for (const MoveDef& move : enemy.moves)
        {
            moves.push_back(&move);
        }
    }
    REQUIRE(moves.size() > 50);
    for (std::size_t one = 0; one < moves.size(); ++one)
    {
        for (std::size_t other = one + 1; other < moves.size(); ++other)
        {
            if (moves[one]->effects != moves[other]->effects)
            {
                CAPTURE(moves[one]->id);
                CAPTURE(moves[other]->id);
                CHECK(words::moveWords(*moves[one]) !=
                      words::moveWords(*moves[other]));
            }
        }
    }
}

TEST_CASE("The settings' save is the volumes and then the journal, and "
          "reads back as both")
{
    screen::run::Volumes volumes;
    volumes.music = 40;
    const Journal journal{{JournalEntry{"wick_moth", {"bite"}}}};
    const std::string text = screen::run::settingsText(volumes, journal);
    CHECK(text == "effects " + std::to_string(volumes.effects) +
                      "\nmusic 40\nmet wick_moth\nseen wick_moth bite\n");
    CHECK(screen::run::volumesFrom(text) == volumes);
    CHECK(words::journalFrom(text) == journal);

    // A journal that has met nothing saves the volumes alone, as before
    CHECK(screen::run::settingsText(volumes, Journal{}) ==
          screen::run::volumesText(volumes));
}
