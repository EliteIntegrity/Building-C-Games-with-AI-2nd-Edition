// Our own tests of the run's screens, from Chapter 16, drawn on the
// recording canvas: what each shows, and what a click on it asks of the
// game. Clicks are found where the screen drew the text they're on, so the
// tests don't hold the screens to a layout
#include <algorithm> // std::find and std::min, for texts and the pages
#include <cstddef>   // std::size_t, for counting texts
#include <string>    // std::string, for texts and ids
#include <vector>    // std::vector, for calls, lines and spans
#include "doctest/doctest.h"
#include "rules/Run.h"
#include "screen/run/EndScreens.h"
#include "screen/run/MapScreen.h"
#include "screen/run/PlaceScreens.h"
#include "../../contracts/Chapter16Helpers.h"
#include "../../contracts/RecordingCanvas.h"

using namespace rules;
using namespace screen::run;
using screen::draw::Box;
using screen::draw::Point;
using screen::draw::RecordingCanvas;

namespace
{

// The middle of a box
Point middleOf(const Box& box)
{
    return Point{box.x + box.width / 2, box.y + box.height / 2};
}

// The box of the first text drawn that's exactly this, as the screen drew
// it on a fresh recording canvas
Box boxOfText(const ButtonScreen& screen, const Run& run,
              const std::string& text)
{
    RecordingCanvas canvas;
    screen.draw(canvas, run);
    const std::vector<screen::draw::Call> calls = canvas.callsWithText(text);
    REQUIRE_FALSE(calls.empty());
    return calls[0].box;
}

// What a click, a press and a release, at this point asks
Asked clickAt(ButtonScreen& screen, const Run& run, Point point)
{
    screen.press(point, run);
    return screen.release(point, run);
}

// What a click on the first text drawn that's exactly this asks
Asked clickText(ButtonScreen& screen, const Run& run, const std::string& text)
{
    return clickAt(screen, run, middleOf(boxOfText(screen, run, text)));
}

// The choice of mending the card at this place in the deck, for a picker
Choice mendOf(int card, int)
{
    return Choice::mend(card);
}

// The cards the face below has drawn, each as its id and whether it could
// be clicked, as in "brace yes"
std::vector<std::string> faced;

// A deck picker's card face that draws nothing, and notes what it was
// handed in faced
void noteFace(screen::draw::Canvas&, const Catalog&, const std::string& id,
              const Box&, bool allowed, bool)
{
    faced.push_back(id + (allowed ? " yes" : " no"));
}

}

TEST_CASE("The map's places below the hero ask to go down to them")
{
    const Catalog catalog = chapter16Catalog();
    Run run(catalog, runSetupWith(forkMap()));
    MapScreen screen(catalog);

    // From above the map, each of level 1's three places, and nothing else
    const Asked right =
        clickAt(screen, run, middleOf(MapScreen::placeArea(1, 3)));
    CHECK(right == Asked{Asked::Kind::Choose, Choice::path(3)});
    CHECK(clickAt(screen, run, middleOf(MapScreen::placeArea(2, 2))) ==
          Asked{});
    CHECK(clickAt(screen, run, middleOf(MapScreen::placeArea(1, 0))) ==
          Asked{});

    // A press that ends on another place clicks neither
    screen.press(middleOf(MapScreen::placeArea(1, 1)), run);
    CHECK(screen.release(middleOf(MapScreen::placeArea(1, 2)), run) ==
          Asked{});
}

TEST_CASE("The map shows kinds as far as the lamplight reaches, and no more")
{
    const Catalog catalog = chapter16Catalog();
    Run run(catalog, runSetupWith(lineMap()));
    MapScreen screen(catalog);
    RecordingCanvas canvas;
    screen.draw(canvas, run);

    // Levels 1 to 3 show their fights, the deeper ones a "?", and the
    // bottom always shows
    CHECK(canvas.textsInside(MapScreen::placeArea(2, BOSS_COLUMN)) ==
          std::vector<std::string>{"Fight"});
    CHECK(canvas.textsInside(MapScreen::placeArea(4, BOSS_COLUMN)) ==
          std::vector<std::string>{"?"});
    CHECK(canvas.callsWithText("?").size() ==
          static_cast<std::size_t>(LEVELS - 3));
    CHECK(canvas.textsInside(MapScreen::placeArea(BOSS_LEVEL, BOSS_COLUMN)) ==
          std::vector<std::string>{"The bottom"});
}

