// Our own tests of the owner's twelfth playtest's change to the cards: at
// each size a card is shown whole, every card in the game has one painting
// size, as wide as the card, but at Chapter 31's shorter reward, and its
// name one place, whatever its words, which still fit; the trader's finds
// hold their words; and a crowded pile's small cards keep theirs inside
// them.
#include <cstddef>   // std::size_t, for places in a pile
#include <map>       // std::map, for how many cards have each painting
#include <string>    // std::string, for ids and words
#include <vector>    // std::vector, for calls and piles
#include "doctest/doctest.h"
#include "rules/Catalog.h"
#include "screen/Palette.h"
#include "screen/run/PlaceScreens.h"
#include "screen/run/RunDraw.h"
#include "screen/table/Cards.h"
#include "screen/table/TableLayout.h"
#include "../../contracts/DataHelpers.h"
#include "../../contracts/RecordingCanvas.h"

using namespace screen::draw;

namespace
{

// The sizes a card is shown whole at: the hand's, which a card picked up,
// a card played and a pile looked through show it at too; a mend's pair,
// as the deck picker hands it to mendFace(), with the card on its left, as
// MendFaceTests.cpp checks; the cards offered after a fight; and the
// trader's wares. A pile too big for the hand's size shows its cards
// small, not whole, as the deck picker does
constexpr Box HAND = {0, 0, screen::table::CARD_WIDTH,
                      screen::table::CARD_HEIGHT};
constexpr Box PAIR = {0, 0, 290, 152};
constexpr Box PAIR_LEFT = {0, 0, 140, 152};
constexpr Box OFFERED = {0, 0, screen::run::OFFER_WIDTH,
                         screen::run::OFFER_HEIGHT};
constexpr Box WARE = {0, 0, screen::run::WARE_WIDTH,
                      screen::run::WARE_HEIGHT};

// How far in from a card's sides its painting is, drawn the card table's
// way, and the run's screens' way, so a painting as wide as the card is
// as wide as they leave
constexpr int TABLE_INSET = 5;
constexpr int RUN_INSET = 8;

// Where a card shown whole is drawn by which way of drawing one
enum class Way
{
    Table,   // the card table's drawCard(), as the hand draws a card
    Mend,    // a mend's pair, mendFace(), the card on its left
    Run,     // the run's screens' drawCard(), as the reward and the trader
};

// What's drawn of one card in its box: its painting, where it was drawn,
// or none; the foot of the banner its name is on; its name's lines; and
// the lines of its words, in order
struct Look
{
    Box painting;
    bool painted = false;
    int bannerFoot = -1;
    std::vector<Call> name;
    std::vector<Call> words;
    Call rarity;
};

// Whether one box is inside another
bool inside(const Box& in, const Box& box)
{
    return in.x >= box.x && in.y >= box.y &&
           in.x + in.width <= box.x + box.width &&
           in.y + in.height <= box.y + box.height;
}

// The card with this id drawn whole in this box, the way this says
RecordingCanvas drawnCard(Way way, const rules::Catalog& catalog,
                          const std::string& id, const Box& box)
{
    RecordingCanvas canvas;
    if (way == Way::Table)
    {
        screen::table::drawCard(canvas, box, rules::Card{id, -1}, catalog,
                                true, false);
    }
    else if (way == Way::Mend)
    {
        screen::run::mendFace(canvas, catalog, id, PAIR, true, false);
    }
    else
    {
        const int lines = box == OFFERED ? screen::run::OFFER_WORD_LINES
                                         : screen::run::WARE_WORD_LINES;
        screen::run::drawCard(canvas, catalog, id, box, true, false, lines);
    }
    return canvas;
}

// What's drawn of this card in this box, from what's on the canvas inside
// it: its painting, its name's banner, the leather of its kind, and the
// lines of its name, in SemiBold, and of its words, in Light, in the
// words' color, each a piece of its name or its text
Look lookOf(const RecordingCanvas& canvas, const Box& box,
            const rules::CardDef& def)
{
    Look look;
    for (const Call& call : canvas.calls())
    {
        if (!inside(call.box, box))
        {
            continue;
        }
        if (call.kind == CallKind::Picture &&
            call.text.rfind("cards/", 0) == 0 && !look.painted)
        {
            look.painting = call.drawn;
            look.painted = true;
        }
        if (call.kind == CallKind::FillBox &&
            call.color == screen::table::cardBanner(def.kind) &&
            look.bannerFoot < 0)
        {
            look.bannerFoot = call.box.y + call.box.height;
        }
        if (call.kind != CallKind::Text)
        {
            continue;
        }
        if (call.weight == Weight::SemiBold &&
            def.name.find(call.text) != std::string::npos &&
            call.text.size() > 2)
        {
            look.name.push_back(call);
        }
        else if (call.weight == Weight::Light &&
                 call.color == screen::TEXT &&
                 def.text.find(call.text) != std::string::npos)
        {
            look.words.push_back(call);
        }
        else if (call.weight == Weight::Light && call.align == Align::Right)
        {
            look.rarity = call;
        }
    }
    return look;
}

// The lines of a card's words, together, with a space between each
std::string joined(const std::vector<Call>& lines)
{
    std::string all;
    for (const Call& line : lines)
    {
        all += (all.empty() ? "" : " ") + line.text;
    }
    return all;
}

// As before playtest 12: the size the card table draws a card's words in,
// Small where its lines fit under a painting of its whole shape on a card
// in this box, and Tiny where they don't. Its painting is inset 5 from the
// card's edge, as wide as that leaves and 3/4 as tall, and the words go 3
// under it, down to 3 from the card's foot, 7 in from its sides
TextSize tableWords(const Canvas& canvas, const rules::CardDef& def,
                    const Box& box)
{
    const int whole = (box.width - 2 * 5) * 3 / 4;
    const int under = box.height - 3 - (5 + whole + 3);
    const int lines = static_cast<int>(
        canvas.wrapText(def.text, box.width - 14, TextSize::Small,
                        Weight::Light)
            .size());
    return lines * canvas.lineHeight(TextSize::Small) <= under
               ? TextSize::Small
               : TextSize::Tiny;
}

// How many cards have each painting's height, as "105: 146", for a
// failure to say
std::string heights(const std::map<int, int>& counted)
{
    std::string said;
    for (const auto& [height, cards] : counted)
    {
        said += std::to_string(height) + ": " + std::to_string(cards) + "; ";
    }
    return said;
}

// What every card drawn at a size has: how many cards have each height of
// painting; how many have none, and of those, how many have words that run
// past the card's foot, so not all of them are drawn on it
struct Found
{
    std::map<int, int> painted;
    int plain = 0;
    int past = 0;
};

// Checks every card in the game drawn whole in this box, the way this
// says: where it says so, every one painted, each painting in one place
// and of one size, and its name's banner's foot in one place; and in every
// card that has a painting, its name in the banner on its foot, and all of
// its words drawn whole, under its painting and inside the card, at the
// size they're drawn in now; and where it says so too, each painting as
// wide as the card. Returns what every card has
Found checkEveryCard(Way way, const Box& box, bool oneSize, bool wide)
{
    const rules::Catalog& catalog = realData().catalog;
    Box painting;
    int foot = -1;
    Found found;
    const Box card = way == Way::Mend ? PAIR_LEFT : box;
    for (const auto& [id, def] : catalog.cards)
    {
        CAPTURE(id);
        const RecordingCanvas canvas = drawnCard(way, catalog, id, box);
        const Look look = lookOf(canvas, card, def);

        // Where a card can have none, one without a painting is counted,
        // and whether its words fit the card at all
        if (!look.painted)
        {
            CHECK_FALSE(oneSize);
            ++found.plain;
            found.past += joined(look.words) != def.text ? 1 : 0;
            continue;
        }

        // Its words, every one, inside the card, at the size they're drawn
        // in now, under its painting, and over its rarity
        REQUIRE_FALSE(look.words.empty());
        CHECK(joined(look.words) == def.text);
        const TextSize size =
            way == Way::Run ? TextSize::Tiny : tableWords(canvas, def, card);
        for (const Call& line : look.words)
        {
            CAPTURE(line.text);
            CHECK(line.size == size);
            CHECK(inside(line.box, card));
            CHECK(line.box.y >= look.painting.y + look.painting.height);
            if (way == Way::Run)
            {
                CHECK(line.box.y + line.box.height <= look.rarity.box.y);
            }
        }

        // Its name on a banner whose foot is the painting's, and where
        // every card's painting is to be one size, its painting the same
        // as every other card's, so its name is in one place too
        ++found.painted[look.painting.height];
        CHECK(look.bannerFoot == look.painting.y + look.painting.height);
        if (foot < 0)
        {
            painting = look.painting;
            foot = look.bannerFoot;
        }
        if (oneSize)
        {
            CHECK(look.painting == painting);
            CHECK(look.bannerFoot == foot);
        }
        if (oneSize && wide)
        {
            // as wide as the card, but for a unit of its shape's rounding
            const int inset = way == Way::Run ? RUN_INSET : TABLE_INSET;
            CHECK(look.painting.width >= card.width - 2 * inset - 1);
        }
        REQUIRE_FALSE(look.name.empty());
        for (const Call& line : look.name)
        {
            CAPTURE(line.text);
            CHECK(line.box.y + line.box.height <= look.bannerFoot);
            CHECK(line.box.y >= look.painting.y);
        }
    }
    CAPTURE(heights(found.painted));
    CHECK((!oneSize || found.painted.size() == 1));
    return found;
}

}

