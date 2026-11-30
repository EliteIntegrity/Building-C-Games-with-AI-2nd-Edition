// Chapter 28's tests of the Field Journal, as docs/JOURNAL.md says: what it
// notes of a fight's choices, and only what the lamp showed; the journal in
// the settings' save, beside the volumes, and an older save without it;
// what a seen move's tip and the journal's words say; and the journal's
// screen, drawn on the recording canvas.
#include <cstdlib>    // std::abs, for an effect's number in words
#include <regex>      // std::regex, to find a number in words
#include <string>     // std::string, for ids and words
#include <vector>     // std::vector, for events and entries
#include "doctest/doctest.h"
#include "rules/Fight.h"
#include "screen/Pictures.h"
#include "screen/run/JournalScreen.h"
#include "screen/run/Volumes.h"
#include "words/Journal.h"
#include "words/Words.h"
#include "Chapter23Helpers.h"
#include "Chapter28Helpers.h"
#include "DataHelpers.h"
#include "RecordingCanvas.h"

using namespace rules;
using words::Journal;
using words::JournalEntry;

namespace
{

// The real data's catalog
const Catalog& real()
{
    return realData().catalog;
}

// A move of the real data's enemy, which must be there
const MoveDef& moveOf(const std::string& enemy, const std::string& move)
{
    const EnemyDef* def = real().findEnemy(enemy);
    REQUIRE(def != nullptr);
    const MoveDef* found = def->findMove(move);
    REQUIRE(found != nullptr);
    return *found;
}

// Whether the text holds this number as a whole number of its own
bool saysNumber(const std::string& text, int number)
{
    const std::regex alone("(^|[^0-9])" + std::to_string(number) +
                           "($|[^0-9])");
    return std::regex_search(text, alone);
}

// The journal's screen drawn on a fresh recording canvas with every picture
screen::draw::RecordingCanvas drawnJournal(
    const screen::run::JournalScreen& screen, const Journal& journal)
{
    screen::draw::RecordingCanvas canvas;
    screen.draw(canvas, journal);
    return canvas;
}

// The middle of the first text drawn with these words, which must be there
screen::draw::Point labelled(const screen::draw::RecordingCanvas& canvas,
                             const std::string& label)
{
    const std::vector<screen::draw::Call> calls = canvas.callsWithText(label);
    REQUIRE(!calls.empty());
    return middleOf(calls.front().box);
}

// A click at this point on the journal's screen, and what it asks
screen::run::Asked clickAt(screen::run::JournalScreen& screen,
                           const Journal& journal, screen::draw::Point point)
{
    screen.press(point, journal);
    return screen.release(point, journal);
}

}

TEST_CASE("The Field Journal meets every enemy a fight's View shows")
{
    Journal journal;
    CHECK_FALSE(words::hasMet(journal, "pale_crawler"));
    const FightView start = fightAgainst({"drip_bat", "pale_crawler"},
                                         {"pick_swing"}).view();
    CHECK(words::noteFight(journal, FightView{}, {}, start, real()));
    CHECK(journal == Journal{{JournalEntry{"drip_bat", {}},
                              JournalEntry{"pale_crawler", {}}}});
    CHECK(words::hasMet(journal, "drip_bat"));
    CHECK(words::hasMet(journal, "pale_crawler"));
    CHECK_FALSE(words::hasMet(journal, "wick_moth"));

    SUBCASE("Once, and nothing new is nothing noted")
    {
        CHECK_FALSE(words::noteFight(journal, start, {}, start, real()));
        CHECK(journal.entries.size() == 2);
    }
    SUBCASE("An enemy that arrives is met, after those met before")
    {
        FightView after = start;
        after.enemies.push_back(met("wick_moth", Intention{}));
        CHECK(words::noteFight(journal, start, {}, after, real()));
        REQUIRE(journal.entries.size() == 3);
        CHECK(journal.entries.back() == JournalEntry{"wick_moth", {}});
    }
}

