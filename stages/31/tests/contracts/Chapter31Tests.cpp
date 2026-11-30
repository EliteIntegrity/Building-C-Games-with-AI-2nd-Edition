// Chapter 31's tests of the pack: what a run's setup may hold, packing a
// card offered, the Choices an offer allows and their record, the bot, which
// never packs, and every golden record, hashed as it was after every choice.
#include <optional>  // std::optional, for a record read back
#include <string>    // std::string, for ids and hashes
#include <vector>    // std::vector, for packs, offers, events and Choices
#include "doctest/doctest.h"
#include "bot/Bot.h"
#include "rules/Record.h"
#include "rules/Run.h"
#include "Chapter16Helpers.h"
#include "Chapter31Helpers.h"
#include "DataHelpers.h"

using namespace rules;

namespace
{

// The run's own events among these, the fights' left out
std::vector<Event> runsOwn(const std::vector<Event>& events)
{
    std::vector<Event> own;
    for (const Event& event : events)
    {
        if (event.kind >= EventKind::RunStarted)
        {
            own.push_back(event);
        }
    }
    return own;
}

// A run's View at an offer of these cards, with the real data's starting
// deck and nothing else, as a player would see it
RunView offerOf(const std::vector<std::string>& offer)
{
    RunView view;
    view.phase = RunPhase::Reward;
    view.health = 50;
    view.maxHealth = 50;
    view.lamp = 6;
    view.deck = starterDeck();
    view.offer = offer;
    return view;
}

// The legal Choices at an offer of three, as Run's allowed() lists them
// there with every card packable: SkipCards, each TakeCard, each PackCard
const std::vector<Choice> OFFER_OF_THREE = {
    Choice::skipCards(), Choice::takeCard(0), Choice::takeCard(1),
    Choice::takeCard(2), Choice::packCard(0), Choice::packCard(1),
    Choice::packCard(2)};

}

TEST_CASE("The pack holds 2, and a run's setup may hold one, as it's checked")
{
    CHECK(PACK_SIZE == 2);
    const content::Content& data = realData();
    CHECK(newRun(data.catalog, data.tuning.run, data.tuning.startingDeck,
                 data.tuning.startingHealth, 7, data.fingerprint)
              .pack.empty());

    const Catalog& catalog = suppliesCatalog();
    RunSetup setup = suppliesSetup({"lamp_oil", "flare"});
    CHECK(checkRunSetup(catalog, setup) == "");
    setup.pack = {"lamp_oil_mended"};
    CHECK(checkRunSetup(catalog, setup) == "");
    setup.pack = {"lamp_oil", "flare", "lamp_oil"};
    CHECK(checkRunSetup(catalog, setup) != "");
    setup.pack = {"lamp_oil", "no_such_card"};
    CHECK(checkRunSetup(catalog, setup) != "");
    setup.pack = {"long_pick"};
    CHECK(checkRunSetup(catalog, setup) != "");
    setup.pack = {"pick_swing"};
    CHECK(checkRunSetup(catalog, setup) != "");

    // The run starts with the setup's pack, in its order, in its state and
    // its View, and says nothing of it but RunStarted
    const Run run(catalog, suppliesSetup({"flare", "lamp_oil"}));
    CHECK(run.state().pack == std::vector<std::string>{"flare", "lamp_oil"});
    CHECK(run.view().pack == run.state().pack);
    REQUIRE(run.events().size() == 1);
    CHECK(run.events()[0].kind == EventKind::RunStarted);
}

TEST_CASE("A Used-up card offered can be packed, while the pack has room")
{
    Run run = atFirstOffer();
    const std::vector<std::string> offer = run.state().offer;
    const int oil = placeOf(offer, "lamp_oil");
    const int flare = placeOf(offer, "flare");
    const int pick = placeOf(offer, "long_pick");
    REQUIRE(oil >= 0);
    REQUIRE(flare >= 0);
    REQUIRE(pick >= 0);
    CHECK(run.canApply(Choice::packCard(oil)));
    CHECK(run.canApply(Choice::packCard(flare)));
    CHECK(refuses(run, Choice::packCard(pick)));
    CHECK(refuses(run, Choice::packCard(-1)));
    CHECK(refuses(run, Choice::packCard(3)));

    // Packing makes one event, CardPacked, of the card, which goes to the
    // end of the pack, not the deck; the offer is gone, and it's the Map
    // phase, as after TakeCard
    const std::vector<std::string> deck = run.state().deck;
    Run skipped = run;
    const std::vector<Event> made = choose(run, Choice::packCard(flare));
    REQUIRE(made.size() == 1);
    CHECK(made[0].kind == EventKind::CardPacked);
    CHECK(made[0].id == "flare");
    CHECK(made[0].who == HERO);
    CHECK(run.state().pack == std::vector<std::string>{"flare"});
    CHECK(run.view().pack == run.state().pack);
    CHECK(run.state().deck == deck);
    CHECK(run.state().offer.empty());
    CHECK(run.state().phase == RunPhase::Map);
    CHECK(refuses(run, Choice::packCard(oil)));

    // A run that packed differs from one that took none, so it hashes
    // differently, and so does it once the next fight starts
    choose(skipped, Choice::skipCards());
    CHECK(run.state().describe() != skipped.state().describe());
    CHECK(run.hash() != skipped.hash());
    choose(run, Choice::path(BOSS_COLUMN));
    choose(skipped, Choice::path(BOSS_COLUMN));
    CHECK(run.hash() != skipped.hash());
}