TEST_CASE("From playtest 12, at each size a card is shown whole, every "
          "card's painting is one size, with its name in one place, "
          "whatever its words, and its words fit under it")
{
    // The hand's size, a card picked up, played or in a pile looked
    // through, which was one size before: 105 units tall
    SUBCASE("the hand's")
    {
        const Found found = checkEveryCard(Way::Table, HAND, true, true);
        CHECK(found.plain == 0);
        CHECK(found.painted.begin()->first == 105);
    }

    // The cards offered after a fight, which were one size before too:
    // 145 units tall. From Chapter 31, each card is 16 units shorter, for
    // the room under it for its Pack button and the pack's frame, so every
    // card's painting is still one size, with its name in one place, under
    // it room for the wordiest card's three lines, but 134 units tall, and
    // 178 wide, short of the card's width
    SUBCASE("the reward's")
    {
        const Found found = checkEveryCard(Way::Run, OFFERED, true, false);
        CHECK(found.plain == 0);
        CHECK(found.painted.begin()->first == 134);
    }

    // The trader's wares, where the owner saw paintings of three heights,
    // 123, 106 and 86 units tall: each is now 123, as wide as the card, on
    // a taller card, with room under it for the wordiest card's four lines
    SUBCASE("the trader's")
    {
        const Found found = checkEveryCard(Way::Run, WARE, true, true);
        CHECK(found.plain == 0);
        CHECK(found.painted.begin()->first == 123);
    }
}

