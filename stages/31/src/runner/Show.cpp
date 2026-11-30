// The runner's show command, carried out, as Show.h says.
#include "Show.h"
#include <algorithm>   // std::min, for the lamp's level once trimmed, and
                       // std::find, for a supply in the hand
#include <cstddef>     // std::size_t, for places
#include <cstdio>      // std::printf, for what it shows
#include <optional>    // std::optional, for a run that can't be replayed
#include <vector>      // std::vector, for lists of cards and choices
#include "RunReplay.h"
#include "ShowChoices.h"
#include "rules/Map.h"
#include "rules/Run.h"
#include "words/Journal.h"
#include "words/Words.h"

namespace runner
{

// From Chapter 28, every word a player is told that the screens say too is
// the words part's, so the show copies none of them
using namespace words;

namespace
{

// From Chapter 28: what the show learns as it replays the record, choice by
// choice: the Field Journal the record's own fights make, as the game's
// would be for a caver who had played nothing before the run, and where
// the last choice's events start
struct Learned
{
    Journal journal;
    std::size_t last = 0;
};

// Notes a choice the replay made in what's learned, as docs/JOURNAL.md
// says the game notes it: one made in a fight, or that starts one
void learn(Learned& learned, const rules::Run& run,
           const rules::FightView& before, std::size_t first,
           const rules::Catalog& catalog)
{
    learned.last = first;
    const std::vector<rules::Event>& all = run.events();
    const std::vector<rules::Event> made(
        all.begin() + static_cast<std::ptrdiff_t>(first), all.end());
    bool started = false;
    for (const rules::Event& event : made)
    {
        started = started || event.kind == rules::EventKind::FightStarted;
    }
    if ((!before.enemies.empty() || started) && run.fight() != nullptr)
    {
        noteFight(learned.journal, before, made, run.fight()->view(),
                  catalog);
    }
}

// Prints a line of text, with "\n" after it
void say(const std::string& text)
{
    std::printf("%s\n", text.c_str());
}

// A count of things, with its noun, as in "1 card" and "5 cards"
std::string counted(std::size_t count, const std::string& noun)
{
    return std::to_string(count) + " " + noun + (count == 1 ? "" : "s");
}

// Prints these cards under a heading, each with its place and its words
void sayCards(const std::string& heading, const std::vector<std::string>& ids,
              const rules::Catalog& catalog)
{
    say(heading);
    for (std::size_t place = 0; place < ids.size(); ++place)
    {
        say("  " + std::to_string(place) + "  " +
            cardWords(ids[place], catalog));
    }
    say("");
}

// Prints a pile of a fight under its heading, each card once, with how
// many of it there are, in the order they first come
void sayPile(const std::string& heading, const std::vector<rules::Card>& pile,
             const rules::Catalog& catalog)
{
    say(heading);
    std::vector<std::string> ids;
    std::vector<int> counts;
    for (const rules::Card& card : pile)
    {
        std::size_t at = 0;
        while (at < ids.size() && ids[at] != card.id)
        {
            ++at;
        }
        if (at == ids.size())
        {
            ids.push_back(card.id);
            counts.push_back(0);
        }
        ++counts[at];
    }
    for (std::size_t at = 0; at < ids.size(); ++at)
    {
        say("  " + std::to_string(counts[at]) + " x " +
            cardWords(ids[at], catalog));
    }
    say("");
}

// Prints the fight the run is in, as the card table shows it, its
// intentions as the journal has seen them, and from Chapter 28, what the
// last choice's events changed the Light by, and why
void sayFight(const rules::FightView& view, int level,
              const rules::Catalog& catalog, const Journal& journal,
              const std::vector<rules::Event>& last)
{
    say("In a fight on level " + std::to_string(level) + ", in " +
        zoneName(level) + ", in turn " + std::to_string(view.turn) + ".");
    say("");
    say("You");
    say("  " + healthWords(view));
    say("  " + guardWords(view));
    say("  " + staminaWords(view));
    for (const rules::Status status : rules::STATUSES)
    {
        if (view.statuses[status] > 0)
        {
            say("  " + statusWords(status, view.statuses[status], true));
        }
    }
    for (const rules::Find& find : view.finds)
    {
        say("  " + findWords(find, catalog));
    }
    for (const rules::Card& gear : view.inPlay)
    {
        say("  " + gearWords(gear, catalog));
    }
    say("");
    say("The lamp");
    say("  " + lightWords(view));
    std::vector<std::string> changes;
    for (const rules::Event& event : last)
    {
        const std::string said = lightChangeWords(event, view, catalog);
        if (!said.empty())
        {
            changes.push_back(said);
        }
    }
    if (!changes.empty())
    {
        say("  What changed the Light in your last choice:");
        for (const std::string& change : changes)
        {
            say("    " + change);
        }
    }
    say("");
    say("Enemies, from the left, each with its place");
    for (std::size_t place = 0; place < view.enemies.size(); ++place)
    {
        const rules::EnemyView& enemy = view.enemies[place];
        const int at = static_cast<int>(place);
        const std::string name = enemyName(view, at, catalog);
        if (enemy.health <= 0)
        {
            say("  " + std::to_string(at) + "  " + name + ": dead.");
            continue;
        }
        say("  " + std::to_string(at) + "  " + name + ": " +
            std::to_string(enemy.health) + " of " +
            std::to_string(enemy.maxHealth) + " health, Guard " +
            std::to_string(enemy.guard) + ".");
        say("     " + intentionWords(view, at, catalog, journal));
        for (const rules::Status status : rules::STATUSES)
        {
            if (enemy.statuses[status] > 0)
            {
                say("     " +
                    statusWords(status, enemy.statuses[status], false));
            }
        }
    }
    say("");

    // From Chapter 31, a supply's line says it's one, as the table marks it
    say("Your hand, " + counted(view.hand.size(), "card") +
        ", each with its place");
    for (std::size_t place = 0; place < view.hand.size(); ++place)
    {
        const rules::Card& card = view.hand[place];
        const bool supply =
            std::find(view.supplies.begin(), view.supplies.end(),
                      card.number) != view.supplies.end();
        say("  " + std::to_string(place) + "  " +
            cardWords(card.id, catalog) +
            (supply ? std::string(" ") + SUPPLY + "." : ""));
    }
    say("");
    sayPile("Draw pile: " + counted(view.drawPile.size(), "card") +
                ". Its order is secret",
            view.drawPile, catalog);
    sayPile("Discard pile: " + counted(view.discardPile.size(), "card"),
            view.discardPile, catalog);
    sayPile("Used up: " + counted(view.usedUpPile.size(), "card") +
                ", out for the rest of the fight",
            view.usedUpPile, catalog);
}

// Prints the hero as the run's bar shows it between fights, and the deck,
// and from Chapter 31 what the pack holds, and each card the last choice's
// events packed
void sayHero(const rules::RunView& view, const rules::Catalog& catalog,
             const std::vector<rules::Event>& last)
{
    say("You");
    say("  " + std::to_string(view.health) + " of " +
        std::to_string(view.maxHealth) + " health, and " +
        std::to_string(view.silver) + " silver.");
    say("  The lamp's level is " + std::to_string(view.lamp) +
        ": each fight starts at Light " + std::to_string(view.lamp) + ".");
    for (const rules::Find& find : view.finds)
    {
        say("  " + findWords(find, catalog));
    }
    say("");
    sayCards("Your deck, " + counted(view.deck.size(), "card") +
                 ", each with its place",
             view.deck, catalog);
    say(packWords(view, catalog));
    for (const rules::Event& event : last)
    {
        const std::string packed = packedWords(event, catalog);
        if (!packed.empty())
        {
            say("  " + packed);
        }
    }
    say("");
}

// Prints the map, from the level below the hero's down to the bottom, as
// far as the lamplight reaches
void sayMap(const rules::RunView& view)
{
    say("The map, below you, as far as the lamplight reaches, " +
        counted(static_cast<std::size_t>(view.sight), "level") +
        " down, and the bottom. Each place is its column, its kind, or ? "
        "where the light doesn't reach, and the columns it leads to below");
    for (int level = view.level + 1; level <= rules::BOSS_LEVEL; ++level)
    {
        std::string line;
        for (const rules::PlaceView& place : view.map)
        {
            if (place.level != level)
            {
                continue;
            }
            std::string next;
            for (const int column : place.next)
            {
                next += (next.empty() ? "" : " ") + std::to_string(column);
            }
            line += (line.empty() ? "" : ", ") +
                    std::to_string(place.column) + " " + placeLabel(place) +
                    (next.empty() ? "" : " (to " + next + ")");
        }
        say("  Level " + std::to_string(level) + ", " + zoneName(level) +
            ": " + line);
    }
    say("");
}

// Prints what the place the hero is at offers, by its phase
void sayPlace(const rules::RunView& view, const content::Content& data)
{
    const rules::Catalog& catalog = data.catalog;
    switch (view.phase)
    {
    case rules::RunPhase::Reward:
        // From Part 5's review, why taking none can be right is the
        // words part's, as the reward's screen says it
        sayCards("Choose a card for your deck, or none. " + skipWords(),
                 view.offer, catalog);

        // From Chapter 31, what packing one of them does
        say(packingWords());
        say("");
        break;
    case rules::RunPhase::Camp:
        say("Camp: there's time for one thing before you go on");
        say("  Rest: heal up to " +
            std::to_string(data.tuning.run.restHeal) + " health.");
        say("  Mend a card: make one card its mended form.");
        say(view.lamp >= rules::MAX_LIGHT
                ? "  Trim the lamp: it burns as bright as it can."
                : "  Trim the lamp: raise its level by " +
                      std::to_string(data.tuning.run.trim) + ", to " +
                      std::to_string(std::min(view.lamp + data.tuning.run.trim,
                                              rules::MAX_LIGHT)) +
                      ".");
        say("");
        break;
    case rules::RunPhase::Trader:
        say("A trader's cards, each with its place and price");
        for (std::size_t at = 0; at < view.stock.cards.size(); ++at)
        {
            const rules::Ware& ware = view.stock.cards[at];
            say("  " + std::to_string(at) + "  " +
                (ware.sold ? "Sold. "
                           : std::to_string(ware.price) + " silver. ") +
                cardWords(ware.id, catalog));
        }
        say("");
        say("Its finds, each with its place and price");
        for (std::size_t at = 0; at < view.stock.finds.size(); ++at)
        {
            const rules::Ware& ware = view.stock.finds[at];
            say("  " + std::to_string(at) + "  " +
                (ware.sold ? "Sold. "
                           : std::to_string(ware.price) + " silver. ") +
                findWords(rules::Find{ware.id}, catalog));
        }
        say("");
        say(view.stock.left
                ? "You've left a card behind here, which you can do once."
                : "Leave a card behind: " +
                      std::to_string(view.stock.leavePrice) +
                      " silver, once a visit.");
        say("");
        break;
    case rules::RunPhase::Discovery:
    {
        const rules::DiscoveryDef* def =
            catalog.findDiscovery(view.discovery);
        if (def == nullptr)
        {
            break;
        }
        say("A discovery: " + def->name);
        say("  " + def->text);
        say("");
        say("Its options, each with its place");
        for (std::size_t at = 0; at < def->options.size(); ++at)
        {
            say("  " + std::to_string(at) + "  " + def->options[at].text);
        }
        say("");
        break;
    }
    default:
        break;
    }
}

}

int show(const content::Content& data, const std::string& path,
         const std::string& text)
{
    Learned learned;
    const std::optional<rules::Run> run = replayedRun(
        data, path, text,
        [&learned, &data](const rules::Run& made,
                          const rules::FightView& before, std::size_t first)
        { learn(learned, made, before, first, data.catalog); });
    if (!run.has_value())
    {
        return 1;
    }
    const rules::RunView view = run->view();
    const rules::Catalog& catalog = data.catalog;
    say("Wickdown, the run from seed " + std::to_string(run->seed()) +
        ", after " + counted(run->choices().size(), "choice") + ".");
    if (view.phase == rules::RunPhase::Won)
    {
        say("The run has ended: you won, with the boss beaten at the "
            "bottom of the cave.");
    }
    else if (view.phase == rules::RunPhase::Lost)
    {
        say("The run has ended: you lost, as your health reached 0 on "
            "level " + std::to_string(view.level) + ".");
    }
    else if (view.level == 0)
    {
        say("You're at the cave's mouth, above level 1.");
    }
    else
    {
        say("You're on level " + std::to_string(view.level) + ", in " +
            zoneName(view.level) + ", in column " +
            std::to_string(view.column) + ".");
    }
    say("");
    const std::vector<rules::Event>& all = run->events();
    const std::vector<rules::Event> last(
        all.begin() + static_cast<std::ptrdiff_t>(learned.last), all.end());
    if (view.phase == rules::RunPhase::Fight && run->fight() != nullptr)
    {
        sayFight(run->fight()->view(), view.level, catalog, learned.journal,
                 last);
    }
    else if (view.phase != rules::RunPhase::Won &&
             view.phase != rules::RunPhase::Lost)
    {
        sayHero(view, catalog, last);
        if (view.phase == rules::RunPhase::Map)
        {
            sayMap(view);
        }
        sayPlace(view, data);
    }
    sayChoices(*run, catalog);
    return 0;
}

}
