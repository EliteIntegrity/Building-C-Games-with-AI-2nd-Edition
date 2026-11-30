// A run played by the bot, as BotRun.h says.
#include "BotRun.h"
#include <cstddef>   // std::size_t, for a card's place in the hand
#include <vector>    // std::vector, for the legal Choices
#include "rules/Card.h"
#include "rules/Choice.h"
#include "rules/Run.h"

namespace runner
{

namespace
{

// The run as it ends, or is stopped, with how and why
BotRun ended(const rules::Run& run, End end, const std::string& why)
{
    BotRun played;
    played.end = end;
    played.level = run.view().level;
    played.hash = run.hash();
    played.record = run.record();
    played.why = why;
    return played;
}

// From Chapter 27: the legal Choices of a fight, as a run played stalling
// hands them to the bot: without the Plays of Attack cards, by the
// catalog's kind, while the hero's health is below their most, as far as
// turn STALL_TURNS, and every one of them otherwise
std::vector<rules::Choice> stalled(const rules::FightView& view,
                                   const std::vector<rules::Choice>& legal,
                                   const rules::Catalog& catalog)
{
    if (view.health >= view.maxHealth || view.turn > STALL_TURNS)
    {
        return legal;
    }
    std::vector<rules::Choice> kept;
    for (const rules::Choice& choice : legal)
    {
        const bool inHand = choice.kind == rules::ChoiceKind::Play &&
                            choice.card >= 0 &&
                            choice.card < static_cast<int>(view.hand.size());
        const rules::CardDef* card =
            inHand ? catalog.findCard(
                         view.hand[static_cast<std::size_t>(choice.card)].id)
                   : nullptr;
        if (card == nullptr || card->kind != rules::CardKind::Attack)
        {
            kept.push_back(choice);
        }
    }
    return kept;
}

}

BotRun playByBot(const content::Content& data, std::uint32_t seed,
                 const bot::Leanings& leanings, bool stall)
{
    const rules::RunSetup setup =
        rules::newRun(data.catalog, data.tuning.run, data.tuning.startingDeck,
                      data.tuning.startingHealth, seed, data.fingerprint);
    rules::Run run(data.catalog, setup);

    // The turn of the fight the run is in, and the choices made in it so
    // far, counting the one about to be made, so that a fight is stopped
    // as its turn MOST_TURNS + 1 starts, or once MOST_TURN_CHOICES have
    // been made in one turn
    int turn = 0;
    int turnChoices = 0;
    for (;;)
    {
        const rules::RunPhase phase = run.state().phase;
        if (phase == rules::RunPhase::Won)
        {
            return ended(run, End::Won, "");
        }
        if (phase == rules::RunPhase::Lost)
        {
            return ended(run, End::Lost, "");
        }
        const std::vector<rules::Choice> legal = run.allowed();
        if (legal.empty())
        {
            return ended(run, End::Stuck, "it had no legal choice");
        }
        rules::Choice choice;
        if (phase == rules::RunPhase::Fight)
        {
            const rules::FightView view = run.fight()->view();
            turnChoices = view.turn == turn ? turnChoices + 1 : 1;
            turn = view.turn;
            if (view.turn > bot::MOST_TURNS)
            {
                return ended(run, End::Endless,
                             "its fight reached turn " +
                                 std::to_string(view.turn));
            }
            if (turnChoices > bot::MOST_TURN_CHOICES)
            {
                return ended(run, End::Endless,
                             "its fight's turn " + std::to_string(turn) +
                                 " reached " +
                                 std::to_string(bot::MOST_TURN_CHOICES) +
                                 " choices");
            }
            // Ending the turn is always legal, so stalling leaves a Choice
            choice = bot::chooseInFight(
                view, stall ? stalled(view, legal, data.catalog) : legal,
                data.catalog);
        }
        else
        {
            turn = 0;
            choice = bot::chooseInRun(run.view(), legal, data.catalog,
                                      leanings);
        }
        if (!run.apply(choice))
        {
            return ended(run, End::Stuck, "it refused the bot's choice");
        }
    }
}

const char* endName(End end)
{
    switch (end)
    {
    case End::Won:
        return "won";
    case End::Lost:
        return "lost";
    case End::Stuck:
        return "stuck";
    case End::Endless:
        return "endless";
    }
    return "";
}

}
