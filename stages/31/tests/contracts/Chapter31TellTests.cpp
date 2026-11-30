// Chapter 31's tests of what a player is told of the supplies, as
// docs/WORDS.md says under "The Supplies": their words, the reward's Pack
// buttons and line, a card packed on the map and its cue, the card
// table's mark on a supply, and the runner's show.
#include <cstdint>   // std::uint32_t, for seeds
#include <cstdlib>   // std::abs, for how far apart two things are drawn
#include <string>    // std::string, for words and records
#include <vector>    // std::vector, for packs, calls and lines
#include "doctest/doctest.h"
#include "bot/Bot.h"
#include "rules/Run.h"
#include "screen/EventCue.h"
#include "screen/run/MapScreen.h"
#include "screen/run/PlaceScreens.h"
#include "screen/table/CardTable.h"
#include "sound/Cues.h"
#include "words/Words.h"
#include "Chapter16Helpers.h"
#include "Chapter23Helpers.h"
#include "Chapter28Helpers.h"
#include "Chapter31Helpers.h"
#include "DataHelpers.h"
#include "RecordingCanvas.h"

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

// A run's View with this pack, and nothing else of note
RunView packed(const std::vector<std::string>& pack)
{
    RunView view;
    view.pack = pack;
    return view;
}

// The reward's screen, or the map's, drawn fresh as the run is now
template <typename Screen>
RecordingCanvas drawnOn(Screen& screen, const Run& run)
{
    screen.reset();
    RecordingCanvas canvas;
    screen.draw(canvas, run);
    return canvas;
}

// The card table drawn fresh, on a table that hasn't seen the fight, so it
// shows the fight as it is, with nothing to play out
RecordingCanvas tableOf(const Fight& fight)
{
    screen::table::CardTable table(real());
    table.reset();
    return drawnTable(table, fight);
}

// A fight of the real data against the Pale Crawler, with this deck drawn in
// its order and Lamp Oil as its one supply
Fight suppliedAgainstCrawler(const std::vector<std::string>& deck)
{
    FightSetup setup = setupWith(deck, {"pale_crawler"});
    setup.supplies = {"lamp_oil"};
    REQUIRE(checkSetup(real(), setup) == "");
    return Fight(real(), setup);
}

// Whether the text has a line that starts with this and holds that
bool hasLine(const std::string& text, const std::string& start,
             const std::string& holding)
{
    std::size_t from = 0;
    while (from < text.size())
    {
        const std::size_t end = text.find('\n', from);
        const std::string line = text.substr(
            from, end == std::string::npos ? std::string::npos : end - from);
        if (line.rfind(start, 0) == 0 &&
            line.find(holding) != std::string::npos)
        {
            return true;
        }
        from = end == std::string::npos ? text.size() : end + 1;
    }
    return false;
}

// A run of the real data played by the bot, from the first seed from 1
// that reaches one, to an offer that holds a Used-up card
Run atRealOffer()
{
    for (std::uint32_t seed = 1; seed <= 40; ++seed)
    {
        Run run(real(), runSetup(seed));
        for (int step = 0; step < 3000; ++step)
        {
            const RunPhase phase = run.state().phase;
            if (phase == RunPhase::Won || phase == RunPhase::Lost)
            {
                break;
            }
            if (phase == RunPhase::Reward)
            {
                for (const std::string& id : run.state().offer)
                {
                    if (real().findCard(id)->usedUp)
                    {
                        return run;
                    }
                }
            }
            const std::vector<Choice> legal = run.allowed();
            REQUIRE(!legal.empty());
            REQUIRE(run.apply(
                phase == RunPhase::Fight
                    ? bot::chooseInFight(run.fight()->view(), legal, real())
                    : bot::chooseInRun(run.view(), legal, real())));
        }
    }
    FAIL("No run of seeds 1 to 40 reached an offer with a Used-up card");
    return Run(real(), runSetup(1));
}

// Plays the run on with the bot, which must be on its way, until its next
// fight has started, and is still going
void toNextFight(Run& run)
{
    for (int step = 0; step < 100; ++step)
    {
        if (run.state().phase == RunPhase::Fight)
        {
            REQUIRE_FALSE(run.fight()->view().over);
            return;
        }
        const std::vector<Choice> legal = run.allowed();
        REQUIRE(!legal.empty());
        REQUIRE(run.apply(bot::chooseInRun(run.view(), legal, real())));
    }
    FAIL("The run reached no fight in 100 choices");
}

}

