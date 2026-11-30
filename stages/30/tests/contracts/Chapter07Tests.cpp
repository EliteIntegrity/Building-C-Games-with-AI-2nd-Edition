// Chapter 7's tests: chance that can be tested. The book's random numbers,
// the shuffle, the starting deck and Trim the Wick are here. The new effects
// and targets are in Chapter07EffectTests.cpp, the enemies and losing in
// Chapter07EnemyTests.cpp, the lamp and the View in Chapter07LampTests.cpp,
// and records and the golden record in Chapter07RecordTests.cpp
#include <cstddef>   // std::size_t, for counting
#include <cstdint>   // std::uint32_t, for raw random numbers
#include <string>    // std::string, for ids
#include <vector>    // std::vector, for decks, piles and events
#include "doctest/doctest.h"
#include "rules/Rng.h"
#include "TestHelpers.h"

using namespace rules;

// The cards of a deck in a fight, before any shuffle: each card's number is
// its place in the deck
static std::vector<Card> numbered(const std::vector<std::string>& deck)
{
    std::vector<Card> cards;
    for (std::size_t place = 0; place < deck.size(); ++place)
    {
        cards.push_back(Card{deck[place], static_cast<int>(place)});
    }
    return cards;
}

TEST_CASE("Rng gives std::mt19937's numbers, the same on every computer")
{
    // 5489 is std::mt19937's own default seed
    Rng rng(5489);
    CHECK(rng.next() == 3499211612u);
    CHECK(rng.next() == 581869302u);
    CHECK(rng.next() == 3890346734u);
    CHECK(rng.used() == 3);

    // The C++ standard says the 10,000th is 4123659995
    Rng tenThousand(5489);
    std::uint32_t last = 0;
    for (int i = 0; i < 10000; ++i)
    {
        last = tenThousand.next();
    }
    CHECK(last == 4123659995u);
    CHECK(tenThousand.used() == 10000);
}

TEST_CASE("range() gives whole numbers from low to high, including both")
{
    Rng dice(1);
    std::vector<int> rolls;
    for (int i = 0; i < 12; ++i)
    {
        rolls.push_back(dice.range(1, 6));
    }
    CHECK(rolls == std::vector<int>{2, 6, 1, 3, 2, 2, 6, 6, 6, 1, 3, 4});
    CHECK(dice.used() == 12);

    // A range of one number gives that number, and still uses a raw one
    Rng rng(7);
    CHECK(rng.range(5, 5) == 5);
    CHECK(rng.used() == 1);

    // A range can start below 0
    std::vector<int> around;
    for (int i = 0; i < 8; ++i)
    {
        around.push_back(rng.range(-3, 3));
    }
    CHECK(around == std::vector<int>{3, 3, -2, -2, 1, 3, -2, 0});
}

TEST_CASE("shuffle() puts things in the same order on every computer")
{
    Rng rng(42);
    std::vector<int> items = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
    rng.shuffle(items);
    CHECK(items == std::vector<int>{1, 3, 9, 7, 6, 0, 8, 4, 5, 2});
    CHECK(rng.used() == 9);

    // One item, or none, has only one order, and uses no numbers
    std::vector<int> one = {5};
    std::vector<int> none;
    rng.shuffle(one);
    rng.shuffle(none);
    CHECK(one == std::vector<int>{5});
    CHECK(rng.used() == 9);
}

TEST_CASE("streamSeed() gives each stream a seed of its own")
{
    CHECK(streamSeed(0, Stream::Map) == 2462723854u);
    CHECK(streamSeed(0, Stream::Rewards) == 1020716019u);
    CHECK(streamSeed(0, Stream::Shuffles) == 454327756u);
    CHECK(streamSeed(0, Stream::Fights) == 1275600319u);
    CHECK(streamSeed(0, Stream::Discoveries) == 1215922603u);

    // The next run seed gives unrelated streams, and so does the first
    // fight's
    CHECK(streamSeed(1, Stream::Shuffles) == 2535364964u);
    CHECK(streamSeed(1, Stream::Fights) == 2041432039u);
    CHECK(streamSeed(FIRST_FIGHT_SEED, Stream::Shuffles) == 4286812467u);
    CHECK(streamSeed(FIRST_FIGHT_SEED, Stream::Fights) == 2372217166u);
}

