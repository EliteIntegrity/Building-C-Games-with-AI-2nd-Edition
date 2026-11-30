// Chapter 14's tests of the parts in the vocabulary, and that every number's
// parts add up, in every fight: the real foes from many seeds and at each
// kind of Light, the made-up ones with every status, perk and find that
// changes a number, and the golden record. checkEventsAddUp() checks each
// event's parts, and checkIntentionParts() each intention's, as PartCheck.h
// says
#include <cstddef>   // std::size_t, for places in lists
#include <cstdint>   // std::uint32_t, for seeds
#include <fstream>   // std::ifstream, to read the golden record
#include <optional>  // std::optional, for text that may not be a record
#include <sstream>   // std::ostringstream, to read a whole file
#include <string>    // std::string, for ids
#include <vector>    // std::vector, for decks, foes and finds
#include "doctest/doctest.h"
#include "Chapter14Helpers.h"

using namespace rules;

// The choice the simple player makes now, as playSimply() makes it: the
// first card in the hand that it can play, at the first living enemy if it
// needs a target, or the end of the turn if it can play none
static Choice simpleChoice(const Fight& fight)
{
    int target = NO_TARGET;
    const std::vector<Enemy>& enemies = fight.state().enemies;
    for (std::size_t place = 0; place < enemies.size(); ++place)
    {
        if (enemies[place].health > 0)
        {
            target = static_cast<int>(place);
            break;
        }
    }
    const int cards = static_cast<int>(fight.state().hand.size());
    for (int card = 0; card < cards; ++card)
    {
        for (const int aim : {target, NO_TARGET})
        {
            if (fight.canApply(Choice::play(card, aim)))
            {
                return Choice::play(card, aim);
            }
        }
    }
    return Choice::endTurn();
}

// Plays the fight from this setup to its end, as playSimply() does, giving
// up after 1,000 choices, and checks its intentions' parts before each
// choice, and then every event's
static void playChecking(const Catalog& catalog, const FightSetup& setup)
{
    Fight fight(catalog, setup);
    for (int made = 0; made < 1000 && !fight.state().over; ++made)
    {
        checkIntentionParts(fight);
        REQUIRE(fight.apply(simpleChoice(fight)));
    }
    CHECK(fight.state().over);
    checkEventsAddUp(fight, setup);
}

TEST_CASE("A part holds its kind, its amount, and what it comes from")
{
    // Its kinds come in this order, which is the order a number's parts
    // come in
    CHECK(static_cast<int>(PartKind::Base) == 0);
    CHECK(static_cast<int>(PartKind::Status) == 1);
    CHECK(static_cast<int>(PartKind::Dark) == 2);
    CHECK(static_cast<int>(PartKind::Perk) == 3);
    CHECK(static_cast<int>(PartKind::Floor) == 4);

    const Part part;
    CHECK(part.kind == PartKind::Base);
    CHECK(part.amount == 0);
    CHECK(part.status == Status::Might);
    CHECK(part.id.empty());
    CHECK(Part{PartKind::Status, 2, Status::Might} !=
          Part{PartKind::Status, 2, Status::Footing});
    CHECK(Part{PartKind::Perk, 2, Status::Might, "night_eyes"} !=
          Part{PartKind::Perk, 2, Status::Might, "dark_charm"});
    CHECK(Part{PartKind::Dark, 2} != Part{PartKind::Floor, 2});

    // and an event starts with no parts, by the hero and with no id
    const Event event;
    CHECK(event.parts.empty());
    CHECK(event.by == HERO);
    CHECK(event.id.empty());
}

TEST_CASE("Every number's parts add up, against each real foe at each Light")
{
    // The starting deck against the Pale Crawler, two Drip Bats, the Tunnel
    // Worm and the Swarm Mother, from ten seeds, in the Bright, the Dim and
    // the Dark, with no find, the Climbing Gloves' Might, the Old Helmet's
    // Guard or the Glowstone's
    const Catalog catalog = starterCatalog();
    const std::vector<std::vector<std::string>> foes = {
        {"pale_crawler"}, {"drip_bat", "drip_bat"}, {"tunnel_worm"},
        {"swarm_mother"}};
    const std::vector<std::vector<std::string>> finds = {
        {}, {"climbing_gloves"}, {"old_helmet", "glowstone"}};
    for (const std::vector<std::string>& foe : foes)
    {
        for (std::uint32_t seed = 1; seed <= 10; ++seed)
        {
            for (const int light : {6, 2, 0})
            {
                CAPTURE(foe[0]);
                CAPTURE(seed);
                CAPTURE(light);
                FightSetup setup = firstFight();
                setup.enemies = foe;
                setup.seed = seed;
                setup.light = light;
                setup.finds = finds[seed % finds.size()];
                playChecking(catalog, setup);
            }
        }
    }
}

TEST_CASE("Every number's parts add up, with everything that changes one")
{
    // A shuffled deck of cards that give every status, Night Eyes, Guard and
    // hits of 0, against each made-up foe, alone and with others, at each
    // kind of Light, with finds that give Footing, Guard and DarkHitsHarder,
    // or save the hero
    const Catalog catalog = chapter14Catalog();
    const std::vector<std::string> deck = {
        "war_cry", "stance", "tremble", "expose", "rattle", "lower_guard",
        "open_vein", "open_wound", "night_eyes", "pick_swing", "pick_swing",
        "pick_swing", "brace", "poke", "tap", "crouch", "layered_guard",
        "shield_enemy", "double_hit", "build_up", "sweep", "bad_omen",
        "curse_all", "douse", "floodlight"};
    const std::vector<std::vector<std::string>> foes = {
        {"rager"}, {"warden"}, {"shaker"}, {"marker", "rager"},
        {"spider", "glowworm"}, {"eel"}, {"burster", "dummy"},
        {"bramble"}, {"turtle", "leech"}, {"brute", "moth"},
        {"mole"}, {"drummer"}};
    const std::vector<std::vector<std::string>> finds = {
        {}, {"hobnail_boots", "old_helmet"}, {"dark_charm", "cracked_lens"},
        {"scar_charm", "lucky_carabiner"}, {"canary_cage", "watch_fire"}};
    std::uint32_t seed = 0;
    for (const std::vector<std::string>& foe : foes)
    {
        for (const int light : {6, 2, 0})
        {
            CAPTURE(foe[0]);
            CAPTURE(light);
            FightSetup setup = setupWithFinds(deck, foe,
                                              finds[seed % finds.size()]);
            setup.light = light;
            setup.seed = ++seed;
            setup.shuffleDeck = true;
            playChecking(catalog, setup);
        }
    }
}

TEST_CASE("Every number's parts add up in the golden record's fight")
{
    std::ifstream file(std::string(RECORDS_DIR) + "/first_fight.txt",
                       std::ios::binary);
    std::ostringstream text;
    text << file.rdbuf();
    const std::optional<Record> golden = Record::fromText(text.str());
    REQUIRE(golden.has_value());

    const Catalog catalog = starterCatalog();
    Fight fight(catalog, firstFight());
    REQUIRE(replay(fight, *golden));
    CHECK(fight.state().won);
    checkEventsAddUp(fight, firstFight());
}
