// Tests of what the bot sees: only what the screen shows a player, made from
// worlds built by hand with the rules' tests' helpers, and from the flow's
// screens. Nothing the screen doesn't show reaches it, so nothing else can
// change what the bot does.
#include <doctest/doctest.h>

#include <cstddef>
#include <cstdint>
#include <vector>

#include "base/angles.h"

#include "bot/bot.h"
#include "bot/see.h"
#include "flow/arc.h"
#include "flow/shown.h"
#include "flow_scripts.h"
#include "rules/systems.h"
#include "rules_worlds.h"

namespace {

// Returns how many creatures of a shape the bot sees.
size_t seenOf(const Sight& sight, Shape shape) {
    size_t count = 0;
    for (const Seen& seen : sight.creatures) {
        count += seen.shape == shape ? 1 : 0;
    }
    return count;
}

} // namespace

TEST_CASE("The bot sees a creature in the light, or as eyes out to 1.7 "
          "times its reach and 36 pixels, but not beyond") {
    const Tuning tuning;
    World world = playingWorld(tuning);
    const float reach = leastDrawn(world, world.caver.pos, 0).light;
    const float eyes = reach * 1.7f + 36.0f;
    addCrawler(world, tuning, Vec2{reach - 10.0f, 0.0f});
    addCrawler(world, tuning, Vec2{-(eyes - 1.0f), 0.0f});
    addCrawler(world, tuning, Vec2{0.0f, 0.0f} + Vec2{eyes + 1.0f, 0.0f});
    addCrawler(world, tuning, Vec2{20.0f, -30.0f},
               CreatureKind::ElderCrawler);
    const Sight sight = seeWorld(world, tuning, Screen::Play);
    CHECK(seenOf(sight, Shape::Pale) == 2);
    CHECK(seenOf(sight, Shape::Elder) == 1);
    CHECK(sight.light == reach);
}

TEST_CASE("The bot sees nothing off the view, which follows the caver, "
          "even where eyes would shine") {
    const Tuning tuning;
    World world = playingWorld(tuning);
    world.caver.pos = Vec2{300.0f, 100.0f};
    // 200 pixels below the caver: inside the eyes' reach, of 291 pixels,
    // but past the bottom of the view, 180 pixels below it.
    addCrawler(world, tuning, world.caver.pos + Vec2{0.0f, 200.0f});
    addBat(world, tuning, world.caver.pos + Vec2{0.0f, -200.0f},
           BatMove::Tell);
    addSpark(world, world.caver.pos + Vec2{340.0f, 0.0f});
    addSpark(world, world.caver.pos + Vec2{300.0f, 0.0f});
    const Sight sight = seeWorld(world, tuning, Screen::Play);
    CHECK(sight.creatures.empty());
    REQUIRE(sight.sparks.size() == 1);
    CHECK(sight.sparks[0].at == world.caver.pos + Vec2{300.0f, 0.0f});
    CHECK(sight.caver == world.caver.pos);
}

TEST_CASE("The bot sees a bat hang still, with its ring, and the way of "
          "its swoop, by its streak") {
    const Tuning tuning;
    World world = playingWorld(tuning);
    const int32_t hanging =
        addBat(world, tuning, Vec2{0.0f, -150.0f}, BatMove::Tell);
    batOf(world, hanging).left = stepsFor(tuning.tellSeconds) / 2;
    const int32_t swooping =
        addBat(world, tuning, Vec2{-150.0f, 0.0f}, BatMove::Swoop);
    batOf(world, swooping).vel = Vec2{180.0f, 0.0f};
    addBat(world, tuning, Vec2{150.0f, 0.0f}, BatMove::Spent);
    const Sight sight = seeWorld(world, tuning, Screen::Play);
    REQUIRE(sight.creatures.size() == 3);
    CHECK(sight.creatures[0].wings == Wings::Hanging);
    CHECK(sight.creatures[0].ring == doctest::Approx(0.5f));
    CHECK(sight.creatures[1].wings == Wings::Swooping);
    CHECK(sight.creatures[1].way == Vec2{1.0f, 0.0f});
    CHECK(sight.creatures[2].wings == Wings::Fluttering);
}

