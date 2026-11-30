// The words builder's own tests of what a player is told, from Chapter 28,
// beside the contract's in contracts/Chapter28TellTests.cpp: the Light's
// changes, in the rules and in words, and on the card table as each plays
// out; the bands beside the Light, the one it's in lit; the table's tips
// said with the Field Journal it's handed; and a camp's mend, in words and
// whole on the camp's deck, as docs/WORDS.md says; and from Part 5's
// review, why taking no card can be right and a discovery's mend, said
// alike on their screens and in the runner's show.
#include <cstddef>   // std::size_t, for places in the deck and the calls
#include <optional>  // std::optional, for a record a run reached
#include <string>    // std::string, for words and ids
#include <vector>    // std::vector, for decks, events and calls
#include "doctest/doctest.h"
#include "rules/Fight.h"
#include "rules/Run.h"
#include "screen/Palette.h"
#include "screen/run/PlaceScreens.h"
#include "screen/table/CardTable.h"
#include "words/Journal.h"
#include "words/Words.h"
#include "../contracts/Chapter16Helpers.h"
#include "../contracts/Chapter26Helpers.h"
#include "../contracts/Chapter23Helpers.h"
#include "../contracts/Chapter28Helpers.h"
#include "../contracts/DataHelpers.h"
#include "../contracts/RecordingCanvas.h"
#include "ShowHelpers.h"

using namespace rules;
using screen::draw::Call;
using screen::draw::RecordingCanvas;

namespace
{

// The real data's catalog
const Catalog& real()
{
    return realData().catalog;
}

// What changed the Light, as a line for a check: its size, by and id
std::vector<std::string> sourcesOf(const std::vector<Event>& events)
{
    std::vector<std::string> sources;
    for (const Event& event : lightChanges(events))
    {
        sources.push_back(std::to_string(event.amount) + " by " +
                          std::to_string(event.by) + " id " + event.id);
    }
    return sources;
}

// The text calls a canvas made with exactly these words
std::vector<Call> textsSaying(const RecordingCanvas& canvas,
                              const std::string& words)
{
    return canvas.callsWithText(words);
}

// Whether the canvas drew these words, in this color, once at least
bool drewIn(const RecordingCanvas& canvas, const std::string& words,
            screen::draw::Color color)
{
    for (const Call& call : textsSaying(canvas, words))
    {
        if (call.color == color)
        {
            return true;
        }
    }
    return false;
}

// Whether a canvas drew these words anywhere among its texts, wrapped or
// not, as Chapter28Helpers' drawnText() joins them
bool showsWhole(const RecordingCanvas& canvas, const std::string& words)
{
    return drawnText(canvas).find(words) != std::string::npos;
}

}

TEST_CASE("A card that sets the Light says it changed it, as one that "
          "changes it does, and an enemy's move that sets it does too")
{
    Fight dark = fightAgainst({"pale_crawler"},
                              {"embrace_the_dark", "brace", "brace", "brace",
                               "brace", "brace", "brace"});
    CHECK(sourcesOf(made(dark, Choice::play(0, NO_TARGET))) ==
          std::vector<std::string>{"-6 by -1 id embrace_the_dark"});
    // The Gas Pocket bursts in its fourth turn, as the lamp has burned
    // down from 6 to 3
    Fight gas = fightAgainst({"gas_pocket"},
                             {"brace", "brace", "brace", "brace", "brace",
                              "brace"});
    std::vector<std::string> turns;
    for (int turn = 0; turn < 4 && !gas.view().over; ++turn)
    {
        for (const std::string& source :
             sourcesOf(made(gas, Choice::endTurn())))
        {
            turns.push_back(source);
        }
    }
    CHECK(turns == std::vector<std::string>{"-1 by -1 id ", "-1 by -1 id ",
                                            "-1 by -1 id ",
                                            "-3 by 0 id burst"});
}

