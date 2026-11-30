// The reader of cards.json, as docs/DATA.md gives it: each card, its
// effects, its rarity and its mended form, and a gear card's triggers and
// perks.
#include <cstddef>   // std::size_t, for places in lists
#include <map>       // std::map, for the cards' rarities as they're written
#include "Fields.h"
#include "Read.h"
#include "Words.h"

namespace content
{

namespace
{

// Reads a gear card's triggers and perks, either of which may be left out,
// for none. Returns whether they're fine, which they are when they're left
// out
bool readGear(ObjectReader& card, const KnownIds& known,
              rules::CardDef& made, std::vector<std::string>& notes)
{
    const nlohmann::json* triggers =
        card.optionalList("triggers", "a list of triggers");
    const bool triggersFine =
        card.find("triggers") == nullptr ||
        readTriggers(triggers, known, made.triggers, notes);

    const nlohmann::json* perks = card.optionalList("perks", "a list of perks");
    const bool perksFine = card.find("perks") == nullptr ||
                           readPerks(perks, false, made.perks, notes);
    return triggersFine && perksFine;
}

// Checks what a card's kind allows, once its kind is known: Gear stays in
// play, so it can't be used up, and it needs a trigger or a perk to do
// anything there; and only Gear has triggers and perks. Returns whether its
// triggers and perks are fine
bool checkKind(ObjectReader& card, rules::CardKind kind,
               const KnownIds& known, rules::CardDef& made,
               std::vector<std::string>& notes)
{
    if (kind == rules::CardKind::Gear)
    {
        if (made.usedUp)
        {
            card.note("it's gear, so \"usedUp\" must be false, not true");
        }

        // A list that isn't one is a problem of its own, so then the card
        // isn't told it has none
        const bool gearFine = readGear(card, known, made, notes);
        if (card.leftOutOrEmpty("triggers") && card.leftOutOrEmpty("perks"))
        {
            card.note("it's gear with no triggers and no perks, so it would "
                      "do nothing in play");
        }
        return gearFine;
    }

    bool fine = true;
    for (const char* field : {"triggers", "perks"})
    {
        if (card.find(field) != nullptr)
        {
            card.note("\"" + std::string(field) + "\" isn't a field of " +
                      aOrAn(wordFor(kind, CARD_KINDS)) + " card");
            fine = false;
        }
    }
    return fine;
}

// The rarity of each card in cards.json's list whose rarity is one of its
// words, by its id, as they're both written there, even in cards with
// problems of their own. Of two cards with the same id, the first counts,
// since the second has a problem of its own
using Rarities = std::map<std::string, rules::Rarity>;

// The rarities, as Rarities has them, of the cards in cards.json's list
Rarities writtenRarities(const nlohmann::json& list)
{
    Rarities rarities;
    std::set<std::string> seen;
    for (const nlohmann::json& object : list)
    {
        if (!object.is_object())
        {
            continue;
        }
        const auto id = object.find("id");
        if (id == object.end() || !id->is_string() ||
            !seen.insert(id->get<std::string>()).second)
        {
            continue;
        }
        const auto rarity = object.find("rarity");
        if (rarity != object.end() && rarity->is_string())
        {
            const std::optional<rules::Rarity> meant =
                valueOf(rarity->get_ref<const std::string&>(), RARITIES);
            if (meant.has_value())
            {
                rarities[id->get<std::string>()] = *meant;
            }
        }
    }
    return rarities;
}

// Reads the card's mended form, from Chapter 16, if it has one: a mended
// card in cards.json. A mended card has none, since it has been mended
// already, so with no rarity to go by, it isn't checked at all. Whether the
// card it names is a mended one is judged only when that card's rarity, as
// it's written, is one of its words
void readMended(ObjectReader& card, const std::optional<rules::Rarity>& rarity,
                const KnownIds& known, const Rarities& rarities,
                rules::CardDef& made)
{
    const nlohmann::json* value = card.find("mended");
    if (value == nullptr || !rarity.has_value())
    {
        return;
    }
    if (*rarity == rules::Rarity::Mended)
    {
        card.note("\"mended\" isn't a field of a mended card");
        return;
    }
    made.mended =
        card.namedId("mended", known.cards, "the id of a card in cards.json");
    const auto named = rarities.find(made.mended);
    const bool written = value->is_string() && known.cards != nullptr &&
                         known.cards->count(made.mended) > 0;
    if (written && named != rarities.end() &&
        named->second != rules::Rarity::Mended)
    {
        card.note("\"mended\" names " + shown(*value) + ", which is " +
                  aOrAn(wordFor(named->second, RARITIES)) +
                  " card, not a mended one");
    }
}

// Reads one card, noting what's wrong with it. The usable ids of the cards
// before it are given, so a repeat can be told, and its own is added. Its
// mended form is judged by the rarities of the cards as they're written
rules::CardDef readCard(const nlohmann::json& value,
                        std::set<std::string>& usableIds,
                        const KnownIds& known, const Rarities& rarities,
                        std::vector<std::string>& notes)
{
    rules::CardDef made;
    ObjectReader card(value, "", notes);
    if (!card.isObject())
    {
        return made;
    }
    card.onlyFields({"id", "name", "kind", "rarity", "cost", "text",
                     "effects", "usedUp", "kept", "triggers", "perks",
                     "mended"},
                    "a card");
    made.id = card.id(usableIds, "an earlier card has the same id");
    made.name = card.text("name").value_or("");
    const std::optional<rules::CardKind> kind = card.word("kind", CARD_KINDS);
    made.kind = kind.value_or(made.kind);
    const std::optional<rules::Rarity> rarity = card.word("rarity", RARITIES);
    made.rarity = rarity.value_or(made.rarity);
    made.cost = card.number("cost", 0, MOST_NUMBER).value_or(0);
    const std::optional<std::string> text = card.text("text");
    made.text = text.value_or("");
    const bool effectsFine =
        readEffects(card.list("effects", "a list of effects"), "", true,
                    known, made.effects, notes);
    made.usedUp = card.flag("usedUp");
    made.kept = card.flag("kept");
    readMended(card, rarity, known, rarities, made);

    // With no kind to go by, its triggers and perks aren't checked, not
    // even for being there, and nor is whether it may be used up. Then the
    // text can be compared only when it has neither
    bool gearFine =
        card.find("triggers") == nullptr && card.find("perks") == nullptr;
    if (kind.has_value())
    {
        gearFine = checkKind(card, *kind, known, made, notes);
    }

    // A mistake in the text or anything it's compared with would make them
    // disagree too, so they're compared only when all are otherwise fine
    if (text.has_value() && effectsFine && gearFine)
    {
        checkText(*text, made.effects, made.triggers, made.perks, notes);
    }
    return made;
}

}

void readCards(const Parsed& file, const KnownIds& known,
               rules::Catalog& catalog, std::vector<Problem>& problems)
{
    std::set<std::string> usableIds;
    const Rarities rarities = writtenRarities(file.value);
    for (std::size_t place = 1; place <= file.value.size(); ++place)
    {
        std::vector<std::string> notes;
        const rules::CardDef card = readCard(file.value[place - 1], usableIds,
                                             known, rarities, notes);
        catalog.cards[card.id] = card;
        addProblems(file, "cards.json", place, notes, problems);
    }
}

}
