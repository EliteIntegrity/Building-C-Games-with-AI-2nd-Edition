// The reader of a discovery's options and their outcomes, from Chapter 16,
// as docs/DATA.md gives them
#include <cstddef>   // std::size_t, for places and for counting notes
#include "Fields.h"
#include "Read.h"
#include "Words.h"

namespace content
{

namespace
{

// The most an outcome's amount may be, for one that has one: how many cards
// a pick may offer, the lamp's most, or else the data's most
int mostAmount(rules::OutcomeKind kind)
{
    if (kind == rules::OutcomeKind::PickCard)
    {
        return 5;
    }
    if (kind == rules::OutcomeKind::TrimLamp)
    {
        return rules::MAX_LIGHT;
    }
    return MOST_NUMBER;
}

// Notes that a field the outcome has isn't one of its kind's, as in
// "card" isn't a field of a heal outcome
void notOf(ObjectReader& outcome, const char* field, rules::OutcomeKind kind)
{
    if (outcome.find(field) != nullptr)
    {
        outcome.note("\"" + std::string(field) + "\" isn't a field of " +
                     aOrAn(wordFor(kind, OUTCOME_KINDS)) + " outcome");
    }
}

// Reads one outcome, noting what's wrong with it after its where, such as
// "option 2, outcome 1: ". Readable becomes false when it isn't an object,
// or its do isn't one of its words, since then nothing else of it can be
// judged, but for a field that isn't an outcome's
rules::Outcome readOutcome(const nlohmann::json& value,
                           const std::string& where, const KnownIds& known,
                           bool& readable, std::vector<std::string>& notes)
{
    rules::Outcome made;
    ObjectReader outcome(value, where, notes);
    if (!outcome.isObject())
    {
        readable = false;
        return made;
    }
    outcome.onlyFields({"do", "amount", "card", "find"}, "an outcome");
    const std::optional<rules::OutcomeKind> kind =
        outcome.word("do", OUTCOME_KINDS);
    if (!kind.has_value())
    {
        readable = false;
        return made;
    }
    made.kind = *kind;

    if (outcomeHasAmount(*kind))
    {
        made.amount =
            outcome.number("amount", 1, mostAmount(*kind)).value_or(0);
    }
    else
    {
        notOf(outcome, "amount", *kind);
    }

    if (*kind == rules::OutcomeKind::AddCard)
    {
        made.card = outcome.namedId("card", known.cards,
                                    "the id of a card in cards.json");
    }
    else
    {
        notOf(outcome, "card", *kind);
    }

    // Left out, the find is one of those the hero hasn't got, at random
    if (*kind != rules::OutcomeKind::GainFind)
    {
        notOf(outcome, "find", *kind);
    }
    else if (outcome.find("find") != nullptr)
    {
        made.find = outcome.namedId("find", known.finds,
                                    "the id of a find in finds.json");
    }
    return made;
}

// How many of the outcomes are of either of these kinds
int countOf(const std::vector<rules::Outcome>& outcomes,
            rules::OutcomeKind one, rules::OutcomeKind other)
{
    int count = 0;
    for (const rules::Outcome& outcome : outcomes)
    {
        count += outcome.kind == one || outcome.kind == other ? 1 : 0;
    }
    return count;
}

}

bool outcomeHasAmount(rules::OutcomeKind kind)
{
    switch (kind)
    {
    case rules::OutcomeKind::Heal:
    case rules::OutcomeKind::LoseHealth:
    case rules::OutcomeKind::GainSilver:
    case rules::OutcomeKind::PaySilver:
    case rules::OutcomeKind::PickCard:
    case rules::OutcomeKind::TrimLamp:
        return true;
    case rules::OutcomeKind::GainFind:
    case rules::OutcomeKind::AddCard:
    case rules::OutcomeKind::LeaveCard:
    case rules::OutcomeKind::MendCard:
        break;
    }
    return false;
}

OptionRead readOption(const nlohmann::json& value, std::size_t place,
                      const KnownIds& known,
                      std::vector<std::string>& notes)
{
    const std::string name = "option " + std::to_string(place);
    OptionRead read;
    ObjectReader option(value, name + ": ", notes);
    if (!option.isObject())
    {
        return read;
    }
    option.onlyFields({"text", "outcomes"}, "an option");
    const std::optional<std::string> text = option.text("text");
    read.option.text = text.value_or("");

    // Left out, it has no outcomes, as an option that walks away hasn't.
    // Its outcomes are counted from 1, in the order they're carried out
    const std::size_t before = notes.size();
    const nlohmann::json* outcomes =
        option.optionalList("outcomes", "a list of outcomes");
    read.readable = option.find("outcomes") == nullptr || outcomes != nullptr;
    if (outcomes != nullptr)
    {
        for (std::size_t at = 1; at <= outcomes->size(); ++at)
        {
            const std::string where =
                name + ", outcome " + std::to_string(at) + ": ";
            read.option.outcomes.push_back(readOutcome(
                (*outcomes)[at - 1], where, known, read.readable, notes));
        }
    }
    const bool outcomesFine = notes.size() == before;

    // The hero takes it with one card of their choice, and chooses from the
    // cards it offers once the rest are done
    using Kind = rules::OutcomeKind;
    const std::vector<rules::Outcome>& made = read.option.outcomes;
    if (countOf(made, Kind::LeaveCard, Kind::MendCard) > 1)
    {
        option.note("it has more than one leave_card or mend_card outcome, "
                    "but it's taken with one card");
    }
    if (countOf(made, Kind::PickCard, Kind::PickCard) > 1)
    {
        option.note("it has more than one pick_card outcome, but it can "
                    "offer cards only once");
    }

    // A mistake in the text or an outcome would make them disagree too, so
    // they're compared only when both are otherwise fine
    if (text.has_value() && outcomesFine)
    {
        checkOptionText(*text, made, place, notes);
    }
    return read;
}

}