TEST_CASE("What changed the Light names the hero's find before a card of "
          "its id, says each size, and names a The once")
{
    Catalog both = real();
    CardDef card = *both.findCard("trim_the_wick");
    card.id = "spare_wick";
    card.name = "Spare Wick Card";
    both.cards["spare_wick"] = card;
    const FightView with = fightAgainst({"pale_crawler"}, {"brace"},
                                        {"spare_wick"}).view();
    const FightView without =
        fightAgainst({"unlit"}, {"brace"}).view();
    Event find{EventKind::LightChanged, HERO, 2};
    find.id = "spare_wick";
    CHECK(words::lightChangeWords(find, with, both) ==
          "Spare Wick raises the Light by 2.");
    CHECK(words::lightChangeWords(find, without, both) ==
          "Spare Wick Card raises the Light by 2.");

    Event burn{EventKind::LightChanged, HERO, -2};
    CHECK(words::lightChangeWords(burn, with, real()) ==
          "The lamp burns down by 2, as your turn starts.");
    Event out{EventKind::LightChanged, HERO, -6};
    out.id = "lights_out";
    CHECK(words::lightChangeWords(out, with, real()) ==
          "Lights Out lowers the Light by 6.");
    Event smother{EventKind::LightChanged, HERO, -6};
    smother.by = 0;
    smother.id = "smother";
    CHECK(words::lightChangeWords(smother, without, real()) ==
          "The Unlit's Smother lowers the Light by 6.");
}

TEST_CASE("The lamp's tip says where the bands begin in every band")
{
    for (const int light : {0, 2, 6})
    {
        CAPTURE(light);
        const FightView view =
            fightAgainst({"pale_crawler"}, {"brace"}, {}, light).view();
        const std::string tip = words::lightWords(view);
        const std::string start = "Light " + std::to_string(light) + ". " +
                                  words::bandWords() + " In the ";
        CHECK(tip.rfind(start, 0) == 0);
    }
}

TEST_CASE("A mend's words are its mended form's face, for every card that "
          "has one, and none for any other")
{
    for (const auto& [id, card] : real().cards)
    {
        CAPTURE(id);
        CHECK(words::mendWords(id, real()) ==
              (card.mended.empty()
                   ? ""
                   : "Mend " + card.name + " into " +
                         words::cardWords(card.mended, real())));
    }
    CHECK(words::mendWords("no_such_card", real()) == "");
}

TEST_CASE("The card table lights the band the Light is in, and dims the "
          "others")
{
    const Visibility bands[] = {Visibility::Bright, Visibility::Dim,
                                Visibility::Dark};
    for (const int light : {6, 2, 0})
    {
        CAPTURE(light);
        screen::table::CardTable table(real());
        table.reset();
        const Fight fight =
            fightAgainst({"pale_crawler"}, {"brace"}, {}, light);
        const RecordingCanvas canvas = drawnTable(table, fight);
        const Visibility in = fight.view().visibility;
        for (const Visibility band : bands)
        {
            const std::string label = words::bandLabel(band);
            CAPTURE(label);
            CHECK(textsSaying(canvas, label).size() == 1);
            CHECK(drewIn(canvas, label,
                         band == in ? screen::LIGHT : screen::DIM));
        }
    }
}

TEST_CASE("The card table says what changed the Light as its beat plays, "
          "and not once it's played out")
{
    const Fight before = fightAgainst({"pale_crawler"},
                                      {"trim_the_wick", "brace", "brace",
                                       "brace", "brace", "brace"});
    Fight fight = before;
    screen::table::CardTable table(real());
    table.reset();
    drawnTable(table, fight);
    const std::vector<Event> events = made(fight, Choice::play(0, NO_TARGET));
    const std::vector<Event> changes = lightChanges(events);
    REQUIRE(changes.size() == 1);
    const std::string words =
        words::lightChangeWords(changes[0], fight.view(), real());
    REQUIRE(words == "Trim the Wick raises the Light by 1.");

    // Somewhere in the playing out, the words are beside the Light, as
    // its tip would be, and once it's done, they've gone
    bool said = false;
    screen::table::Ms now = START;
    for (; now < START + 5000 && (now == START || table.playing());
         now += 10)
    {
        const bool shown = showsWhole(drawnTable(table, fight, now), words);
        said = said || shown;
    }
    CHECK(said);
    CHECK_FALSE(table.playing());
    CHECK_FALSE(showsWhole(drawnTable(table, fight, now + 1000), words));
}