TEST_CASE("The bot sees the caver's health as the HUD counts it, up to a "
          "whole number") {
    const Tuning tuning;
    World world = playingWorld(tuning);
    world.caver.health = 12.25f;
    const Sight sight = seeWorld(world, tuning, Screen::Play);
    CHECK(sight.health == 13);
    CHECK(sight.mostHealth == 50);
}

TEST_CASE("What the screen doesn't show changes nothing the bot sees, nor "
          "what it does") {
    const Tuning tuning;
    World world = playingWorld(tuning);
    world.caver.health = 30.0f;
    addCrawler(world, tuning, Vec2{40.0f, 10.0f});
    addCrawler(world, tuning, Vec2{-70.0f, 60.0f});
    const int32_t bat = addBat(world, tuning, Vec2{0.0f, -140.0f});
    addSpark(world, Vec2{90.0f, 90.0f});
    World behind = world;
    // A crawler out in the dark, past where its eyes would shine.
    addCrawler(behind, tuning, Vec2{0.0f, -330.0f});
    // How strong each creature is, how fast and how it bites, and when a
    // bat's turn comes, none of which a player can see.
    for (Crawler& crawler : behind.crawlers) {
        crawler.health = 1.0f;
        crawler.speed *= 2.0f;
        crawler.damage = 40.0f;
        crawler.wait = 30;
    }
    batOf(behind, bat).turnIn = 1;
    batOf(behind, bat).next = true;
    // The pick's wait, what's due to come and the levels taken of what the
    // run doesn't show, as the pick's damage. Long Haft's, Wide Swing's and
    // Backswing's show in the pick's arc, and Bright Lamp's in the light.
    // The time shows, on the HUD and in how much the lamp flickers.
    behind.pick.readyIn = 40;
    behind.crawlersDue = 0.9f;
    behind.pairDue = 0;
    levelOf(behind, Upgrade::heavy_pick) = 3;
    levelOf(behind, Upgrade::quick_hands) = 2;
    const Sight seen = seeWorld(world, tuning, Screen::Play);
    const Sight seenBehind = seeWorld(behind, tuning, Screen::Play);
    CHECK(seen == seenBehind);
    CHECK(decide(seen) == decide(seenBehind));
}

TEST_CASE("The bot sees the pick's reach as its arc shows it, farther "
          "with each level of Long Haft, and none where no arc is drawn") {
    const Tuning tuning;
    World world = playingWorld(tuning);
    for (int32_t level = 0; level <= 4; ++level) {
        levelOf(world, Upgrade::long_haft) = level;
        const Sight sight = seeWorld(world, tuning, Screen::Play);
        CAPTURE(level);
        CHECK(sight.reach == statsFor(world, tuning).reach);
        CHECK(sight.reach == pickArc(world, tuning).reach);
        CHECK(seeWorld(world, tuning, Screen::Cards).reach == sight.reach);
        CHECK(seeWorld(world, tuning, Screen::Paused).reach == sight.reach);
    }
    CHECK(seeWorld(world, tuning, Screen::Play).reach > tuning.pickReach);
    // Wide Swing and Backswing widen and double the arc, at every level,
    // but its reach, which is all the bot reads of it, stays the same.
    const float far = seeWorld(world, tuning, Screen::Play).reach;
    const int32_t mostWide =
        tuning.mostLevels[static_cast<size_t>(Upgrade::wide_swing)];
    for (int32_t wide = 0; wide <= mostWide; ++wide) {
        for (int32_t back = 0; back <= 1; ++back) {
            levelOf(world, Upgrade::wide_swing) = wide;
            levelOf(world, Upgrade::backswing) = back;
            CAPTURE(wide);
            CAPTURE(back);
            CHECK(seeWorld(world, tuning, Screen::Play).reach == far);
            CHECK(pickArc(world, tuning).reach ==
                  statsFor(world, tuning).reach);
        }
    }
    CHECK(seeWorld(world, tuning, Screen::Title).reach == 0.0f);
    CHECK(seeWorld(world, tuning, Screen::End).reach == 0.0f);
}

