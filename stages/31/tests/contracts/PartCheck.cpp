// The checks that every number's parts add up, from Chapter 14, as
// PartCheck.h says. checkEventsAddUp() makes them for every event of every
// fight it follows, which is many thousands of events, so each check
// gathers what's wrong and reports only that, rather than making an
// assertion of each thing that's right
#include "PartCheck.h"
#include <algorithm>   // std::min and std::max, for what Guard and health take
#include <cstddef>     // std::size_t, for places in lists
#include <iterator>    // std::size, for how many statuses there are
#include <string>      // std::string, for what's wrong
#include "TestHelpers.h"

using namespace rules;

namespace
{

// What's wrong with a number's parts, a sentence each
using Problems = std::vector<std::string>;

// Adds this problem to the others, unless what's needed holds
void need(Problems& problems, bool holds, const char* problem)
{
    if (!holds)
    {
        problems.push_back(problem);
    }
}

// Fails the test once for each problem, after what it's about
void report(const Problems& problems, const std::string& about)
{
    for (const std::string& problem : problems)
    {
        FAIL_CHECK(about, ": ", problem);
    }
}

// The place of a status in STATUSES
int placeOf(Status status)
{
    for (std::size_t place = 0; place < std::size(STATUSES); ++place)
    {
        if (STATUSES[place] == status)
        {
            return static_cast<int>(place);
        }
    }
    return -1;
}

// How many of these parts are of this kind
int countOf(const std::vector<Part>& parts, PartKind kind)
{
    int count = 0;
    for (const Part& part : parts)
    {
        count += part.kind == kind ? 1 : 0;
    }
    return count;
}

// The Status parts among these, in their order
std::vector<Part> statusPartsOf(const std::vector<Part>& parts)
{
    std::vector<Part> found;
    for (const Part& part : parts)
    {
        if (part.kind == PartKind::Status)
        {
            found.push_back(part);
        }
    }
    return found;
}

// Whether these are a Bleed's parts: one Status part, for Bleed
bool isBleed(const std::vector<Part>& parts)
{
    return parts.size() == 1 && parts[0].kind == PartKind::Status &&
           parts[0].status == Status::Bleed;
}

// The Status parts a hit has, with these statuses of its attacker and its
// target: the attacker's Might and Shaken, and the target's Exposed
std::vector<Part> hitStatusParts(const StatusPoints& attacker,
                                 const StatusPoints& target)
{
    std::vector<Part> parts;
    if (attacker.might != 0)
    {
        parts.push_back(statusPart(Status::Might, attacker.might));
    }
    if (attacker.shaken > 0)
    {
        parts.push_back(statusPart(Status::Shaken, -SHAKEN_LESS));
    }
    if (target.exposed > 0)
    {
        parts.push_back(statusPart(Status::Exposed, EXPOSED_MORE));
    }
    return parts;
}

// The Status parts a Guard has, with these statuses of its giver: its
// Footing
std::vector<Part> guardStatusParts(const StatusPoints& giver)
{
    std::vector<Part> parts;
    if (giver.footing != 0)
    {
        parts.push_back(statusPart(Status::Footing, giver.footing));
    }
    return parts;
}

// Adds what's wrong with a number's parts, whatever the number, as
// checkParts() says, and gives back what they add up to
int partsProblems(const std::vector<Part>& parts, Problems& problems)
{
    int total = 0;
    for (std::size_t place = 0; place < parts.size(); ++place)
    {
        const Part& part = parts[place];
        if (place > 0)
        {
            const Part& last = parts[place - 1];
            need(problems,
                 static_cast<int>(last.kind) <= static_cast<int>(part.kind),
                 "a part comes after one of a later kind");
            need(problems,
                 last.kind != PartKind::Status ||
                     part.kind != PartKind::Status ||
                     placeOf(last.status) < placeOf(part.status),
                 "the Status parts aren't in the order of STATUSES, or a "
                 "status has two");
        }
        need(problems, part.kind == PartKind::Base || part.amount != 0,
             "a part that isn't a Base part is 0");
        need(problems,
             part.kind == PartKind::Status || part.status == Status::Might,
             "a part that isn't a Status part has a status");
        need(problems, (part.kind == PartKind::Perk) == !part.id.empty(),
             "a part has an id but isn't a Perk part, or the other way "
             "round");
        if (part.kind == PartKind::Floor)
        {
            need(problems, total < 0,
                 "a Floor part where the parts before it don't add up to "
                 "less than 0");
            need(problems, part.amount == -total,
                 "a Floor part that doesn't bring the parts before it up to "
                 "0");
        }
        total += part.amount;
    }
    need(problems, countOf(parts, PartKind::Base) <= 1, "two Base parts");
    need(problems, countOf(parts, PartKind::Dark) <= 1, "two Dark parts");
    need(problems, countOf(parts, PartKind::Floor) <= 1, "two Floor parts");
    need(problems, total >= 0, "the parts add up to less than 0");
    return total;
}

// Adds what's wrong with a Damaged event's health lost, from what got past
// Guard: it's all of that, or as much health as there was, or one less than
// that when a find kept the hero at 1
void lostProblems(const Event& event, const Before& before, int past,
                  Problems& problems)
{
    const int lost = std::min(before.health, std::max(past, 0));
    const bool saved = event.who == HERO && lost > 0 &&
                       lost == before.health &&
                       event.amount == before.health - 1;
    if (event.amount != lost && !saved)
    {
        problems.push_back("the health lost isn't what got past Guard, " +
                           std::to_string(past) + ", with " +
                           std::to_string(before.health) + " health left");
    }
}

// Adds what's wrong with a Bleed's Damaged event: it's from its holder,
// with no id, its one part is its holder's Bleed, and no Guard took any
void bleedProblems(const Event& event, const Before& before, int total,
                   Problems& problems)
{
    need(problems, event.by == event.who, "a Bleed's by isn't its holder");
    need(problems, event.id.empty(), "a Bleed has an id");
    need(problems, event.blocked == 0, "Guard blocked a Bleed");
    need(problems, total == before.statuses.bleed,
         "a Bleed's part isn't its holder's Bleed");
    lostProblems(event, before, total, problems);
}

// Adds what's wrong with a hit's Damaged event: its Base part comes first,
// each status's part is as the statuses were, there's a Dark part only for
// an enemy's hit on the hero in the Dark, and Perk parts only for the hero's
// hits in the Dark, and Guard and health took just what they should
void hitProblems(const Event& event, const Before& before, int total,
                 Problems& problems)
{
    need(problems, event.parts.front().kind == PartKind::Base,
         "a hit's parts don't start with its Base part");
    need(problems,
         statusPartsOf(event.parts) ==
             hitStatusParts(before.byStatuses, before.statuses),
         "a hit's Status parts aren't its attacker's Might and Shaken and "
         "its target's Exposed, as they were");
    for (const Part& part : event.parts)
    {
        need(problems,
             part.kind != PartKind::Dark ||
                 (part.amount == DARK_EXTRA_DAMAGE && before.light == 0 &&
                  event.who == HERO && event.by != HERO),
             "a Dark part that isn't DARK_EXTRA_DAMAGE, on an enemy's hit "
             "on the hero in the Dark");
        need(problems,
             part.kind != PartKind::Perk ||
                 (before.light == 0 && event.by == HERO),
             "a Perk part on a hit that isn't the hero's in the Dark");
    }
    const int blocked = std::min(before.guard, total);
    if (event.blocked != blocked)
    {
        problems.push_back("the Guard lost isn't what Guard took of the "
                           "hit, " + std::to_string(blocked));
    }
    lostProblems(event, before, total - blocked, problems);
}

// Adds what's wrong with a GuardGained event: its Base part comes first,
// then only the giver's Footing, and they add up to its amount
void guardProblems(const Event& event, const Before& before, int total,
                   Problems& problems)
{
    need(problems, event.parts.front().kind == PartKind::Base,
         "a Guard's parts don't start with its Base part");
    need(problems,
         statusPartsOf(event.parts) == guardStatusParts(before.byStatuses),
         "a Guard's Status parts aren't its giver's Footing, as it was");
    need(problems,
         countOf(event.parts, PartKind::Dark) == 0 &&
             countOf(event.parts, PartKind::Perk) == 0 &&
             countOf(event.parts, PartKind::Floor) == 0,
         "a Guard has a Dark, Perk or Floor part");
    need(problems, total == event.amount,
         "the Guard gained isn't what its parts add up to");
}

// An event as text for a failed check: its kind, as a name for the two that
// have parts and as a number for the rest, and its who, amount, blocked, by,
// id and parts
std::string aboutEvent(const Event& event)
{
    std::string kind = "event " + std::to_string(static_cast<int>(event.kind));
    if (event.kind == EventKind::Damaged)
    {
        kind = "Damaged";
    }
    else if (event.kind == EventKind::GuardGained)
    {
        kind = "GuardGained";
    }
    return kind + ", who " + std::to_string(event.who) + ", amount " +
           std::to_string(event.amount) + ", blocked " +
           std::to_string(event.blocked) + ", by " +
           std::to_string(event.by) + ", id \"" + event.id + "\", parts [" +
           partsText(event.parts) + "]";
}

}