TEST_CASE("The cards offered ask to be taken, and Take None to take none")
{
    const Catalog catalog = chapter16Catalog();
    Run run(catalog, runSetupWith(lineMap()));
    REQUIRE(run.apply(Choice::path(BOSS_COLUMN)));
    REQUIRE(run.apply(Choice::play(0, 0)));
    REQUIRE(run.state().phase == RunPhase::Reward);
    RewardScreen screen(catalog);
    const std::string second = catalog.cards.at(run.state().offer[1]).name;
    CHECK(clickText(screen, run, second) ==
          Asked{Asked::Kind::Choose, Choice::takeCard(1)});
    CHECK(clickText(screen, run, "Take None") ==
          Asked{Asked::Kind::Choose, Choice::skipCards()});

    // and what the fight's end brought shows above them, in silver
    RecordingCanvas canvas;
    screen.draw(canvas, run);
    const std::vector<screen::draw::Call> silver =
        canvas.callsWithText("You gain 15 silver");
    REQUIRE(silver.size() == 1);
    CHECK(silver[0].spans.back().color == screen::SILVER);

    // and why taking none can be right
    bool why = false;
    for (const std::string& text : canvas.texts())
    {
        why = why || text.find("smaller deck") != std::string::npos;
    }
    CHECK(why);
}

TEST_CASE("A camp's Mend a Card opens the deck, each card asking to mend it")
{
    const Catalog catalog = chapter16Catalog();
    RunSetup setup = runSetupWith(lineMap({PlaceKind::Camp}));
    setup.deck = {"heavy_hit", "brace"};
    Run run(catalog, setup);
    REQUIRE(run.apply(Choice::path(BOSS_COLUMN)));
    CampScreen screen(catalog, setup.tuning);
    CHECK(clickText(screen, run, "Rest") ==
          Asked{Asked::Kind::Choose, Choice::rest()});
    CHECK(clickText(screen, run, "Trim the Lamp") ==
          Asked{Asked::Kind::Choose, Choice::trim()});

    // Mending opens the deck, where only Brace can be mended
    CHECK(clickText(screen, run, "Mend a Card") == Asked{});
    RecordingCanvas canvas;
    screen.draw(canvas, run);
    CHECK(canvas.callsWithText("Mend which card?").size() == 1);
    CHECK(canvas.callsWithText("Firm Brace").size() == 1);
    CHECK(clickText(screen, run, "Heavy Hit") == Asked{});
    CHECK(clickText(screen, run, "Brace") ==
          Asked{Asked::Kind::Choose, Choice::mend(1)});

    // Back closes it, and the camp's three show again
    CHECK(clickText(screen, run, "Back") == Asked{});
    RecordingCanvas again;
    screen.draw(again, run);
    CHECK(again.callsWithText("Rest").size() == 1);
}

TEST_CASE("A discovery's option taken with a card asks for the card first")
{
    const Catalog catalog =
        withOnlyDiscovery(chapter16Catalog(), "still_water");
    Run run(catalog, runSetupWith(lineMap({PlaceKind::Discovery})));
    REQUIRE(run.apply(Choice::path(BOSS_COLUMN)));
    DiscoveryScreen screen(catalog);
    const std::vector<OptionDef>& options =
        catalog.discoveries.at("still_water").options;
    CHECK(clickText(screen, run, options[1].text) ==
          Asked{Asked::Kind::Choose, Choice::option(1)});
    CHECK(clickText(screen, run, options[0].text) == Asked{});

    // The option mends the card, so the deck shows what each becomes
    RecordingCanvas deck;
    screen.draw(deck, run);
    CHECK(deck.callsWithText("Firm Brace").size() == 4);
    CHECK(clickText(screen, run, "Brace") ==
          Asked{Asked::Kind::Choose, Choice::option(0, 4)});
}

