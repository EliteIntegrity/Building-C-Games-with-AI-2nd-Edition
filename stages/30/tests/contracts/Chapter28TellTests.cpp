// Chapter 28's tests of what a player is told, as docs/WORDS.md says: what
// changed the Light and why, in the rules' events, their words, the fight's
// log and the runner's show; where the lamp's bands begin, beside the Light;
// what a camp's mend makes of a card; and the words part, which the screens
// and the show both use, and which uses no front.
#include <string>     // std::string, for words
#include <vector>     // std::vector, for events and entries
#include "doctest/doctest.h"
#include "rules/Fight.h"
#include "rules/Run.h"
#include "screen/LogText.h"
#include "screen/run/PlaceScreens.h"
#include "screen/table/CardTable.h"
#include "words/Words.h"
#include "Chapter23Helpers.h"
#include "Chapter25Helpers.h"
#include "Chapter28Helpers.h"
#include "DataHelpers.h"
#include "RecordingCanvas.h"

using namespace rules;

namespace
{

// The real data's catalog
const Catalog& real()
{
    return realData().catalog;
}

// What changed the Light, by who and with what, as a line for a check
std::string sourceOf(const Event& event)
{
    return std::to_string(event.amount) + " by " + std::to_string(event.by) +
           " id " + event.id;
}

// The sources of these LightChanged events, as sourceOf() writes them
std::vector<std::string> sourcesOf(const std::vector<Event>& events)
{
    std::vector<std::string> sources;
    for (const Event& event : lightChanges(events))
    {
        sources.push_back(sourceOf(event));
    }
    return sources;
}

// Whether a list of lines has this one
bool holds(const std::vector<std::string>& lines, const std::string& line)
{
    for (const std::string& had : lines)
    {
        if (had == line)
        {
            return true;
        }
    }
    return false;
}

// The include check, tests/CheckIncludes.cmake, run on a small tree with
// this file at this path, and the headers it may name
Checked checkWordsIncludes(const std::string& name, const std::string& path,
                           const std::string& file)
{
    const std::string tree = freshFolder(name);
    for (const char* header : {"View.h", "RunView.h", "Event.h", "Catalog.h",
                               "Fight.h", "Run.h", "Amounts.h"})
    {
        writeFile(tree, std::string("src/rules/") + header,
                  "// A header of the rules\n#pragma once\n");
    }
    writeFile(tree, "src/words/Words.h", "// The words\n#pragma once\n");
    writeFile(tree, path, file);
    return runCheck(INCLUDE_CHECK, {"ROOT=" + tree}, tree + ".said.txt");
}

}

TEST_CASE("Every LightChanged says who changed the Light, and with what")
{
    SUBCASE("A card, and the lamp burning down as a turn starts")
    {
        Fight fight = fightAgainst({"pale_crawler"},
                                   {"trim_the_wick", "brace", "brace",
                                    "brace", "brace", "brace"});
        CHECK(sourcesOf(made(fight, Choice::play(0, NO_TARGET))) ==
              std::vector<std::string>{"1 by -1 id trim_the_wick"});
        CHECK(sourcesOf(made(fight, Choice::endTurn())) ==
              std::vector<std::string>{"-1 by -1 id "});
    }
    SUBCASE("An enemy's move, and its own trigger")
    {
        Fight moths = fightAgainst({"wick_moth"},
                                   {"brace", "brace", "brace", "brace",
                                    "brace", "brace"});
        CHECK(holds(sourcesOf(made(moths, Choice::endTurn())),
                    "-1 by 0 id bite"));
        Fight swarm = fightAgainst({"glowworm_swarm"},
                                   {"pick_swing", "brace", "brace", "brace",
                                    "brace"});
        CHECK(sourcesOf(made(swarm, Choice::play(0, 0))) ==
              std::vector<std::string>{"1 by 0 id "});
    }
    SUBCASE("A find, and a piece of Gear")
    {
        Fight found = fightAgainst({"pale_crawler"}, {"brace"},
                                   {"spare_wick"});
        CHECK(sourcesOf(found.events()) ==
              std::vector<std::string>{"2 by -1 id spare_wick"});
        Fight lamp = fightAgainst({"pale_crawler"},
                                  {"carbide_lamp", "brace", "brace", "brace",
                                   "brace", "brace"});
        made(lamp, Choice::play(0, NO_TARGET));
        const std::vector<std::string> turn =
            sourcesOf(made(lamp, Choice::endTurn()));
        CHECK(holds(turn, "1 by -1 id carbide_lamp"));
        CHECK(holds(turn, "-1 by -1 id "));
    }
}