TEST_CASE("From playtest 12, the trader's taller cards leave room for its "
          "finds and their prices above its two buttons, and every find "
          "holds its words")
{
    // Its cards, their prices under them, then its finds and theirs, and
    // what the hero has done here, all above Leave a Card Behind and Move
    // On, which stay where they were, 652 units down
    using screen::run::TraderScreen;
    constexpr int PRICE = 4 + 26;
    for (const int count : {1, 2, 3})
    {
        const Box find = TraderScreen::findArea(0, count);
        const Box card = TraderScreen::cardArea(0, 5);
        CHECK(card.width == screen::run::WARE_WIDTH);
        CHECK(card.height == screen::run::WARE_HEIGHT);
        CHECK(find.width == screen::run::FIND_WIDTH);
        CHECK(find.height == screen::run::FIND_HEIGHT);
        CHECK(card.y + card.height + PRICE < find.y);
        CHECK(find.y + find.height + PRICE < 652);
    }

    // Every find in the game, its name and every line of its words inside
    // its box, Lucky Carabiner's among them, which ran out of it before
    const rules::Catalog& catalog = realData().catalog;
    const Box box = {100, 400, screen::run::FIND_WIDTH,
                     screen::run::FIND_HEIGHT};
    int finds = 0;
    for (const auto& [id, def] : catalog.finds)
    {
        CAPTURE(id);
        ++finds;
        RecordingCanvas canvas;
        screen::run::drawFind(canvas, catalog, id, box, true, false);
        std::vector<Call> words;
        for (const Call& call : canvas.callsOf(CallKind::Text))
        {
            CAPTURE(call.text);
            CHECK(inside(call.box, box));
            if (call.weight == Weight::Light)
            {
                words.push_back(call);
            }
        }
        CHECK(joined(words) == def.text);
    }
    CHECK(finds > 0);
    CHECK(catalog.finds.count("lucky_carabiner") == 1);
}