TEST_CASE("The starting deck and Trim the Wick are the design's")
{
    CHECK(starterDeck() ==
          std::vector<std::string>{"pick_swing", "pick_swing", "pick_swing",
                                   "pick_swing", "brace", "brace", "brace",
                                   "brace", "trim_the_wick",
                                   "trim_the_wick"});

    const Catalog catalog = starterCatalog();
    for (const std::string& id : starterDeck())
    {
        CAPTURE(id);
        CHECK(catalog.findCard(id) != nullptr);
    }

    const CardDef* trim = catalog.findCard("trim_the_wick");
    REQUIRE(trim != nullptr);
    CHECK(trim->id == "trim_the_wick");
    CHECK(trim->name == "Trim the Wick");
    CHECK(trim->text == "Gain 1 Light, then draw a card");
    CHECK(trim->kind == CardKind::Skill);
    CHECK(trim->rarity == Rarity::Starter);
    CHECK(trim->cost == 0);
    REQUIRE(trim->effects.size() == 2);
    CHECK(trim->effects[0].kind == EffectKind::ChangeLight);
    CHECK(trim->effects[0].amount == 1);
    CHECK(trim->effects[0].times == 1);
    CHECK(trim->effects[0].target == Target::Self);
    CHECK(trim->effects[1].kind == EffectKind::Draw);
    CHECK(trim->effects[1].amount == 1);
    CHECK(trim->effects[1].times == 1);
    CHECK(trim->effects[1].target == Target::Self);
    CHECK_FALSE(needsTarget(*trim));
}

TEST_CASE("A fight shuffles its deck as it starts, with its shuffle stream")
{
    const Catalog catalog = starterCatalog();
    const FightSetup setup = firstFight();
    Fight fight(catalog, setup);
    const FightState& state = fight.state();
    CHECK(fight.seed() == FIRST_FIGHT_SEED);
    CHECK(state.seed == FIRST_FIGHT_SEED);

    // The shuffle comes after FightStarted, before the first turn
    REQUIRE(fight.events().size() >= 3);
    CHECK(fight.events()[0].kind == EventKind::FightStarted);
    CHECK(fight.events()[1].kind == EventKind::Shuffled);
    CHECK(fight.events()[1].amount == 10);
    CHECK(fight.events()[2].kind == EventKind::TurnStarted);

    const std::vector<Card> hand = {{"brace", 5}, {"brace", 7},
                                    {"pick_swing", 1}, {"pick_swing", 2},
                                    {"brace", 6}};
    const std::vector<Card> drawPile = {{"trim_the_wick", 8},
                                        {"pick_swing", 3},
                                        {"trim_the_wick", 9}, {"brace", 4},
                                        {"pick_swing", 0}};
    CHECK(state.hand == hand);
    CHECK(state.drawPile == drawPile);

    // That's the deck shuffled by the stream made from the fight's seed.
    // Ten cards use nine numbers, and the fight stream has used none
    std::vector<Card> deck = numbered(starterDeck());
    Rng shuffles(streamSeed(FIRST_FIGHT_SEED, Stream::Shuffles));
    shuffles.shuffle(deck);
    std::vector<Card> dealt = state.hand;
    dealt.insert(dealt.end(), state.drawPile.begin(), state.drawPile.end());
    CHECK(dealt == deck);
    CHECK(state.shuffleStream.used() == 9);
    CHECK(state.fightStream.used() == 0);
    checkEventsAddUp(fight, setup);
}

TEST_CASE("The same seed deals the same deck, and another seed another")
{
    const Catalog catalog = starterCatalog();
    Fight first(catalog, firstFight());
    Fight again(catalog, firstFight());
    CHECK(again.state().describe() == first.state().describe());

    FightSetup other = firstFight();
    other.seed = FIRST_FIGHT_SEED + 1;
    Fight next(catalog, other);
    CHECK(next.state().hand ==
          std::vector<Card>{{"brace", 4}, {"brace", 6}, {"pick_swing", 2},
                            {"trim_the_wick", 8}, {"brace", 7}});
}

