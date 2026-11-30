// Our own test of a supply offered on a discovery's journal page, from
// Chapter 31's review, beside the browser check's live run, which packs
// from a fight's offer: the game shows both offers on the same reward
// screen, picked from the View, so what differs is only the rules' way into
// the offer, which this holds to packing, with the real data.
#include <algorithm> // std::find, for a Choice among those allowed
#include <cstddef>   // std::size_t, for places among the cards offered
#include <cstdint>   // std::uint32_t, for seeds
#include <optional>  // std::optional, for a record read back
#include <string>    // std::string, for ids
#include <vector>    // std::vector, for choices, offers and events
#include "doctest/doctest.h"
#include "bot/Bot.h"
#include "rules/Record.h"
#include "rules/Run.h"
#include "../contracts/Chapter16Helpers.h"
#include "../contracts/Chapter28Helpers.h"
#include "../contracts/DataHelpers.h"

using namespace rules;

namespace
{

// The discovery whose option offers cards to choose from
constexpr const char* JOURNAL_PAGE = "journal_page";

// Makes the bot's next choice in the run, as a batch's run makes it
void botChooses(Run& run, const Catalog& catalog)
{
    const std::vector<Choice> legal = run.allowed();
    REQUIRE_FALSE(legal.empty());
    REQUIRE(run.apply(run.state().phase == RunPhase::Fight
                          ? bot::chooseInFight(run.fight()->view(), legal,
                                               catalog)
                          : bot::chooseInRun(run.view(), legal, catalog)));
}

// Whether the run is over
bool over(const Run& run)
{
    return run.state().phase == RunPhase::Won ||
           run.state().phase == RunPhase::Lost;
}

// The place of the journal page's option that offers cards
int offeringOption(const Catalog& catalog)
{
    const DiscoveryDef* page = catalog.findDiscovery(JOURNAL_PAGE);
    REQUIRE(page != nullptr);
    for (std::size_t option = 0; option < page->options.size(); ++option)
    {
        for (const Outcome& outcome : page->options[option].outcomes)
        {
            if (outcome.kind == OutcomeKind::PickCard)
            {
                return static_cast<int>(option);
            }
        }
    }
    FAIL("The journal page has no option that offers cards");
    return 0;
}

}

TEST_CASE("A run of the real data packs a Used-up card a journal page "
          "offers, and carries it into its next fight")
{
    const Catalog& catalog = realData().catalog;
    const int study = offeringOption(catalog);
    bool found = false;
    for (std::uint32_t seed = 1; seed <= 300 && !found; ++seed)
    {
        // The bot plays the run to a journal page, where the option that
        // offers cards is taken
        Run run(catalog, runSetup(seed));
        for (int made = 0; made < 5000 && !over(run); ++made)
        {
            if (run.state().phase == RunPhase::Discovery &&
                run.state().discovery == JOURNAL_PAGE)
            {
                break;
            }
            botChooses(run, catalog);
        }
        if (over(run) || run.state().phase != RunPhase::Discovery)
        {
            continue;
        }
        REQUIRE(run.apply(Choice::option(study)));
        REQUIRE(run.state().phase == RunPhase::Reward);
        int place = -1;
        const std::vector<std::string> offer = run.state().offer;
        for (std::size_t card = 0; card < offer.size() && place < 0; ++card)
        {
            place = catalog.findCard(offer[card])->usedUp
                        ? static_cast<int>(card)
                        : -1;
        }
        if (place < 0)
        {
            continue;
        }
        found = true;
        CAPTURE(seed);

        // Packed from the page's offer, as from a fight's
        const std::string id = offer[static_cast<std::size_t>(place)];
        const std::vector<Choice> allowed = run.allowed();
        CHECK(std::find(allowed.begin(), allowed.end(),
                        Choice::packCard(place)) != allowed.end());
        const std::vector<Event> made = choose(run, Choice::packCard(place));
        REQUIRE(made.size() == 1);
        CHECK(made[0].kind == EventKind::CardPacked);
        CHECK(made[0].id == id);
        CHECK(run.state().pack == std::vector<std::string>{id});
        CHECK(run.state().phase == RunPhase::Map);

        // Its next fight starts with it in the hand, as a supply
        for (int step = 0; step < 100 && !over(run) &&
                           run.state().phase != RunPhase::Fight;
             ++step)
        {
            botChooses(run, catalog);
        }
        REQUIRE(run.state().phase == RunPhase::Fight);
        const FightState& fight = run.fight()->state();
        REQUIRE(fight.supplies.size() == 1);
        REQUIRE_FALSE(fight.hand.empty());
        CHECK(fight.hand[0] == Card{id, fight.supplies[0]});

        // and its record, saved and loaded, is the run it is
        const std::optional<Record> saved =
            Record::fromText(run.record().toText());
        REQUIRE(saved.has_value());
        Run again(catalog, runSetup(seed));
        REQUIRE(replay(again, *saved));
        CHECK(again.hash() == run.hash());
    }
    CHECK(found);
}
