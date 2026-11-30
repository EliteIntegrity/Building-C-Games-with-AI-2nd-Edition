// The helpers for Chapter 16's tests of taking a card back, as
// Chapter16TakeBackHelpers.h gives them.
#include "Chapter16TakeBackHelpers.h"
#include <cstddef>   // std::size_t, for places in a list of events
#include "doctest/doctest.h"
#include "Chapter11Helpers.h"

using namespace rules;

namespace takeback
{

Kept keep(const Fight& fight)
{
    return Kept{fight.state().describe(), fight.view(), fight.events(),
                fight.choices(), fight.hash()};
}

bool sameEvents(const std::vector<Event>& a, const std::vector<Event>& b)
{
    if (a.size() != b.size())
    {
        return false;
    }
    for (std::size_t place = 0; place < a.size(); ++place)
    {
        const Event& x = a[place];
        const Event& y = b[place];
        if (x.kind != y.kind || x.who != y.who || x.amount != y.amount ||
            x.blocked != y.blocked || x.card != y.card ||
            x.status != y.status || x.pile != y.pile ||
            x.parts != y.parts || x.by != y.by || x.id != y.id)
        {
            return false;
        }
    }
    return true;
}

void checkAsKept(const Fight& fight, const Kept& kept)
{
    CHECK(fight.state().describe() == kept.state);
    CHECK(fight.view() == kept.view);
    CHECK(eventTexts(fight.events()) == eventTexts(kept.events));
    CHECK(sameEvents(fight.events(), kept.events));
    CHECK(fight.choices() == kept.choices);
    CHECK(fight.hash() == kept.hash);
}

void takeBackLast(Fight& fight)
{
    const TakeBackRefusal refusal = fight.takeBackRefusal();
    CHECK(refusal.reason == TakeBackReason::None);
    CHECK(refusal.text.empty());
    CHECK(refusal == TakeBackRefusal{});
    REQUIRE(fight.canTakeBack());
    REQUIRE(fight.takeBack());
}

std::vector<Event> tryOut(Fight& fight, const Choice& choice)
{
    const Kept kept = keep(fight);
    const std::vector<Event> made = choose(fight, choice);
    takeBackLast(fight);
    checkAsKept(fight, kept);
    return made;
}

void checkRefused(Fight& fight, TakeBackReason reason, const Card& card,
                  const std::string& text)
{
    const Kept kept = keep(fight);
    const TakeBackRefusal refusal = fight.takeBackRefusal();
    CHECK(refusal.reason == reason);
    CHECK(refusal.card == card);
    CHECK(refusal.text == text);
    CHECK_FALSE(fight.canTakeBack());
    CHECK_FALSE(fight.takeBack());
    checkAsKept(fight, kept);
}

void checkNothingThisTurn(Fight& fight)
{
    checkRefused(fight, TakeBackReason::NothingThisTurn, Card{},
                 "Nothing has been played this turn.");
}

void checkOver(Fight& fight)
{
    REQUIRE(fight.state().over);
    checkRefused(fight, TakeBackReason::FightOver, Card{},
                 "The fight is over.");
}

std::vector<std::string> cardThenBraces(const std::string& id)
{
    return {id, "brace", "brace", "brace", "brace", "brace"};
}

std::string hexOf(std::uint64_t hash)
{
    const std::string digits = "0123456789abcdef";
    std::string text(16, '0');
    for (int place = 15; place >= 0; --place)
    {
        text[static_cast<std::size_t>(place)] = digits[hash % 16];
        hash /= 16;
    }
    return text;
}

}