int checkParts(const std::vector<Part>& parts)
{
    Problems problems;
    const int total = partsProblems(parts, problems);
    report(problems, "the parts [" + partsText(parts) + "]");
    return total;
}

void checkEventParts(const Event& event, const Before& before)
{
    Problems problems;
    if (event.kind == EventKind::LightChanged)
    {
        // From Chapter 28, a LightChanged says who changed the Light, and
        // with what, as Event.h says, but it has no parts
        need(problems, event.parts.empty() && event.by >= HERO &&
                           event.by < before.enemies,
             "a LightChanged has parts, or a by that's no one in the fight");
    }
    else if (event.kind != EventKind::Damaged &&
             event.kind != EventKind::GuardGained)
    {
        need(problems, event.parts.empty() && event.by == HERO &&
                           event.id.empty(),
             "an event that's neither Damaged nor GuardGained has parts, a "
             "by or an id");
    }
    else if (event.parts.empty())
    {
        problems.push_back("a Damaged or GuardGained event has no parts");
    }
    else
    {
        need(problems,
             event.by == HERO || (event.by >= 0 && event.by < before.enemies),
             "its by is no one in the fight");
        const int total = partsProblems(event.parts, problems);
        if (event.kind == EventKind::GuardGained)
        {
            guardProblems(event, before, total, problems);
        }
        else if (isBleed(event.parts))
        {
            bleedProblems(event, before, total, problems);
        }
        else
        {
            hitProblems(event, before, total, problems);
        }
    }
    if (!problems.empty())
    {
        report(problems, aboutEvent(event));
    }
}

