// Our own test that every mended card in the real data is better than the
// card it's mended from, as the owner decided after Round 2 of the balance,
// since that's what mending is for. Better is measured here, field by field,
// as the comment on betterThan() says, with no fight played, and from Part
// 5's review a hit or a gain of Guard keeps its times.
#include <cstddef>   // std::size_t, for places in lists
#include <string>    // std::string, for what's no better
#include <vector>    // std::vector, for effects, triggers and perks
#include "doctest/doctest.h"
#include "rules/Card.h"
#include "rules/Effect.h"
#include "rules/Status.h"
#include "../contracts/DataHelpers.h"

using namespace rules;

namespace
{

// What a mended card has more of than its plain one, or why it's worse:
// worse is set, with what, as soon as anything of it is less
struct Comparison
{
    bool more = false;
    std::string worse;   // empty unless something is less
};

// An effect's whole amount: its amount times its times
int wholeOf(const Effect& effect)
{
    return effect.amount * effect.times;
}

// Whether an effect's number is added to on each of its times, as Might
// adds to each hit and Footing to each gain of Guard, so its times decide
// what it's worth, and not its whole amount alone
bool countsEachTime(const Effect& effect)
{
    return effect.kind == EffectKind::Damage ||
           effect.kind == EffectKind::Guard;
}

// Compares two lists of effects, the mended one's after the plain one's:
// the same effects in the same order, each of the same kind, target,
// status, card, pile, enemy and condition, with a whole amount no less, and
// from Part 5's review, a Damage or a Guard with the same times, and its
// amount no less. A mended card meant to change a hit's times would need a
// fight case of its own, since nothing here can say which is better
void compareEffects(const std::vector<Effect>& plain,
                    const std::vector<Effect>& mended, const std::string& where,
                    Comparison& comparison)
{
    if (plain.size() != mended.size())
    {
        comparison.worse = where + ": another number of effects";
        return;
    }
    for (std::size_t place = 0; place < plain.size(); ++place)
    {
        Effect same = mended[place];
        same.amount = plain[place].amount;
        same.times = plain[place].times;
        if (!(same == plain[place]))
        {
            comparison.worse = where + ": another effect";
            return;
        }
        if (countsEachTime(plain[place]) &&
            mended[place].times != plain[place].times)
        {
            comparison.worse = where + ": an effect with other times";
            return;
        }
        if (wholeOf(mended[place]) < wholeOf(plain[place]))
        {
            comparison.worse = where + ": an effect that's less";
            return;
        }
        comparison.more =
            comparison.more || wholeOf(mended[place]) > wholeOf(plain[place]);
    }
}

// How the mended card compares with the plain one. It's better when it
// costs no more, is used up only if the plain one is, and is kept if the
// plain one is; its effects, each trigger's at the same moment, and its
// perks of the same kinds are the plain one's, each no less, as above, a
// perk by its amount; and it's more in at least one: it costs less, isn't
// used up, is kept, or an effect's whole amount or a perk's is more
Comparison betterThan(const CardDef& plain, const CardDef& mended)
{
    Comparison comparison;
    if (mended.cost > plain.cost || (mended.usedUp && !plain.usedUp) ||
        (plain.kept && !mended.kept))
    {
        comparison.worse = "it costs more, or is used up, or isn't kept";
        return comparison;
    }
    comparison.more = mended.cost < plain.cost ||
                      (plain.usedUp && !mended.usedUp) ||
                      (mended.kept && !plain.kept);
    compareEffects(plain.effects, mended.effects, "its effects", comparison);
    if (plain.triggers.size() != mended.triggers.size())
    {
        comparison.worse = "another number of triggers";
    }
    for (std::size_t place = 0;
         comparison.worse.empty() && place < plain.triggers.size(); ++place)
    {
        if (plain.triggers[place].moment != mended.triggers[place].moment)
        {
            comparison.worse = "a trigger at another moment";
            break;
        }
        compareEffects(plain.triggers[place].effects,
                       mended.triggers[place].effects, "a trigger's",
                       comparison);
    }
    if (comparison.worse.empty() && plain.perks.size() != mended.perks.size())
    {
        comparison.worse = "another number of perks";
    }
    for (std::size_t place = 0;
         comparison.worse.empty() && place < plain.perks.size(); ++place)
    {
        const Perk& was = plain.perks[place];
        const Perk& now = mended.perks[place];
        if (was.kind != now.kind || now.amount < was.amount)
        {
            comparison.worse = "a perk that's another, or less";
            break;
        }
        comparison.more = comparison.more || now.amount > was.amount;
    }
    return comparison;
}

}

TEST_CASE("Every mended card is better than the card it's mended from")
{
    const Catalog& catalog = realData().catalog;
    int pairs = 0;
    for (const auto& [id, plain] : catalog.cards)
    {
        if (plain.mended.empty())
        {
            continue;
        }
        CAPTURE(id);
        const CardDef* mended = catalog.findCard(plain.mended);
        REQUIRE(mended != nullptr);
        const Comparison comparison = betterThan(plain, *mended);
        CHECK_MESSAGE(comparison.worse.empty(), comparison.worse);
        CHECK_MESSAGE(comparison.more, "it's no more than the plain card");
        ++pairs;
    }
    CHECK(pairs == 73);
}

TEST_CASE("A mended card that hits another number of times is no better, "
          "whatever its whole amount")
{
    // Part 5's review: a Double Jack+ of 16 once against the plain card's 7
    // twice, which with 3 Might deal 19 and 20, and the same of Guard, which
    // Footing adds to as Might does to a hit
    for (const EffectKind kind : {EffectKind::Damage, EffectKind::Guard})
    {
        CAPTURE(static_cast<int>(kind));
        const Target target =
            kind == EffectKind::Damage ? Target::Chosen : Target::Self;
        CardDef plain;
        plain.id = "double";
        plain.effects = {Effect{kind, 7, 2, target}};
        CardDef mended = plain;
        mended.id = "double_mended";
        mended.effects = {Effect{kind, 16, 1, target}};
        CHECK_FALSE(betterThan(plain, mended).worse.empty());
        mended.effects = {Effect{kind, 3, 5, target}};
        CHECK_FALSE(betterThan(plain, mended).worse.empty());
        mended.effects = {Effect{kind, 8, 2, target}};
        CHECK(betterThan(plain, mended).worse.empty());
        CHECK(betterThan(plain, mended).more);
    }

    // A Bleed is no more for coming in more times, nor less, so its whole
    // amount is what's compared
    CardDef plain;
    plain.id = "cut";
    Effect bleed{EffectKind::ApplyStatus, 3, 2, Target::Chosen};
    bleed.status = Status::Bleed;
    plain.effects = {bleed};
    CardDef mended = plain;
    mended.id = "cut_mended";
    bleed.amount = 7;
    bleed.times = 1;
    mended.effects = {bleed};
    CHECK(betterThan(plain, mended).worse.empty());
    CHECK(betterThan(plain, mended).more);
}