TEST_CASE("The bot sees the title, the run, the cards with the levels "
          "taken, and the run's end") {
    Flow flow(3, true, quickFall());
    CHECK(see(flow).screen == Screen::Title);
    flow.press(Command::Confirm);
    flow.advance(kFrame, Steer{});
    const Sight play = see(flow);
    CHECK(play.screen == Screen::Play);
    CHECK(play.taken == std::array<int32_t, kCardNames>{});

    Flow choosing = cardsUp(4);
    const Sight cards = see(choosing);
    REQUIRE(cards.screen == Screen::Cards);
    const Offer offer = *choosing.run().offer();
    for (size_t i = 0; i < offer.size(); ++i) {
        CHECK(static_cast<int32_t>(cards.cards[i]) ==
              static_cast<int32_t>(offer[i]));
    }
    choosing.press(Command::Pause);
    CHECK(see(choosing).screen == Screen::Paused);

    playUntilEnded(flow);
    CHECK(see(flow).screen == Screen::End);
}

TEST_CASE("The bot sees only as far as the lamp's flicker always lights, "
          "and as eyes out to 1.7 times that and 36 pixels") {
    const Tuning tuning;
    World world = playingWorld(tuning);
    world.clock = clockAt(9, 0);
    const float least = world.lamp.reach * (1.0f - flickerShare(world));
    REQUIRE(least < world.lamp.reach);
    const float eyes = eyesReach(least);
    // Its eyes just inside the least reach they ever have, and another's
    // just past it, though inside the reach the flicker sometimes gives.
    const int32_t inside =
        addCrawler(world, tuning, Vec2{eyes - 0.5f, 0.0f}).id;
    addCrawler(world, tuning, Vec2{-(eyes + 0.5f), 0.0f});
    REQUIRE_FALSE(eyesShut(inside, 0));
    const Sight sight = seeWorld(world, tuning, Screen::Play);
    REQUIRE(sight.creatures.size() == 1);
    CHECK(sight.creatures[0].id == inside);
    CHECK(sight.light == least);
}

TEST_CASE("The bot sees a bat's tell as soon as any of its ring is on the "
          "view, though the bat itself is off it") {
    const Tuning tuning;
    World world = playingWorld(tuning);
    const Drawn least = leastDrawn(world, world.caver.pos, 0);
    // The top of the view as the bot counts it, and the ring's half width
    // as the tell begins.
    const float top = least.corner.y + least.inset;
    const float half = tellAcross(1.0f) / 2.0f;
    // A ring whose middle is 23 pixels above the top reaches a pixel onto
    // the view, and one 25 above stops a pixel short of it.
    const int32_t in = addBat(world, tuning,
                              Vec2{0.0f, top - 23.0f + kHangHeight},
                              BatMove::Tell);
    const int32_t out =
        addBat(world, tuning, Vec2{60.0f, top - (half + 1.0f) + kHangHeight},
               BatMove::Tell);
    for (int32_t id : {in, out}) {
        batOf(world, id).left = stepsFor(tuning.tellSeconds);
    }
    const Sight sight = seeWorld(world, tuning, Screen::Play);
    REQUIRE(sight.creatures.size() == 1);
    CHECK(sight.creatures[0].id == in);
    CHECK(sight.creatures[0].wings == Wings::Hanging);
}