TEST_CASE("What changed the Light, and why, in words")
{
    Fight fight = fightAgainst({"wick_moth", "wick_moth"}, {"brace"});
    const FightView two = fight.view();
    const FightView one = fightAgainst({"glowworm_swarm"}, {"brace"},
                                       {"spare_wick"}).view();
    const auto said = [](Event event, const FightView& view)
    { return words::lightChangeWords(event, view, real()); };
    Event burn{EventKind::LightChanged, HERO, -1};
    CHECK(said(burn, two) == "The lamp burns down by 1, as your turn starts.");
    Event card{EventKind::LightChanged, HERO, 1};
    card.id = "trim_the_wick";
    CHECK(said(card, two) == "Trim the Wick raises the Light by 1.");
    Event bite{EventKind::LightChanged, HERO, -1};
    bite.by = 0;
    bite.id = "bite";
    CHECK(said(bite, two) ==
          "The left Wick Moth's Bite lowers the Light by 1.");
    bite.by = 1;
    CHECK(said(bite, two) ==
          "The right Wick Moth's Bite lowers the Light by 1.");
    Event find{EventKind::LightChanged, HERO, 2};
    find.id = "spare_wick";
    CHECK(said(find, one) == "Spare Wick raises the Light by 2.");
    Event gear{EventKind::LightChanged, HERO, 1};
    gear.id = "carbide_lamp";
    CHECK(said(gear, one) == "Carbide Lamp raises the Light by 1.");
    Event trigger{EventKind::LightChanged, HERO, 1};
    trigger.by = 0;
    CHECK(said(trigger, one) == "The Glowworm Swarm raises the Light by 1.");
    Event flare{EventKind::LightChanged, HERO, 4};
    flare.id = "flare";
    CHECK(said(flare, one) == "Flare raises the Light by 4.");
    CHECK(said(Event{EventKind::StaminaChanged, HERO, -1}, one) == "");
}

TEST_CASE("The fight's log says what changed the Light, and why")
{
    Fight fight = fightAgainst({"wick_moth"},
                               {"trim_the_wick", "brace", "brace", "brace",
                                "brace", "brace"});
    made(fight, Choice::play(0, NO_TARGET));
    made(fight, Choice::endTurn());
    const FightView view = fight.view();
    const std::vector<screen::LogEntry> entries =
        screen::logEntries(fight.events(), view, real());
    std::vector<std::string> texts;
    for (const screen::LogEntry& entry : entries)
    {
        texts.push_back(entry.text);
    }
    const std::vector<Event> changes = lightChanges(fight.events());
    REQUIRE(changes.size() == 3);
    for (const Event& change : changes)
    {
        const std::string words =
            words::lightChangeWords(change, view, real());
        CAPTURE(sourceOf(change));
        REQUIRE(!words.empty());
        CHECK(holds(texts, words));
    }
}

TEST_CASE("Where the lamp's bands begin, said and shown beside the Light")
{
    CHECK(words::bandWords() ==
          "The Bright is Light 4 to 10, the Dim 1 to 3, and the Dark 0.");
    CHECK(words::bandLabel(Visibility::Bright) == "Bright 4-10");
    CHECK(words::bandLabel(Visibility::Dim) == "Dim 1-3");
    CHECK(words::bandLabel(Visibility::Dark) == "Dark 0");

    const FightView view = fightAgainst({"pale_crawler"}, {"brace"}).view();
    CHECK(words::lightWords(view).rfind(
              "Light 6. " + words::bandWords() + " ", 0) == 0);

    screen::table::CardTable table(real());
    table.reset();
    const Fight fight = crawlerFight();
    const screen::draw::RecordingCanvas canvas = drawnTable(table, fight);
    std::vector<screen::draw::Call> lamp;
    for (const screen::draw::Call& call :
         canvas.callsOf(screen::draw::CallKind::Text))
    {
        if (call.text.rfind("Light 6", 0) == 0)
        {
            lamp.push_back(call);
        }
    }
    REQUIRE(!lamp.empty());
    const screen::draw::Point light = middleOf(lamp.front().box);
    for (Visibility band :
         {Visibility::Bright, Visibility::Dim, Visibility::Dark})
    {
        const std::string label = words::bandLabel(band);
        CAPTURE(label);
        const std::vector<screen::draw::Call> drawn =
            canvas.callsWithText(label);
        REQUIRE(!drawn.empty());
        const screen::draw::Point at = middleOf(drawn.front().box);
        CHECK(std::abs(at.x - light.x) <= 300);
        CHECK(std::abs(at.y - light.y) <= 80);
    }
}