TEST_CASE("A full pack packs no more, and an offer lists the packs last")
{
    // With room, the packs come after the takes, by place, so every Choice
    // that was there keeps its place
    Run room = atFirstOffer({"lamp_oil"});
    const std::vector<std::string> offer = room.state().offer;
    std::vector<Choice> expected = {Choice::skipCards(), Choice::takeCard(0),
                                    Choice::takeCard(1), Choice::takeCard(2)};
    for (int place = 0; place < 3; ++place)
    {
        if (offer[static_cast<std::size_t>(place)] != "long_pick")
        {
            expected.push_back(Choice::packCard(place));
        }
    }
    CHECK(room.allowed() == expected);

    // Full, the offer allows what it did before Chapter 31
    Run full = atFirstOffer({"lamp_oil", "flare"});
    CHECK(full.allowed() ==
          std::vector<Choice>{Choice::skipCards(), Choice::takeCard(0),
                              Choice::takeCard(1), Choice::takeCard(2)});
    for (int place = 0; place < 3; ++place)
    {
        CHECK(refuses(full, Choice::packCard(place)));
    }

    // Packing is the Reward phase's alone
    Run run(suppliesCatalog(), suppliesSetup());
    CHECK(refuses(run, Choice::packCard(0)));
    choose(run, Choice::path(BOSS_COLUMN));
    REQUIRE(run.state().phase == RunPhase::Fight);
    CHECK(refuses(run, Choice::packCard(0)));
    CHECK(run.fight()->allowed() == run.allowed());
}

TEST_CASE("A pack choice has its own line in a record, and reads back")
{
    Record record;
    record.run = true;
    record.seed = 42;
    record.fingerprint = 0x0123456789abcdefULL;
    record.choices = {Choice::path(2), Choice::packCard(1), Choice::path(1),
                      Choice::packCard(0)};
    const std::string text = record.toText();
    CHECK(text == "run\nversion " + std::to_string(RULES_VERSION) +
                      "\ndata 0123456789abcdef\nseed 42\npath 2\npack 1\n"
                      "path 1\npack 0\n");
    const std::optional<Record> read = Record::fromText(text);
    REQUIRE(read.has_value());
    CHECK(*read == record);
    CHECK(RULES_VERSION == 4);

    // and a run's record holds it, which replays
    Run run = atFirstOffer();
    choose(run, Choice::packCard(placeOf(run.state().offer, "lamp_oil")));
    Run again(suppliesCatalog(), suppliesSetup());
    const std::optional<Record> saved =
        Record::fromText(run.record().toText());
    REQUIRE(saved.has_value());
    CHECK(replay(again, *saved));
    CHECK(again.hash() == run.hash());
}

TEST_CASE("Every golden record hashes as it did, after every choice")
{
    for (const char* name :
         {"bats-1.txt", "browser-2219190621.txt", "first_fight.txt",
          "mother-10.txt", "run-22.txt", "worm-1.txt"})
    {
        CAPTURE(name);
        const std::vector<std::string> saved = savedHashes(name);
        const std::vector<std::string> replayed = replayedHashes(name);
        REQUIRE(saved.size() > 1);
        REQUIRE(replayed.size() == saved.size());
        for (std::size_t made = 0; made < saved.size(); ++made)
        {
            CAPTURE(made);
            CHECK(replayed[made] == saved[made]);
        }
    }
}

TEST_CASE("The bot never packs, at an offer with cards it could pack")
{
    const Catalog& catalog = realData().catalog;
    for (const char* id :
         {"lamp_oil", "flare", "eyes_adjust", "blasting_charge"})
    {
        const CardDef* card = catalog.findCard(id);
        REQUIRE(card != nullptr);
        REQUIRE(card->usedUp);
    }

    // Nothing suits: four of the ten starting cards are attacks, so it wants
    // an attack, and none of Lamp Oil, Flare and Eyes Adjust is one. So it
    // takes none
    const RunView skills = offerOf({"lamp_oil", "flare", "eyes_adjust"});
    CHECK(bot::chooseInRun(skills, OFFER_OF_THREE, catalog) ==
          Choice::skipCards());

    // The suit rule takes the Blasting Charge, an attack, into the deck
    const RunView blast = offerOf({"lamp_oil", "blasting_charge", "flare"});
    CHECK(bot::chooseInRun(blast, OFFER_OF_THREE, catalog) ==
          Choice::takeCard(1));

    // A card it leans towards it takes, and one it never takes it neither
    // takes nor packs
    CHECK(bot::chooseInRun(skills, OFFER_OF_THREE, catalog,
                           {{"flare"}, {}}) == Choice::takeCard(1));
    CHECK(bot::chooseInRun(blast, OFFER_OF_THREE, catalog,
                           {{}, {"blasting_charge"}}) == Choice::skipCards());

    // And in a run, as the run lists its Choices at an offer it could pack
    // from, it never picks a PackCard
    Run run = atFirstOffer();
    REQUIRE(run.allowed().size() > 4);
    const Choice picked =
        bot::chooseInRun(run.view(), run.allowed(), suppliesCatalog());
    CHECK(picked.kind != ChoiceKind::PackCard);
    CHECK(runsOwn(run.events()).back().kind == EventKind::CardsOffered);
}