TEST_CASE("A move is seen when its enemy makes it in the light that named it")
{
    Journal journal;
    const FightView bright = viewOf(
        {met("pale_crawler", named("bite", MoveKind::Attack, 6))});
    CHECK(words::noteFight(journal, bright, {moved(0, 0)}, bright, real()));
    CHECK(words::hasSeen(journal, "pale_crawler", "bite"));
    CHECK_FALSE(words::hasSeen(journal, "pale_crawler", "hunker"));
    CHECK(journal == Journal{{JournalEntry{"pale_crawler", {"bite"}}}});

    SUBCASE("Not where the Dim showed only its kind, or the Dark nothing")
    {
        Journal dim;
        FightView view = viewOf(
            {met("pale_crawler", unnamed(MoveKind::Attack))});
        view.light = 2;
        view.visibility = Visibility::Dim;
        words::noteFight(dim, view, {moved(0, 0)}, view, real());
        CHECK(dim == Journal{{JournalEntry{"pale_crawler", {}}}});
        view.light = 0;
        view.visibility = Visibility::Dark;
        view.enemies[0].intention = Intention{.acts = true};
        words::noteFight(dim, view, {moved(0, 0)}, view, real());
        CHECK_FALSE(words::hasSeen(dim, "pale_crawler", "bite"));
    }
    SUBCASE("In the Dim too, where the View names the move, as a perk lets it")
    {
        Journal dim;
        FightView view = bright;
        view.light = 2;
        view.visibility = Visibility::Dim;
        words::noteFight(dim, view, {moved(0, 0)}, view, real());
        CHECK(words::hasSeen(dim, "pale_crawler", "bite"));
    }
    SUBCASE("Only the move it made, not another the View named")
    {
        Journal other;
        words::noteFight(other, bright, {moved(0, 1)}, bright, real());
        CHECK_FALSE(words::hasSeen(other, "pale_crawler", "bite"));
        CHECK_FALSE(words::hasSeen(other, "pale_crawler", "hunker"));
    }
    SUBCASE("Each once, in the order first seen")
    {
        FightView hunkers = bright;
        hunkers.enemies[0].intention = named("hunker", MoveKind::Guard, 8);
        CHECK(words::noteFight(journal, hunkers, {moved(0, 1)}, hunkers,
                               real()));
        CHECK_FALSE(words::noteFight(journal, bright, {moved(0, 0)}, bright,
                                     real()));
        CHECK(journal ==
              Journal{{JournalEntry{"pale_crawler", {"bite", "hunker"}}}});
    }
}

TEST_CASE("A real fight's choices note what the caver saw")
{
    Fight fight = fightAgainst({"pale_crawler"},
                               {"brace", "brace", "brace", "brace", "brace"});
    Journal journal;
    words::noteFight(journal, FightView{}, {}, fight.view(), real());
    const FightView before = fight.view();
    REQUIRE(before.enemies[0].intention.move == "bite");
    const std::vector<Event> events = made(fight, Choice::endTurn());
    CHECK(words::noteFight(journal, before, events, fight.view(), real()));
    CHECK(journal == Journal{{JournalEntry{"pale_crawler", {"bite"}}}});
}

TEST_CASE("The journal is kept as lines after the volumes in the settings")
{
    const Journal journal{{JournalEntry{"pale_crawler", {"bite", "hunker"}},
                           JournalEntry{"drip_bat", {}}}};
    const std::string text = words::journalText(journal);
    CHECK(text == "met pale_crawler\nseen pale_crawler bite\n"
                  "seen pale_crawler hunker\nmet drip_bat\n");
    CHECK(words::journalText(Journal{}) == "");
    CHECK(words::journalFrom(text) == journal);

    SUBCASE("Beside the volumes, which read as they did")
    {
        screen::run::Volumes volumes;
        volumes.effects = 30;
        volumes.music = 70;
        const std::string settings = screen::run::volumesText(volumes) + text;
        CHECK(screen::run::volumesFrom(settings) == volumes);
        CHECK(words::journalFrom(settings) == journal);
    }
    SUBCASE("A save from before the journal holds none")
    {
        CHECK(words::journalFrom("effects 80\nmusic 60\n") == Journal{});
        CHECK(words::journalFrom("") == Journal{});
    }
    SUBCASE("A seen line makes its entry, and every line counts once")
    {
        CHECK(words::journalFrom("seen wick_moth bite\n") ==
              Journal{{JournalEntry{"wick_moth", {"bite"}}}});
        CHECK(words::journalFrom("met wick_moth\nseen wick_moth bite\n"
                                 "seen wick_moth bite\nmet wick_moth\n"
                                 "met pale_crawler\n") ==
              Journal{{JournalEntry{"wick_moth", {"bite"}},
                       JournalEntry{"pale_crawler", {}}}});
    }
    SUBCASE("A line that's neither is passed by")
    {
        CHECK(words::journalFrom("met\nmet a b\nseen a\nseen a b c\n"
                                 "metpale_crawler\nmet drip_bat\r\n") ==
              Journal{{JournalEntry{"drip_bat", {}}}});
    }
    SUBCASE("An id the catalog no longer has is kept, and written back")
    {
        const Journal old{{JournalEntry{"gone_beast", {"gone_move"}}}};
        CHECK(words::journalFrom(words::journalText(old)) == old);
    }
}