void checkIntentionParts(const Fight& fight)
{
    const FightView view = fight.view();
    for (std::size_t place = 0; place < view.enemies.size(); ++place)
    {
        const EnemyView& enemy = view.enemies[place];
        const Intention& intention = enemy.intention;
        Problems problems;
        if (!intention.amount.has_value())
        {
            need(problems, intention.parts.empty(),
                 "an intention with no number has parts");
        }
        else if (intention.parts.empty())
        {
            problems.push_back("an intention with a number has no parts");
        }
        else
        {
            need(problems,
                 partsProblems(intention.parts, problems) ==
                     *intention.amount,
                 "an intention's parts don't add up to its number");
            need(problems, intention.parts.front().kind == PartKind::Base,
                 "an intention's parts don't start with its Base part");
            need(problems,
                 countOf(intention.parts, PartKind::Dark) == 0 &&
                     countOf(intention.parts, PartKind::Perk) == 0,
                 "an intention has a Dark or a Perk part");
            const std::vector<Part> statuses =
                intention.kind == MoveKind::Attack
                    ? hitStatusParts(enemy.statuses, view.statuses)
                    : guardStatusParts(enemy.statuses);
            need(problems, statusPartsOf(intention.parts) == statuses,
                 "an intention's Status parts aren't as a hit's on the hero, "
                 "or a Guard's, would be now");
        }
        if (!problems.empty())
        {
            report(problems, "the intention of the enemy at " +
                                 std::to_string(place) + ", parts [" +
                                 partsText(intention.parts) + "]");
        }
    }
}