TEST_CASE("From playtest 12, a mend's pair, where no one size of "
          "painting as wide as the card leaves the wordiest card's words "
          "room in three rows of pairs, is as it was")
{
    // A mend's pair, at the camp or a discovery: a painting as wide as a
    // card 140 units across is 97 tall, and the wordiest card's four Tiny
    // lines under it make the card 188 tall, where three rows of pairs
    // leave each 152; so each keeps its own, and every card's words fit
    // under it. A question for the owner, as docs/DECISIONS.md says
    const Found pair = checkEveryCard(Way::Mend, PAIR, false, false);
    MESSAGE("a mend's pair's paintings, height: cards: "
            << heights(pair.painted));
    CHECK(pair.plain == 0);
}

TEST_CASE("From playtest 12, a pile too big for the hand's size shows its "
          "cards small, as the deck picker does, each name whole, and no "
          "words running out of a card")
{
    // Every card in the game, in piles of 27, as many as a crowded pile
    // view shows, looked through as a discard pile, each card once, and as
    // the draw pile, each with how many of it there are
    const rules::Catalog& catalog = realData().catalog;
    std::vector<rules::Card> all;
    for (const auto& [id, def] : catalog.cards)
    {
        all.push_back(rules::Card{id, -1});
    }
    int shown = 0;
    REQUIRE(all.size() >= 27);
    for (std::size_t from = 0; from < all.size(); from += 27)
    {
        const std::size_t first =
            from + 27 <= all.size() ? from : all.size() - 27;
        const std::vector<rules::Card> pile(
            all.begin() + static_cast<std::ptrdiff_t>(first),
            all.begin() + static_cast<std::ptrdiff_t>(first + 27));
        for (const screen::table::PileKind kind :
             {screen::table::PileKind::Discard,
              screen::table::PileKind::Draw})
        {
            RecordingCanvas canvas;
            screen::table::drawPileView(canvas, kind, pile, catalog);

            // Each card is a small one, with no painting, and every word
            // drawn on it is inside it
            std::vector<Box> cards;
            for (const Call& call : canvas.callsOf(CallKind::FillBox))
            {
                if (call.color == screen::LEATHER)
                {
                    CHECK(call.box.height < HAND.height);
                    cards.push_back(call.box);
                }
            }
            CHECK(canvas.callsOf(CallKind::Picture).empty());
            shown += static_cast<int>(cards.size());
            for (const Call& call : canvas.callsOf(CallKind::Text))
            {
                if (call.box.y < cards.front().y ||
                    call.box.y >= cards.back().y + cards.back().height)
                {
                    continue;
                }
                CAPTURE(call.text);
                bool onOne = false;
                for (const Box& card : cards)
                {
                    onOne = onOne || inside(call.box, card);
                }
                CHECK(onOne);
            }

            // and each card's name is on it whole, in its lines
            std::vector<std::string> names;
            for (const Box& card : cards)
            {
                std::string name;
                for (const Call& call : canvas.callsOf(CallKind::Text))
                {
                    if (call.weight == Weight::SemiBold &&
                        call.size == TextSize::Tiny &&
                        inside(call.box, card))
                    {
                        name += (name.empty() ? "" : " ") + call.text;
                    }
                }
                names.push_back(name);
            }
            for (const rules::Card& card : pile)
            {
                CAPTURE(card.id);
                const std::string& name = catalog.cards.at(card.id).name;
                int found = 0;
                for (const std::string& one : names)
                {
                    found += one == name ? 1 : 0;
                }
                CHECK(found >= 1);
            }
        }
    }
    CHECK(shown >= static_cast<int>(all.size()));
}