TEST_CASE("A camp's mend shows what it makes of each card")
{
    CHECK(words::mendWords("pick_swing", real()) ==
          "Mend Pick Swing into " +
              words::cardWords("pick_swing_mended", real()));
    CHECK(words::mendWords("pick_swing_mended", real()) == "");

    const Reached camp = playedTo(Stop::AtCamp);
    Run run(real(), runSetup(camp.seed));
    for (const Choice& choice : camp.choices)
    {
        REQUIRE(run.apply(choice));
    }
    REQUIRE(run.state().phase == RunPhase::Camp);
    screen::run::CampScreen screen(real(), realData().tuning.run);
    screen.reset();
    screen::draw::RecordingCanvas closed;
    screen.draw(closed, run);
    const auto mend = closed.callsWithText("Mend a Card");
    REQUIRE(!mend.empty());
    screen.press(middleOf(mend.front().box), run);
    screen.release(middleOf(mend.front().box), run);
    screen::draw::RecordingCanvas open;
    screen.draw(open, run);
    const std::string text = drawnText(open);
    bool any = false;
    for (const std::string& id : run.view().deck)
    {
        const CardDef* def = real().findCard(id);
        REQUIRE(def != nullptr);
        if (def->mended.empty())
        {
            continue;
        }
        const CardDef* mended = real().findCard(def->mended);
        REQUIRE(mended != nullptr);
        CAPTURE(id);
        CHECK(text.find(mended->name) != std::string::npos);
        CHECK(text.find(mended->text) != std::string::npos);
        any = true;
    }
    CHECK(any);
}

TEST_CASE("The runner's show says why the Light fell, the bands, and mends")
{
    const Reached turn = playedTo(Stop::TurnEnded);
    const std::string fight = shown(turn.record, "turn");
    REQUIRE(!words::bandWords().empty());
    CHECK(fight.find(words::bandWords()) != std::string::npos);
    const std::vector<Event> changes = lightChanges(turn.events);
    REQUIRE(!changes.empty());
    for (const Event& change : changes)
    {
        const std::string said =
            words::lightChangeWords(change, turn.fight, real());
        CAPTURE(sourceOf(change));
        REQUIRE(!said.empty());
        CHECK(fight.find(said) != std::string::npos);
    }

    const Reached camp = playedTo(Stop::AtCamp);
    const std::string mends = shown(camp.record, "camp");
    bool any = false;
    for (const std::string& id : camp.view.deck)
    {
        const std::string said = words::mendWords(id, real());
        if (!said.empty())
        {
            CAPTURE(id);
            CHECK(mends.find(said) != std::string::npos);
            any = true;
        }
    }
    CHECK(any);
}

TEST_CASE("The words part uses no front, and the screens and the show use it")
{
    CHECK(passedSaying(
        checkWordsIncludes("chapter28-words-views", "src/words/Words.cpp",
                           "// Words\n#include \"rules/View.h\"\n"
                           "#include \"rules/RunView.h\"\n"
                           "#include \"rules/Event.h\"\n"
                           "#include \"rules/Catalog.h\"\n"),
        "The include check passed"));
    CHECK(failed(checkWordsIncludes("chapter28-words-fight",
                                    "src/words/Words.cpp",
                                    "// Words\n#include \"rules/Fight.h\"\n")));
    CHECK(failed(checkWordsIncludes(
        "chapter28-words-own", "src/words/Words.cpp",
        "// Words\n#include \"rules/Amounts.h\"\n")));
    for (const char* user : {"src/runner/Show.cpp", "src/screen/run/Map.cpp",
                             "src/screen/table/Tips.cpp", "src/game/Run.cpp"})
    {
        CAPTURE(user);
        CHECK(passedSaying(
            checkWordsIncludes("chapter28-words-user", user,
                               "// A user\n#include \"words/Words.h\"\n"),
            "The include check passed"));
    }
    CHECK(failed(checkWordsIncludes(
        "chapter28-words-bot", "src/bot/Bot.cpp",
        "// The bot\n#include \"words/Words.h\"\n")));
}