TEST_CASE("With shuffleDeck off, a fight keeps its deck's order")
{
    CHECK(FightSetup{}.shuffleDeck);
    CHECK_FALSE(setupWith(mixedDeck(), {"dummy"}).shuffleDeck);

    const Catalog catalog = starterCatalog();
    FightSetup setup = firstFight();
    setup.shuffleDeck = false;
    Fight fight(catalog, setup);
    CHECK(idsOf(fight.state().hand) ==
          std::vector<std::string>{"pick_swing", "pick_swing", "pick_swing",
                                   "pick_swing", "brace"});
    CHECK(lastEvent(fight, EventKind::Shuffled) == nullptr);
    CHECK(fight.state().shuffleStream.used() == 0);

    // When the draw pile runs out, the discard pile keeps its order too:
    // the first hand, then the second, so the third turn draws the first
    // hand again
    REQUIRE(fight.apply(Choice::endTurn()));
    REQUIRE(fight.apply(Choice::endTurn()));
    const std::vector<Card> cards = numbered(setup.deck);
    CHECK(fight.state().hand ==
          std::vector<Card>(cards.begin(), cards.begin() + 5));
    CHECK(fight.state().drawPile ==
          std::vector<Card>(cards.begin() + 5, cards.end()));
    CHECK(lastEvent(fight, EventKind::DrawPileRefilled) != nullptr);
    CHECK(lastEvent(fight, EventKind::Shuffled) == nullptr);
    CHECK(fight.state().shuffleStream.used() == 0);
}

TEST_CASE("When the draw pile runs out, the discard pile is shuffled")
{
    // The mixed deck of 12 against the dummy, which never moves, shuffled
    const Catalog catalog = testCatalog();
    FightSetup setup = setupWith(mixedDeck(), {"dummy"});
    setup.shuffleDeck = true;
    setup.seed = FIRST_FIGHT_SEED;
    Fight fight(catalog, setup);
    REQUIRE(fight.apply(Choice::endTurn()));

    // The third turn draws the last 2. Then the 10 discarded cards become
    // the draw pile and are shuffled, for the other 3
    const std::vector<Event> third =
        splitAt(choose(fight, Choice::endTurn()), EventKind::TurnStarted)
            .second;
    const auto [old, refilled] = splitAt(third, EventKind::DrawPileRefilled);
    CHECK(cardsOf(old, EventKind::Drew) ==
          std::vector<Card>{{"pick_swing", 10}, {"pick_swing", 2}});
    REQUIRE(refilled.size() >= 2);
    CHECK(refilled[0].amount == 10);
    CHECK(refilled[1].kind == EventKind::Shuffled);
    CHECK(refilled[1].amount == 10);
    CHECK(cardsOf(refilled, EventKind::Drew) ==
          std::vector<Card>{{"brace", 6}, {"pick_swing", 8}, {"brace", 3}});
    CHECK(fight.state().drawPile ==
          std::vector<Card>{{"brace", 1}, {"pick_swing", 0},
                            {"pick_swing", 4}, {"brace", 9},
                            {"pick_swing", 7}, {"brace", 11}, {"brace", 5}});
    CHECK(fight.state().discardPile.empty());

    // That's the same stream going on: the deck shuffled first, and then
    // the discard pile, in the order its cards went there, which is the
    // first hand and then the second
    std::vector<Card> deck = numbered(mixedDeck());
    Rng shuffles(streamSeed(FIRST_FIGHT_SEED, Stream::Shuffles));
    shuffles.shuffle(deck);
    std::vector<Card> discarded(deck.begin(), deck.begin() + 10);
    shuffles.shuffle(discarded);
    std::vector<Card> hand = {deck[10], deck[11]};
    hand.insert(hand.end(), discarded.begin(), discarded.begin() + 3);
    CHECK(fight.state().hand == hand);
    CHECK(fight.state().drawPile ==
          std::vector<Card>(discarded.begin() + 3, discarded.end()));
    CHECK(fight.state().shuffleStream.used() == 20);
    checkEventsAddUp(fight, setup);
}