TEST_CASE("The supplies' words, exactly")
{
    CHECK(std::string(words::PACK) == "Pack");
    CHECK(std::string(words::SUPPLY) == "Supply");
    CHECK(words::packWords(packed({}), real()) ==
          "Your pack is empty. It holds 2.");
    CHECK(words::packWords(packed({"lamp_oil"}), real()) ==
          "In your pack: Lamp Oil. Room for 1 more.");
    CHECK(words::packWords(packed({"lamp_oil", "flare"}), real()) ==
          "In your pack: Lamp Oil and Flare. It's full.");
    CHECK(words::packWords(packed({"flare", "flare"}), real()) ==
          "In your pack: Flare and Flare. It's full.");
    CHECK(words::packingWords() ==
          "A Used-up card can go in your pack instead: it's in your hand as "
          "every fight starts, until you play it, once.");

    Event packedOil{EventKind::CardPacked};
    packedOil.id = "lamp_oil";
    CHECK(words::packedWords(packedOil, real()) ==
          "Lamp Oil goes in your pack.");
    Event gained{EventKind::CardGained};
    gained.id = "lamp_oil";
    CHECK(words::packedWords(gained, real()) == "");
}

TEST_CASE("The cards offered have Pack under each that can be packed")
{
    Run run = atFirstOffer();
    const std::vector<std::string> offer = run.view().offer;
    screen::run::RewardScreen screen(suppliesCatalog());
    const RecordingCanvas canvas = drawnOn(screen, run);

    // A Pack button under Lamp Oil's face and under Flare's, nearer each
    // than any other card offered, and none under Long Pick's
    std::vector<Call> names;
    for (const std::string& id : offer)
    {
        const std::vector<Call> named =
            canvas.callsWithText(words::cardName(id, suppliesCatalog()));
        REQUIRE(!named.empty());
        names.push_back(named.front());
    }
    const std::vector<Call> packs = canvas.callsWithText(words::PACK);
    REQUIRE(packs.size() == 2);
    std::vector<int> under;
    for (const Call& pack : packs)
    {
        const int x = middleOf(pack.box).x;
        int nearest = 0;
        for (int place = 1; place < 3; ++place)
        {
            if (std::abs(middleOf(names[place].box).x - x) <
                std::abs(middleOf(names[nearest].box).x - x))
            {
                nearest = place;
            }
        }
        CHECK(middleOf(pack.box).y > middleOf(names[nearest].box).y);
        under.push_back(nearest);
    }
    CHECK(under[0] != under[1]);
    for (const int place : under)
    {
        CHECK(offer[static_cast<std::size_t>(place)] != "long_pick");
    }

    // A click on one asks to pack its card
    for (std::size_t one = 0; one < packs.size(); ++one)
    {
        screen.reset();
        const screen::draw::Point at = middleOf(packs[one].box);
        screen.press(at, run);
        const screen::run::Asked asked = screen.release(at, run);
        CHECK(asked.kind == screen::run::Asked::Kind::Choose);
        CHECK(asked.choice == Choice::packCard(under[one]));
    }

    // and under the cards, what the pack holds and what packing does
    REQUIRE(!words::packingWords().empty());
    CHECK(drawnText(canvas).find(words::packWords(run.view(),
                                                  suppliesCatalog()) +
                                 " " + words::packingWords()) !=
          std::string::npos);
}

TEST_CASE("A full pack has no Pack button, and the offer says it's full")
{
    const Run run = atFirstOffer({"lamp_oil", "flare"});
    screen::run::RewardScreen screen(suppliesCatalog());
    const RecordingCanvas canvas = drawnOn(screen, run);
    CHECK(canvas.callsWithText(words::PACK).empty());
    REQUIRE(!words::packingWords().empty());
    CHECK(drawnText(canvas).find(
              "In your pack: Lamp Oil and Flare. It's full. " +
              words::packingWords()) != std::string::npos);
}

TEST_CASE("A card packed is said on the map, as a card taken is")
{
    Run run = atFirstOffer();
    choose(run, Choice::packCard(placeOf(run.state().offer, "flare")));
    REQUIRE(run.state().phase == RunPhase::Map);
    screen::run::MapScreen screen(suppliesCatalog());
    const RecordingCanvas canvas = drawnOn(screen, run);
    Event flare{EventKind::CardPacked};
    flare.id = "flare";
    const std::string said = words::packedWords(flare, suppliesCatalog());
    REQUIRE(!said.empty());
    CHECK(drawnText(canvas).find(said) != std::string::npos);
}