TEST_CASE("A move's words say every number its effects hold")
{
    for (const auto& [id, enemy] : real().enemies)
    {
        for (const MoveDef& move : enemy.moves)
        {
            CAPTURE(id);
            CAPTURE(move.id);
            const std::string said = words::moveWords(move);
            REQUIRE(!said.empty());
            CHECK(said.back() == '.');
            for (const Effect& effect : move.effects)
            {
                if (effect.amount != 0)
                {
                    CHECK(saysNumber(said, std::abs(effect.amount)));
                }
                if (effect.times > 1)
                {
                    CHECK(saysNumber(said, effect.times));
                }
            }
        }
    }
    CHECK(words::moveWords(moveOf("pale_crawler", "bite")) !=
          words::moveWords(moveOf("pale_crawler", "hunker")));
}

TEST_CASE("A move's tip says what it does once the journal has seen it")
{
    const FightView view = viewOf(
        {met("pale_crawler", named("bite", MoveKind::Attack, 6))});
    const std::string does = words::moveWords(moveOf("pale_crawler", "bite"));
    REQUIRE(!does.empty());
    const std::string unseen =
        words::intentionWords(view, 0, real(), Journal{});
    CHECK(unseen.find(does) == std::string::npos);
    const Journal seen{{JournalEntry{"pale_crawler", {"bite"}}}};
    CHECK(words::intentionWords(view, 0, real(), seen) ==
          unseen + " " + does);

    SUBCASE("Never where the lamp hides which move it is")
    {
        FightView dim = viewOf(
            {met("pale_crawler", unnamed(MoveKind::Attack))});
        dim.light = 2;
        dim.visibility = Visibility::Dim;
        CHECK(words::intentionWords(dim, 0, real(), seen) ==
              words::intentionWords(dim, 0, real(), Journal{}));
    }
}

TEST_CASE("The journal's screen shows each enemy met, and the moves seen")
{
    screen::run::JournalScreen screen(real());
    screen.reset();
    SUBCASE("With nothing met, it says so")
    {
        // From the look survey, it may be wrapped to a size a phone can
        // read, so it's found whole in the lines drawn, as a move's words are
        const auto canvas = drawnJournal(screen, Journal{});
        CHECK(drawnText(canvas).find(screen::run::NOTHING_MET) !=
              std::string::npos);
        CHECK(!canvas.callsWithText(screen::run::JOURNAL_BACK).empty());
    }
    const Journal journal{{JournalEntry{"pale_crawler", {"bite"}},
                           JournalEntry{"drip_bat", {}}}};
    const auto first = drawnJournal(screen, journal);
    const std::string text = drawnText(first);
    CHECK(screen.page() == 0);
    CHECK(text.find("Pale Crawler") != std::string::npos);
    CHECK(!first.callsOfPicture(screen::enemyPicture("pale_crawler")).empty());
    CHECK(text.find("Bite: " +
                    words::moveWords(moveOf("pale_crawler", "bite"))) !=
          std::string::npos);
    CHECK(text.find("Hunker") == std::string::npos);
    CHECK(text.find("Wick Moth") == std::string::npos);

    // From the look survey, the list at the side names each enemy met, so
    // the Drip Bat's name is there once, but its page isn't shown
    CHECK(first.callsWithText("Drip Bat").size() == 1);
    CHECK(first.callsOfPicture(screen::enemyPicture("drip_bat")).empty());

    SUBCASE("Next turns to the next entry, and Previous back")
    {
        const auto next = labelled(first, screen::run::JOURNAL_NEXT);
        CHECK(clickAt(screen, journal, next).kind ==
              screen::run::Asked::Kind::Nothing);
        CHECK(screen.page() == 1);
        const auto second = drawnJournal(screen, journal);
        CHECK(drawnText(second).find("Drip Bat") != std::string::npos);
        CHECK(second.callsWithText("Pale Crawler").size() == 1);
        CHECK(drawnText(second).find("Bite") == std::string::npos);
        CHECK(second.callsOfPicture(screen::enemyPicture("pale_crawler"))
                  .empty());
        CHECK(!second.callsOfPicture(screen::enemyPicture("drip_bat")).empty());
        clickAt(screen, journal, labelled(second, screen::run::JOURNAL_NEXT));
        CHECK(screen.page() == 1);
        clickAt(screen, journal,
                labelled(second, screen::run::JOURNAL_PREVIOUS));
        CHECK(screen.page() == 0);
    }
    SUBCASE("Back, and Escape, ask for the title")
    {
        const auto back = labelled(first, screen::run::JOURNAL_BACK);
        CHECK(clickAt(screen, journal, back).kind ==
              screen::run::Asked::Kind::Title);
        CHECK(screen.escape().kind == screen::run::Asked::Kind::Title);
    }
}