TEST_CASE("Trim the Wick costs nothing, gives 1 Light, then draws a card")
{
    const Catalog catalog = testCatalog();
    const FightSetup setup = setupWith({"trim_the_wick", "pick_swing",
                                        "brace", "pick_swing", "brace",
                                        "trim_the_wick", "brace"},
                                       {"dummy"});
    Fight fight(catalog, setup);

    // It takes no target, and costs no Stamina
    CHECK(refuses(fight, Choice::play(0, 0)));
    const std::vector<Event> events = choose(fight, Choice::play(0, NO_TARGET));
    REQUIRE(kindsOf(events) ==
            std::vector<EventKind>{EventKind::Played, EventKind::LightChanged,
                                   EventKind::Drew, EventKind::Discarded});
    CHECK(events[0].card == Card{"trim_the_wick", 0});
    CHECK(events[0].who == HERO);
    CHECK(events[1].amount == 1);
    CHECK(events[2].card == Card{"trim_the_wick", 5});
    CHECK(events[3].card == Card{"trim_the_wick", 0});
    CHECK(fight.state().light == 7);
    CHECK(fight.state().stamina == 3);
    CHECK(fight.state().hand ==
          std::vector<Card>{{"pick_swing", 1}, {"brace", 2},
                            {"pick_swing", 3}, {"brace", 4},
                            {"trim_the_wick", 5}});

    // The one it drew does the same
    REQUIRE(fight.apply(Choice::play(4, NO_TARGET)));
    CHECK(fight.state().light == 8);
    CHECK(fight.state().hand ==
          std::vector<Card>{{"pick_swing", 1}, {"brace", 2},
                            {"pick_swing", 3}, {"brace", 4}, {"brace", 6}});
    CHECK(fight.state().discardPile ==
          std::vector<Card>{{"trim_the_wick", 0}, {"trim_the_wick", 5}});
    checkEventsAddUp(fight, setup);
}

TEST_CASE("Trim the Wick draws at MAX_LIGHT, and only once it's played")
{
    // At MAX_LIGHT it gives no Light, but still draws
    const Catalog catalog = testCatalog();
    FightSetup bright = setupWith({"trim_the_wick", "brace", "brace",
                                   "brace", "brace", "pick_swing"},
                                  {"dummy"});
    bright.light = MAX_LIGHT;
    Fight full(catalog, bright);
    const std::vector<Event> drawn = choose(full, Choice::play(0, NO_TARGET));
    CHECK(kindsOf(drawn) ==
          std::vector<EventKind>{EventKind::Played, EventKind::Drew,
                                 EventKind::Discarded});
    CHECK(full.state().light == MAX_LIGHT);
    CHECK(full.state().hand.back() == Card{"pick_swing", 5});

    // An empty draw pile is refilled from the discard pile for its draw,
    // which the Trim itself isn't on yet
    const FightSetup setup = setupWith({"pick_swing", "trim_the_wick",
                                        "pick_swing", "brace", "brace"},
                                       {"dummy"});
    Fight fight(catalog, setup);
    REQUIRE(fight.apply(Choice::play(0, 0)));
    const std::vector<Event> events = choose(fight, Choice::play(0, NO_TARGET));
    REQUIRE(kindsOf(events) ==
            std::vector<EventKind>{EventKind::Played, EventKind::LightChanged,
                                   EventKind::DrawPileRefilled,
                                   EventKind::Drew, EventKind::Discarded});
    CHECK(events[2].amount == 1);
    CHECK(events[3].card == Card{"pick_swing", 0});
    CHECK(fight.state().hand ==
          std::vector<Card>{{"pick_swing", 2}, {"brace", 3}, {"brace", 4},
                            {"pick_swing", 0}});
    CHECK(fight.state().discardPile ==
          std::vector<Card>{{"trim_the_wick", 1}});
    checkEventsAddUp(fight, setup);

    // So with both piles empty, it draws nothing
    Fight empty(catalog, setupWith({"trim_the_wick", "brace"}, {"dummy"}));
    const std::vector<Event> none = choose(empty, Choice::play(0, NO_TARGET));
    CHECK(kindsOf(none) ==
          std::vector<EventKind>{EventKind::Played, EventKind::LightChanged,
                                 EventKind::Discarded});
    CHECK(empty.state().hand == std::vector<Card>{{"brace", 1}});
    CHECK(empty.state().discardPile ==
          std::vector<Card>{{"trim_the_wick", 0}});
}