TEST_CASE("The card table keeps what changed the Light up until the next "
          "change, or the end of the playing out")
{
    // At the turn's end the Wick Moth's Bite lowers the Light, and then the
    // lamp burns down as the next turn starts, each with words of its own
    Fight fight = fightAgainst({"wick_moth"},
                               {"brace", "brace", "brace", "brace", "brace",
                                "brace"});
    screen::table::CardTable table(real());
    table.reset();
    drawnTable(table, fight);
    const std::vector<Event> changes =
        lightChanges(made(fight, Choice::endTurn()));
    std::vector<std::string> said;
    for (const Event& change : changes)
    {
        said.push_back(words::lightChangeWords(change, fight.view(), real()));
    }
    REQUIRE(said.size() >= 2);
    REQUIRE(said.front() != said.back());

    // Frame by frame, the latest change's words that show: none before the
    // first comes, then each in turn, never none again while it plays out,
    // and the last's still there as the playing out ends, and then gone
    int latest = -1;
    std::vector<bool> shown(said.size(), false);
    screen::table::Ms now = START;
    for (; now < START + 10000; now += 10)
    {
        const RecordingCanvas canvas = drawnTable(table, fight, now);
        if (!table.playing())
        {
            CHECK_FALSE(showsWhole(canvas, said.back()));
            break;
        }
        int showing = -1;
        for (std::size_t at = 0; at < said.size(); ++at)
        {
            if (showsWhole(canvas, said[at]))
            {
                showing = static_cast<int>(at);
                shown[at] = true;
            }
        }
        CAPTURE(now);
        CHECK(showing >= latest);
        latest = showing;
    }
    CHECK_FALSE(table.playing());
    CHECK(shown.front());
    CHECK(latest == static_cast<int>(said.size()) - 1);
}

TEST_CASE("The card table's intentions are said with the Field Journal "
          "it's handed")
{
    // Every move of the Pale Crawler's seen, so whichever it means to make,
    // its tip ends with what it does, once the journal's builder's words
    // are in, and the table's tip is the words part's with that journal
    const Fight fight = crawlerFight();
    const EnemyDef* crawler = real().findEnemy("pale_crawler");
    REQUIRE(crawler != nullptr);
    words::JournalEntry entry{"pale_crawler", {}};
    for (const MoveDef& move : crawler->moves)
    {
        entry.moves.push_back(move.id);
    }
    const words::Journal seen{{entry}};
    screen::table::CardTable table(real());
    table.reset();
    table.keepJournal(seen);
    table.point(explainedAt(fight, screen::table::Tip::Kind::Intention),
                fight, START);
    const std::string tip =
        words::intentionWords(fight.view(), 0, real(), seen);
    CHECK(showsWhole(drawnTable(table, fight), tip));
}

