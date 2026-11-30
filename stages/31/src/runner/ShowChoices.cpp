// The choices the show command lists, as ShowChoices.h says.
#include "ShowChoices.h"
#include <algorithm>   // std::max, to pad a choice's line
#include <cstddef>     // std::size_t, for places
#include <cstdio>      // std::printf, for the choices
#include <vector>      // std::vector, for the choices and the cards
#include "rules/Choice.h"
#include "rules/Outcome.h"
#include "rules/Record.h"
#include "words/Words.h"

namespace runner
{

// From Chapter 28, the names a choice's words say are the words part's
using namespace words;

namespace
{

// The width the choices' record lines are padded to, before what they do
constexpr std::size_t CHOICE_WIDTH = 14;

// Prints a line of text, with "\n" after it
void say(const std::string& text)
{
    std::printf("%s\n", text.c_str());
}

// A choice as the record writes it, as its line, such as "play 0 1"
std::string lineOf(const rules::Choice& choice)
{
    rules::Record record;
    record.run = true;
    record.choices = {choice};
    std::string text = record.toText();
    text.pop_back();
    return text.substr(text.find_last_of('\n') + 1);
}

// The card's id at this place in a list, or "" if there isn't one
std::string idAt(const std::vector<std::string>& ids, int place)
{
    return place >= 0 && place < static_cast<int>(ids.size())
               ? ids[static_cast<std::size_t>(place)]
               : "";
}

// Whether this choice takes a discovery's option with a MendCard outcome,
// and a card from the deck to mend
bool mendsCard(const rules::Choice& choice, const rules::RunView& view,
               const rules::Catalog& catalog)
{
    const rules::DiscoveryDef* discovery =
        catalog.findDiscovery(view.discovery);
    if (discovery == nullptr || choice.card == rules::NO_CARD ||
        choice.target < 0 ||
        choice.target >= static_cast<int>(discovery->options.size()))
    {
        return false;
    }
    for (const rules::Outcome& outcome :
         discovery->options[static_cast<std::size_t>(choice.target)].outcomes)
    {
        if (outcome.kind == rules::OutcomeKind::MendCard)
        {
            return true;
        }
    }
    return false;
}

// What a choice does, in a few words, as the screen's buttons say it
std::string choiceWords(const rules::Choice& choice, const rules::Run& run,
                        const rules::Catalog& catalog)
{
    using Kind = rules::ChoiceKind;
    const rules::RunView view = run.view();
    const std::string deckCard = cardName(idAt(view.deck, choice.card),
                                          catalog);
    switch (choice.kind)
    {
    case Kind::EndTurn:
        return "End your turn.";
    case Kind::Play:
    {
        const rules::FightView fight = run.fight()->view();
        std::vector<std::string> hand;
        for (const rules::Card& card : fight.hand)
        {
            hand.push_back(card.id);
        }
        const std::string card = cardName(idAt(hand, choice.card), catalog);
        return choice.target == rules::NO_TARGET
                   ? "Play " + card + "."
                   : "Play " + card + " at " +
                         theEnemy(fight, choice.target, catalog) + ".";
    }
    case Kind::Path:
        for (const rules::PlaceView& place : view.map)
        {
            if (place.level == view.level + 1 &&
                place.column == choice.target)
            {
                return place.kind.has_value()
                           ? "Go down to the " + placeLabel(place) + "."
                           : "Go down to a place the light doesn't reach.";
            }
        }
        return "Go down.";
    case Kind::TakeCard:
        return "Take " + cardName(idAt(view.offer, choice.card), catalog) +
               ".";
    case Kind::SkipCards:
        return "Take none of them.";
    case Kind::PackCard:
        // From Chapter 31, with the reward's button's word
        return std::string(PACK) + " " +
               cardName(idAt(view.offer, choice.card), catalog) + ".";
    case Kind::Rest:
        return "Rest.";
    case Kind::Mend:
    {
        // From Chapter 28, what the mend makes, as the camp's deck shows it
        const std::string mend =
            mendWords(idAt(view.deck, choice.card), catalog);
        return mend.empty() ? "Mend " + deckCard + "." : mend;
    }
    case Kind::Trim:
        return "Trim the lamp.";
    case Kind::BuyCard:
    case Kind::BuyFind:
    {
        const bool card = choice.kind == Kind::BuyCard;
        const std::vector<rules::Ware>& wares =
            card ? view.stock.cards : view.stock.finds;
        const auto at = static_cast<std::size_t>(choice.card);
        if (at >= wares.size())
        {
            return "Buy.";
        }
        return "Buy " +
               (card ? cardName(wares[at].id, catalog)
                     : findName(wares[at].id, catalog)) +
               " for " + std::to_string(wares[at].price) + " silver.";
    }
    case Kind::LeaveCard:
        return "Pay " + std::to_string(view.stock.leavePrice) +
               " silver to leave " + deckCard + " behind.";
    case Kind::MoveOn:
        return "Move on, back to the map.";
    case Kind::Option:
    {
        // From Part 5's review, a mend says what it makes of the card, as
        // the discovery's deck shows it
        const std::string mend =
            mendsCard(choice, view, catalog)
                ? mendWords(idAt(view.deck, choice.card), catalog)
                : "";
        if (!mend.empty())
        {
            return "Take option " + std::to_string(choice.target) + ". " +
                   mend;
        }
        return "Take option " + std::to_string(choice.target) +
               (choice.card == rules::NO_CARD ? "" : ", with " + deckCard) +
               ".";
    }
    default:
        return "";
    }
}

}

void sayChoices(const rules::Run& run, const rules::Catalog& catalog)
{
    const std::vector<rules::Choice> allowed = run.allowed();
    if (allowed.empty())
    {
        say("Your choices: none, as the run is over.");
        return;
    }
    say("Your choices, each the line to add to the record to make it, and "
        "what it does");
    for (const rules::Choice& choice : allowed)
    {
        std::string line = lineOf(choice);
        line.resize(std::max(line.size(), CHOICE_WIDTH), ' ');
        say("  " + line + "  " + choiceWords(choice, run, catalog));
    }
}

}