TEST_CASE("A trader's wares ask to be bought, and Move On to move on")
{
    const Catalog catalog = chapter16Catalog();
    RunSetup setup = runSetupWith(lineMap({PlaceKind::Trader}));
    setup.silver = 500;
    Run run(catalog, setup);
    REQUIRE(run.apply(Choice::path(BOSS_COLUMN)));
    TraderScreen screen(catalog);
    const Stock& stock = run.state().stock;
    REQUIRE(stock.cards.size() == 5);
    CHECK(clickAt(screen, run, middleOf(TraderScreen::cardArea(2, 5))) ==
          Asked{Asked::Kind::Choose, Choice::buyCard(2)});
    CHECK(clickAt(screen, run, middleOf(TraderScreen::findArea(1, 2))) ==
          Asked{Asked::Kind::Choose, Choice::buyFind(1)});
    CHECK(clickText(screen, run, "Move On") ==
          Asked{Asked::Kind::Choose, Choice::moveOn()});
    CHECK(clickText(screen, run, "Leave a Card Behind: 60 silver") ==
          Asked{});
    CHECK(clickText(screen, run, "Trim the Wick") ==
          Asked{Asked::Kind::Choose, Choice::leaveCard(8)});
}

TEST_CASE("A trader's wares at their most each show on screen, and ask to "
          "be bought by their places in the stock")
{
    // From Chapter 22's review: the data may give a trader ten cards and
    // five finds, as docs/DATA.md says, more than a row holds, so they show
    // a page at a time, turned with ">", and each, drawn where it's
    // clicked, inside the screen, asks for its own place in the stock
    const Catalog catalog = chapter16Catalog();
    RunSetup setup = runSetupWith(lineMap({PlaceKind::Trader}));
    setup.silver = 5000;
    setup.tuning.traderCards = 10;
    setup.tuning.traderFinds = 5;
    Run run(catalog, setup);
    REQUIRE(run.apply(Choice::path(BOSS_COLUMN)));
    const Stock& stock = run.state().stock;
    REQUIRE(stock.cards.size() == 10);
    REQUIRE(stock.finds.size() == 5);
    const auto inside = [](const Box& box)
    {
        return box.x >= 0 && box.y >= 0 &&
               box.x + box.width <= screen::draw::SCREEN_WIDTH &&
               box.y + box.height <= screen::draw::SCREEN_HEIGHT;
    };
    const auto check = [&](int place, int count, int onPage, bool card)
    {
        TraderScreen screen(catalog);
        const int page = place / onPage;
        for (int turn = 0; turn < page; ++turn)
        {
            REQUIRE(clickText(screen, run, ">") == Asked{});
        }
        const int shown = std::min(count - page * onPage, onPage);
        const Box area = card
                             ? TraderScreen::cardArea(place % onPage, shown)
                             : TraderScreen::findArea(place % onPage, shown);
        CHECK(inside(area));
        RecordingCanvas canvas;
        screen.draw(canvas, run);
        const std::string name =
            card ? catalog.cards.at(stock.cards[place].id).name
                 : catalog.finds.at(stock.finds[place].id).name;
        const std::vector<std::string> texts = canvas.textsInside(area);
        CHECK(std::find(texts.begin(), texts.end(), name) != texts.end());
        CHECK(clickAt(screen, run, middleOf(area)) ==
              chose(card ? Choice::buyCard(place) : Choice::buyFind(place)));
    };
    for (int card = 0; card < 10; ++card)
    {
        check(card, 10, TraderScreen::CARDS_A_PAGE, true);
    }
    for (int find = 0; find < 5; ++find)
    {
        check(find, 5, TraderScreen::FINDS_A_PAGE, false);
    }
}

TEST_CASE("The deck picker turns its pages, so every card can be picked")
{
    // From Chapter 22's review: Mend a Card is offered for any card in the
    // deck, so with a card more than a page holds, of which only the last
    // can be mended, the picker's More Cards must reach it, and ask to mend
    // it at its place in the deck. From playtest 8, the camp's page holds
    // pairs, a card and what it becomes, as many as PAIRS_A_PAGE
    const Catalog catalog = chapter16Catalog();
    RunSetup setup = runSetupWith(lineMap({PlaceKind::Camp}));
    setup.deck = std::vector<std::string>(DeckPicker::PAIRS_A_PAGE,
                                          "heavy_hit");
    setup.deck.push_back("brace");
    Run run(catalog, setup);
    REQUIRE(run.apply(Choice::path(BOSS_COLUMN)));
    CampScreen screen(catalog, setup.tuning);
    CHECK(clickText(screen, run, "Mend a Card") == Asked{});
    RecordingCanvas first;
    screen.draw(first, run);
    CHECK(first.callsWithText("Brace").empty());
    CHECK(first.callsWithText("Heavy Hit").size() ==
          static_cast<std::size_t>(DeckPicker::PAIRS_A_PAGE));
    CHECK(clickText(screen, run, "More Cards") == Asked{});
    CHECK(clickText(screen, run, "Brace") ==
          Asked{Asked::Kind::Choose, Choice::mend(DeckPicker::PAIRS_A_PAGE)});

    // and Earlier Cards goes back to the first page
    CHECK(clickText(screen, run, "Earlier Cards") == Asked{});
    RecordingCanvas again;
    screen.draw(again, run);
    CHECK(again.callsWithText("Brace").empty());
}