TEST_CASE("A card packed plays the cue a card taken plays, and no other")
{
    Event gained{EventKind::CardGained};
    gained.id = "lamp_oil";
    Event packedOil{EventKind::CardPacked};
    packedOil.id = "lamp_oil";
    CHECK(screen::eventCue(gained, real()) == sound::Cue::RunCardGained);
    CHECK(screen::eventCue(packedOil, real()) == sound::Cue::RunCardGained);

    // and so does one a run makes
    Run run = atFirstOffer();
    const std::vector<Event> made =
        choose(run, Choice::packCard(placeOf(run.state().offer, "flare")));
    REQUIRE(made.size() == 1);
    CHECK(screen::eventCue(made[0], suppliesCatalog()) ==
          sound::Cue::RunCardGained);
}

TEST_CASE("The card table marks each supply in the hand, and nothing else")
{
    // Lamp Oil, a supply, with Flare and Braces drawn from the deck: one
    // mark, on Lamp Oil's face, turned with it, and not on Flare's
    const Fight one = suppliedAgainstCrawler(
        {"flare", "brace", "brace", "brace", "brace", "brace"});
    REQUIRE(one.view().supplies.size() == 1);
    const RecordingCanvas drawn = tableOf(one);
    const std::vector<Call> marks = drawn.callsWithText(words::SUPPLY);
    REQUIRE(marks.size() == 1);
    const std::vector<Call> oil = drawn.callsWithText("Lamp Oil");
    const std::vector<Call> flare = drawn.callsWithText("Flare");
    REQUIRE(oil.size() == 1);
    REQUIRE(flare.size() == 1);
    CHECK(!marks[0].turns.empty());
    CHECK(marks[0].turns == oil[0].turns);
    CHECK(marks[0].turns != flare[0].turns);

    // With a Lamp Oil drawn from the deck beside it, still one mark
    Fight two = suppliedAgainstCrawler(
        {"lamp_oil", "brace", "brace", "brace", "brace", "brace"});
    REQUIRE(tableOf(two).callsWithText("Lamp Oil").size() == 2);
    CHECK(tableOf(two).callsWithText(words::SUPPLY).size() == 1);

    // Once the supply is played, none, though the Lamp Oil drawn is there
    REQUIRE(two.apply(Choice::play(0, NO_TARGET)));
    REQUIRE(two.view().hand.size() == 5);
    CHECK(tableOf(two).callsWithText("Lamp Oil").size() == 1);
    CHECK(tableOf(two).callsWithText(words::SUPPLY).empty());
}

TEST_CASE("The runner's show names the pack, a card packed, and a supply")
{
    Run run = atRealOffer();
    const RunView view = run.view();
    REQUIRE(!words::packingWords().empty());
    const std::string offered = shown(run.record().toText(), "31-offer");
    CHECK(offered.find(words::packWords(view, real())) != std::string::npos);
    CHECK(offered.find(words::packingWords()) != std::string::npos);
    int packable = -1;
    for (int place = 0; place < static_cast<int>(view.offer.size()); ++place)
    {
        const std::string& id = view.offer[static_cast<std::size_t>(place)];
        const std::string line = "  pack " + std::to_string(place);
        CAPTURE(id);
        if (real().findCard(id)->usedUp)
        {
            CHECK(hasLine(offered, line,
                          "Pack " + words::cardName(id, real()) + "."));
            packable = place;
        }
        else
        {
            CHECK_FALSE(hasLine(offered, line, ""));
        }
    }
    REQUIRE(packable >= 0);

    // Packed, the show says so, and what the pack now holds
    const std::vector<Event> made = choose(run, Choice::packCard(packable));
    REQUIRE(!made.empty());
    const std::string after = shown(run.record().toText(), "31-packed");
    REQUIRE(run.view().pack.size() == 1);
    CHECK(after.find(words::packWords(run.view(), real())) !=
          std::string::npos);
    CHECK(after.find(words::packedWords(made.back(), real())) !=
          std::string::npos);
    CHECK(!words::packedWords(made.back(), real()).empty());

    // In the next fight, the supply's line in the hand, the first, says
    // it's a supply, and no other line does
    const std::string id = made.back().id;
    toNextFight(run);
    REQUIRE(run.fight()->view().supplies.size() == 1);
    std::string fight = shown(run.record().toText(), "31-fight");
    std::erase(fight, '\r');
    const std::string mark = std::string(" ") + words::SUPPLY + ".\n";
    CHECK(fight.find("\n  0  " + words::cardWords(id, real()) + mark) !=
          std::string::npos);
    std::size_t marks = 0;
    for (std::size_t at = fight.find(mark); at != std::string::npos;
         at = fight.find(mark, at + 1))
    {
        ++marks;
    }
    CHECK(marks == 1);
}