TEST_CASE("Through a blink, the bot sees a crawler in the dark where it "
          "was last seen, until the blink ends, as a person would") {
    const Tuning tuning;
    World world = playingWorld(tuning);
    const Vec2 lamp = world.caver.pos;
    const float least = leastDrawn(world, lamp, 0).light;
    const int32_t id =
        addCrawler(world, tuning, Vec2{least + 40.0f, 0.0f}).id;
    // The first step its eyes shut, after a step they were open, and the
    // first step they're open again.
    int64_t shut = 1;
    while (!eyesShut(id, shut) || eyesShut(id, shut - 1)) {
        ++shut;
    }
    int64_t open = shut;
    while (eyesShut(id, open)) {
        ++open;
    }
    REQUIRE(open > shut + 1);
    const auto at = [&](int64_t steps, const Sight* last) {
        return seeWorld(world, tuning, Screen::Play,
                        leastDrawn(world, lamp, steps), last);
    };
    const Sight before = at(shut - 1, nullptr);
    REQUIRE(before.creatures.size() == 1);
    // It walks on through the dark as its eyes shut.
    crawlerAt(world, 0).pos = Vec2{least + 30.0f, 8.0f};
    const Sight blinked = at(shut, &before);
    REQUIRE(blinked.creatures.size() == 1);
    CHECK(blinked.creatures[0] == before.creatures[0]);
    CHECK(at(shut, nullptr).creatures.empty());
    const Sight still = at(shut + 1, &blinked);
    REQUIRE(still.creatures.size() == 1);
    CHECK(still.creatures[0].at == before.creatures[0].at);
    // Once its eyes open, it's seen where it is.
    const Sight after = at(open, &still);
    REQUIRE(after.creatures.size() == 1);
    CHECK(after.creatures[0].at == crawlerAt(world, 0).pos);
    // In the light, a blink hides nothing.
    crawlerAt(world, 0).pos = Vec2{least - 20.0f, 0.0f};
    const Sight lit = at(shut, nullptr);
    REQUIRE(lit.creatures.size() == 1);
    CHECK(lit.creatures[0].at == crawlerAt(world, 0).pos);
}

TEST_CASE("What the bot sees the look draws, at the edges, at every "
          "flicker of the lamp and every jolt of the view") {
    const Tuning tuning;
    World world = playingWorld(tuning);
    world.clock = clockAt(8, 30);
    world.caver.pos = Vec2{13.3f, -7.6f};
    const int64_t steps = 4321;
    const Drawn least = leastDrawn(world, world.caver.pos, steps);
    const float eyes = eyesReach(least.light);
    // Places at the edges: either side of the light's edge and of the
    // eyes', all round, and either side of the view's edges, as the bot
    // counts them.
    std::vector<Vec2> places;
    for (int32_t k = 0; k < 64; ++k) {
        const Vec2 way = fromAngle(static_cast<float>(k) * kTau / 64.0f);
        for (float edge : {least.light, eyes}) {
            for (float off : {-0.25f, 0.25f}) {
                places.push_back(least.lamp + way * (edge + off));
            }
        }
    }
    const Vec2 low = least.corner + Vec2{least.inset, least.inset};
    const Vec2 high = least.corner + Vec2{kViewWidth - least.inset,
                                          kViewHeight - least.inset};
    for (float off : {-0.25f, 0.25f}) {
        places.push_back(Vec2{low.x + off, world.caver.pos.y});
        places.push_back(Vec2{high.x + off, world.caver.pos.y});
        places.push_back(Vec2{world.caver.pos.x, low.y + off});
        places.push_back(Vec2{world.caver.pos.x + 100.0f, high.y + off});
    }
    const float share = flickerShare(world);
    int32_t seen = 0;
    for (size_t i = 0; i < places.size(); ++i) {
        const auto id = static_cast<int32_t>(i) + 1;
        const Glimpse bot = glimpseOf(least, places[i], id);
        const bool ring = ringShows(least, places[i], kTellNarrowest);
        seen += bot == Glimpse::Seen ? 1 : 0;
        for (float wobble : {-1.0f, -0.5f, 0.0f, 0.5f, 0.999f}) {
            for (float x = -kMostJolt; x <= kMostJolt; x += 1.0f) {
                for (float y : {-kMostJolt, 0.0f, kMostJolt}) {
                    Drawn look = least;
                    look.corner = least.corner + Vec2{x, y};
                    look.inset = 0.0f;
                    look.light =
                        world.lamp.reach * (1.0f + wobble * share);
                    CAPTURE(i);
                    if (bot == Glimpse::Seen) {
                        CHECK(glimpseOf(look, places[i], id) ==
                              Glimpse::Seen);
                    }
                    if (ring) {
                        CHECK(ringShows(look, places[i], kTellNarrowest));
                    }
                }
            }
        }
    }
    // Some of the places are seen, and some aren't.
    CHECK(seen > 0);
    CHECK(seen < static_cast<int32_t>(places.size()));
}