TEST_CASE("The deck picker draws its cards with the face it's handed, page "
          "by page, as the camp's mending does")
{
    // From Chapter 28, a screen can hand the picker a face of its own for
    // each card, which it draws the page's cards with, in their order, in
    // place of its own, and its heading and buttons as ever
    const Catalog catalog = chapter16Catalog();
    RunSetup setup = runSetupWith(lineMap({PlaceKind::Camp}));
    setup.deck = std::vector<std::string>(DeckPicker::CARDS_A_PAGE,
                                          "heavy_hit");
    setup.deck.push_back("brace");
    Run run(catalog, setup);
    REQUIRE(run.apply(Choice::path(BOSS_COLUMN)));
    DeckPicker picker;
    picker.open("Mend which card?", mendOf, 0, noteFace);
    faced.clear();
    RecordingCanvas first;
    picker.draw(first, run, catalog, -1);
    CHECK(faced == std::vector<std::string>(DeckPicker::CARDS_A_PAGE,
                                            "heavy_hit no"));
    CHECK(first.callsWithText("Heavy Hit").empty());
    CHECK(first.callsWithText("Mend which card?").size() == 1);
    CHECK(first.callsWithText("More Cards").size() == 1);

    // Its last button, More Cards, turns to the page with Brace
    picker.click(static_cast<int>(picker.buttons(run).size()) - 1, run);
    faced.clear();
    RecordingCanvas second;
    picker.draw(second, run, catalog, -1);
    CHECK(faced == std::vector<std::string>{"brace yes"});
    CHECK(second.callsWithText("Brace").empty());
}

TEST_CASE("A fight's end shows what the finds did as it ended, and rewards")
{
    const Catalog catalog = chapter16Catalog();
    RunSetup setup = runSetupWith(lineMap());
    setup.health = 30;
    setup.finds = {"water_flask"};
    Run run(catalog, setup);
    REQUIRE(run.apply(Choice::path(BOSS_COLUMN)));
    REQUIRE(run.apply(Choice::play(0, 0)));
    REQUIRE(run.fight() != nullptr);
    FightEndScreen screen(catalog);
    const std::vector<std::string> lines = screen.endLines(*run.fight());
    REQUIRE(lines.size() == 2);
    CHECK(lines[1].find('4') != std::string::npos);

    RecordingCanvas canvas;
    screen.draw(canvas, run);
    CHECK(canvas.callsWithText("The Fight Is Won").size() == 1);
    CHECK(canvas.callsWithText("Your health: 34 of 50").size() == 1);
    CHECK(canvas.callsWithText("You gain 15 silver").size() == 1);
    CHECK(clickText(screen, run, "Continue") ==
          Asked{Asked::Kind::Continue});
}

TEST_CASE("The expedition log says how the run ended, its deck and finds")
{
    const Catalog catalog =
        withOnlyDiscovery(chapter16Catalog(), "narrow_squeeze");
    RunSetup setup = runSetupWith(lineMap({PlaceKind::Discovery}));
    setup.health = 6;
    setup.finds = {"glowstone"};
    Run run(catalog, setup);
    REQUIRE(run.apply(Choice::path(BOSS_COLUMN)));
    REQUIRE(run.apply(Choice::option(0)));
    REQUIRE(run.state().phase == RunPhase::Lost);
    const std::vector<std::string> log =
        RunEndScreen::logLines(run, catalog);
    REQUIRE(log.size() == 7);
    CHECK(log[0] == "Lost on level 1, in the upper caves");
    CHECK(log[1] == "Seed 42");
    CHECK(log[2] == "Fights won: 0");
    CHECK(log[5] == "Deck, 10 cards: 4 Pick Swing, 4 Brace, 2 Trim the "
                    "Wick");
    CHECK(log[6] == "Finds: Glowstone");
    RunEndScreen screen(catalog);
    CHECK(clickText(screen, run, "Back to the Title") ==
          Asked{Asked::Kind::Title});
}