TEST_CASE("The camp's deck shows every card that can be mended as what it "
          "becomes, its name and its text whole")
{
    RunSetup setup = runSetupWith(lineMap({PlaceKind::Camp}));
    setup.deck.clear();
    for (const auto& [id, card] : real().cards)
    {
        if (!card.mended.empty())
        {
            setup.deck.push_back(id);
        }
    }
    REQUIRE(setup.deck.size() >
            2 * static_cast<std::size_t>(
                    screen::run::DeckPicker::PAIRS_A_PAGE));
    Run run(real(), setup);
    REQUIRE(run.apply(Choice::path(BOSS_COLUMN)));
    REQUIRE(run.state().phase == RunPhase::Camp);
    screen::run::CampScreen screen(real(), realData().tuning.run);
    screen.reset();
    const auto click = [&screen, &run](const std::string& label)
    {
        RecordingCanvas canvas;
        screen.draw(canvas, run);
        const std::vector<Call> calls = canvas.callsWithText(label);
        REQUIRE(!calls.empty());
        screen.press(middleOf(calls.front().box), run);
        screen.release(middleOf(calls.front().box), run);
    };
    click("Mend a Card");
    const auto page = static_cast<std::size_t>(
        screen::run::DeckPicker::PAIRS_A_PAGE);
    for (std::size_t first = 0; first < setup.deck.size(); first += page)
    {
        if (first > 0)
        {
            click("More Cards");
        }
        RecordingCanvas canvas;
        screen.draw(canvas, run);
        for (std::size_t at = first;
             at < first + page && at < setup.deck.size(); ++at)
        {
            const CardDef* mended =
                real().findCard(real().findCard(setup.deck[at])->mended);
            REQUIRE(mended != nullptr);
            CAPTURE(setup.deck[at]);
            CHECK(showsWhole(canvas, mended->name));
            CHECK(showsWhole(canvas, mended->text));
        }
    }
}

TEST_CASE("Why taking no card can be right is the words part's, said alike "
          "on the reward's screen and in the show")
{
    // Part 5's review: the screen and the show had a copy each
    const std::string why = words::skipWords();
    CHECK(why == "Your deck has no limit, but a smaller deck draws its best "
                 "cards more often, so taking none can be the better "
                 "choice.");
    const Catalog catalog = chapter16Catalog();
    Run run(catalog, runSetupWith(lineMap()));
    REQUIRE(run.apply(Choice::path(BOSS_COLUMN)));
    REQUIRE(run.apply(Choice::play(0, 0)));
    REQUIRE(run.state().phase == RunPhase::Reward);
    screen::run::RewardScreen screen(catalog);
    RecordingCanvas canvas;
    screen.draw(canvas, run);
    CHECK(showsWhole(canvas, why));

    const std::optional<Record> reward = firstWhere(
        [](const Run& at) { return at.view().phase == RunPhase::Reward; });
    REQUIRE(reward.has_value());
    const Shown shown = runShow(*reward, "told_reward");
    CHECK(hasLine(shown.text, "Choose a card for your deck, or none. " + why));
}

TEST_CASE("A discovery's mend says what it makes of the card, in the show "
          "as on its screen")
{
    // Part 5's review: at Still Water, the screen shows each card beside
    // what it becomes, so the show's option says it too, for the same
    // choice, the first card in the deck
    const std::optional<Record> found = firstWhere(
        [](const Run& at)
        {
            return at.view().phase == RunPhase::Discovery &&
                   at.view().discovery == "still_water";
        });
    REQUIRE(found.has_value());
    const Run run = replayed(*found);
    const std::string first = run.view().deck.front();
    const std::string mend = words::mendWords(first, real());
    REQUIRE_FALSE(mend.empty());
    REQUIRE(run.canApply(Choice::option(0, 0)));

    screen::run::DiscoveryScreen screen(real());
    screen.reset();
    RecordingCanvas closed;
    screen.draw(closed, run);
    const std::vector<Call> option =
        closed.callsWithText(real().discoveries.at("still_water")
                                 .options[0]
                                 .text);
    REQUIRE_FALSE(option.empty());
    screen.press(middleOf(option.front().box), run);
    screen.release(middleOf(option.front().box), run);
    RecordingCanvas open;
    screen.draw(open, run);
    const CardDef* mended = real().findCard(real().findCard(first)->mended);
    REQUIRE(mended != nullptr);
    CHECK(showsWhole(open, mended->name));
    CHECK(showsWhole(open, mended->text));

    const Shown shown = runShow(*found, "told_still_water");
    bool said = false;
    for (const std::string& line : linesOf(shown.text))
    {
        said = said || (trimmed(line).rfind("option 0 0 ", 0) == 0 &&
                        line.find("Take option 0. " + mend) !=
                            std::string::npos);
    }
    CAPTURE(shown.text);
    CHECK(said);
}
