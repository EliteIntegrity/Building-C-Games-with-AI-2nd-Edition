// Tests of the flow's cards: when they start to take presses, the moments
// noted as one is moved to and taken, the keys, the arrows, the pointing
// and the clicks that choose one, the offers that follow one another, and
// the run held while they're up. They share the helpers in flow_scripts.h
// with the flow's other tests.
#include <doctest/doctest.h>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

#include "flow_scripts.h"

TEST_CASE("\"For 0.4 seconds after the cards appear, they ignore "
          "presses\"") {
    Flow flow = cardsUp(5);
    Offer offer = *flow.run().offer();
    CHECK_FALSE(flow.cardsReady());
    flow.press(Command::Card1);
    flow.advance(3 * kCardsWait / 4, Steer{});
    flow.press(Command::Card2);
    flow.press(Command::Right);
    flow.press(Command::Confirm);
    flow.point(middleOf(2), true);
    CHECK(flow.run().offer() == offer);
    for (Upgrade upgrade : offer) {
        CHECK(taken(flow, upgrade) == 0);
    }
    CHECK_FALSE(lastChose(flow, 0));

    // Once they've been up for 0.4 seconds, they take presses.
    flow.advance(kCardsWait / 4, Steer{});
    CHECK(flow.cardsReady());
    flow.press(Command::Card2);
    CHECK(taken(flow, offer[1]) == 1);
    CHECK(lastChose(flow, 1));
}

TEST_CASE("Each card moved and taken is a moment of the frame it came in, "
          "for the sound and the look") {
    Flow flow = cardsUp(5);
    CHECK(flow.moments().empty());
    // A press the cards ignore moves nothing.
    flow.press(Command::Right);
    flow.advance(kCardsWait, Steer{});
    CHECK(flow.moments().empty());
    REQUIRE(flow.cardsReady());

    flow.press(Command::Right);
    flow.press(Command::Left);
    // Pointing at the card that's picked moves nothing, and pointing at
    // another moves to it.
    flow.point(middleOf(0), false);
    flow.point(middleOf(2), false);
    // The moments are the frame's once it's over, and only that frame's.
    CHECK(flow.moments().empty());
    flow.advance(kFrame, Steer{});
    CHECK(flow.moments() == std::vector<Moment>{Moment::CardMoved,
                                                Moment::CardMoved,
                                                Moment::CardMoved});
    flow.press(Command::Confirm);
    flow.advance(kFrame, Steer{});
    CHECK(flow.moments() == std::vector<Moment>{Moment::CardTaken});
    flow.advance(kFrame, Steer{});
    CHECK(flow.moments().empty());
}

TEST_CASE("1, 2 and 3 each take their own card") {
    for (int32_t place = 0; place < 3; ++place) {
        CAPTURE(place);
        Flow flow = cardsUp(5);
        Offer offer = *flow.run().offer();
        flow.advance(kCardsWait, Steer{});
        const Command keys[] = {Command::Card1, Command::Card2,
                                Command::Card3};
        flow.press(keys[place]);
        CHECK(lastChose(flow, place));
        CHECK(taken(flow, offer[static_cast<size_t>(place)]) == 1);
    }
}

TEST_CASE("Left and Right pick a card, and Confirm takes the one that's "
          "picked") {
    Flow flow = cardsUp(5);
    Offer offer = *flow.run().offer();
    flow.advance(kCardsWait, Steer{});
    // The left card is picked when the cards appear.
    CHECK(flow.picked() == 0);
    flow.press(Command::Right);
    CHECK(flow.picked() == 1);
    flow.press(Command::Right);
    CHECK(flow.picked() == 2);
    // Past either end, it comes round to the other.
    flow.press(Command::Right);
    CHECK(flow.picked() == 0);
    flow.press(Command::Left);
    CHECK(flow.picked() == 2);
    flow.press(Command::Confirm);
    CHECK(lastChose(flow, 2));
    CHECK(taken(flow, offer[2]) == 1);
}

TEST_CASE("Pointing at a card picks it, and clicking one takes it") {
    Flow flow = cardsUp(5);
    Offer offer = *flow.run().offer();
    flow.point(middleOf(1), false);
    CHECK(flow.picked() == 1);
    // Pointing between the cards leaves the pick where it was.
    Box left = cardBox(0);
    flow.point(Vec2{left.x + left.w + 2.0f, left.y + 10.0f}, false);
    CHECK(flow.picked() == 1);
    // A click while the cards still ignore presses only points.
    flow.point(middleOf(2), true);
    CHECK(flow.picked() == 2);
    CHECK(flow.run().offer() == offer);

    flow.advance(kCardsWait, Steer{});
    flow.point(middleOf(0), true);
    CHECK(lastChose(flow, 0));
    CHECK(taken(flow, offer[0]) == 1);
}

TEST_CASE("\"If you went up more than one level at once, a new offer "
          "follows each choice\", and its cards wait 0.4 seconds too") {
    // Each crawler's spark is worth three levels.
    Tuning tuning = quickCards();
    tuning.paleSparks = 3;
    Flow flow = cardsUp(5, tuning);
    REQUIRE(flow.run().world().level.owed >= 3);
    flow.advance(kCardsWait, Steer{});
    flow.press(Command::Right);
    flow.press(Command::Confirm);
    REQUIRE(flow.choosing());
    CHECK_FALSE(flow.cardsReady());
    CHECK(flow.picked() == 0);
    Offer second = *flow.run().offer();
    flow.press(Command::Card3);
    CHECK(flow.run().offer() == second);
    flow.advance(kCardsWait, Steer{});
    flow.press(Command::Card3);
    CHECK(lastChose(flow, 2));
}

TEST_CASE("While the cards are up, the run is held, and the time that "
          "passes is dropped") {
    Flow flow = cardsUp(5);
    int32_t clock = flow.run().world().clock;
    int64_t steps = stepsRun(flow);
    for (int32_t frame = 0; frame < 5 * 60; ++frame) {
        flow.advance(kFrame, Steer{100, 0});
    }
    // No steps were run, so the record didn't grow either.
    CHECK(flow.run().world().clock == clock);
    CHECK(stepsRun(flow) == steps);

    while (flow.choosing()) {
        REQUIRE(flow.cardsReady());
        flow.press(Command::Card1);
        if (flow.choosing()) {
            flow.advance(kCardsWait, Steer{});
        }
    }
    // The run goes on from where it was held, with no time to catch up: a
    // frame runs its two steps, or one if a new level holds it again.
    clock = flow.run().world().clock;
    flow.advance(kFrame, Steer{});
    CHECK(flow.run().world().clock >= clock + 1);
    CHECK(flow.run().world().clock <= clock + 2);
}

TEST_CASE("The cards' keys do nothing while no cards are up") {
    Flow flow(1, true, quickCards());
    flow.press(Command::Confirm);
    flow.advance(2 * kSecond / 10, Steer{});
    REQUIRE_FALSE(flow.choosing());
    const Command keys[] = {Command::Card1, Command::Card2, Command::Card3,
                            Command::Right, Command::Confirm};
    for (Command key : keys) {
        flow.press(key);
    }
    flow.point(middleOf(1), true);
    CHECK(flow.picked() == 0);
    for (const Call& call : flow.run().record().calls) {
        CHECK(call.kind != CallKind::Choose);
    }
}