TEST_CASE("A cache shows the find it held, or its silver once none is new")
{
    const Catalog catalog = chapter16Catalog();
    RunSetup setup = runSetupWith(lineMap({PlaceKind::Cache}));
    Run run(catalog, setup);
    REQUIRE(run.apply(Choice::path(BOSS_COLUMN)));
    REQUIRE(run.state().finds.size() == 1);
    CacheScreen screen(catalog);
    RecordingCanvas canvas;
    screen.draw(canvas, run);
    const std::string name =
        catalog.finds.at(run.state().finds[0].id).name;
    const std::vector<screen::draw::Call> found =
        canvas.callsWithText("You find the " + name);
    REQUIRE(found.size() == 1);
    CHECK(found[0].spans.back().color == screen::FIND);
    CHECK(clickText(screen, run, "Continue") ==
          Asked{Asked::Kind::Continue});

    setup.finds = findsBut(catalog, {});
    Run full(catalog, setup);
    REQUIRE(full.apply(Choice::path(BOSS_COLUMN)));
    RecordingCanvas empty;
    screen.draw(empty, full);
    CHECK(empty.callsWithText("It holds nothing you don't carry already")
              .size() == 1);
    const std::vector<screen::draw::Call> silver =
        empty.callsWithText("You gain 50 silver");
    REQUIRE(silver.size() == 1);
    CHECK(silver[0].spans.back().color == screen::SILVER);
}

TEST_CASE("Each outcome is drawn in its own color from the palette")
{
    const Catalog catalog = chapter16Catalog();
    const auto colorOf = [&catalog](EventKind kind, int amount,
                                    const std::string& id)
    {
        Event event;
        event.kind = kind;
        event.amount = amount;
        event.id = id;
        const std::vector<screen::draw::Span> spans =
            outcomeSpans(event, catalog);
        REQUIRE_FALSE(spans.empty());
        for (const screen::draw::Span& span : spans)
        {
            if (span.weight == screen::draw::Weight::SemiBold)
            {
                return span.color;
            }
        }
        return spans[0].color;
    };
    CHECK(colorOf(EventKind::HealthChanged, 5, "") == screen::HEALING);
    CHECK(colorOf(EventKind::HealthChanged, -6, "") == screen::DAMAGE);
    CHECK(colorOf(EventKind::SilverChanged, -45, "") == screen::SILVER);
    CHECK(colorOf(EventKind::LampChanged, 1, "") == screen::LIGHT);
    CHECK(colorOf(EventKind::FindGained, 0, "glowstone") == screen::FIND);
    CHECK(colorOf(EventKind::CardGained, 0, "brace") == screen::BRASS);
    CHECK(colorOf(EventKind::CardMended, 4, "firm_brace") == screen::BRASS);

    // and what says nothing to the player has no line
    Event moved;
    moved.kind = EventKind::Moved;
    CHECK(outcomeSpans(moved, catalog).empty());
}

TEST_CASE("The title starts a new run, carries on only a saved one, and "
          "opens the practice fights")
{
    TitleScreen title;
    TitleInfo none;
    const Point fresh = middleOf(TitleScreen::buttons(none)[0].area);
    const Point carry = middleOf(TitleScreen::buttons(none)[1].area);
    title.press(fresh, none);
    CHECK(title.release(fresh, none) == Asked{Asked::Kind::NewRun});
    title.press(carry, none);
    CHECK(title.release(carry, none) == Asked{});
    TitleInfo saved;
    saved.canCarryOn = true;
    title.press(carry, saved);
    CHECK(title.release(carry, saved) == Asked{Asked::Kind::CarryOn});
    const Point practice = middleOf(TitleScreen::buttons(none)[2].area);
    title.press(practice, none);
    CHECK(title.release(practice, none) == Asked{Asked::Kind::Practice});
    RecordingCanvas canvas;
    title.draw(canvas, none);
    CHECK(canvas.callsWithText("Practice Fights").size() == 1);
}
