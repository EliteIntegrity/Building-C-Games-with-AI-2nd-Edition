// Chapter 21's tests of the list of pictures, in src/screen/Pictures.h:
// every picture is named once, as the art orders name pictures, at its
// kind's size and with or without its background, as the orders give them;
// every card and every enemy in the data has its picture, a mended card its
// card's, and every cave its own; and the list holds nothing the data and
// the orders don't name
#include <cstddef>       // std::size_t, for how many pictures there are
#include <ostream>       // std::ostream, so doctest can show a string_view
#include <set>           // std::set, for names seen
#include <string>        // std::string, for names
#include <string_view>   // std::string_view, for the list's names
#include "doctest/doctest.h"
#include "DataHelpers.h"
#include "rules/Catalog.h"
#include "rules/Map.h"
#include "screen/Pictures.h"

using namespace screen;

namespace
{

// The kinds of picture, by how the orders name them
enum class Kind
{
    Caver,
    Title,
    Cave,
    Card,
    Enemy,
    Unknown,
};

// Whether the name starts with this folder and a slash, and has an id after
// it
bool isIn(std::string_view name, std::string_view folder)
{
    return name.size() > folder.size() + 1 &&
           name.substr(0, folder.size()) == folder &&
           name[folder.size()] == '/';
}

// The id after a picture's folder, as "pick_swing" in "cards/pick_swing"
std::string idOf(std::string_view name)
{
    return std::string(name.substr(name.find('/') + 1));
}

// The kind of picture a name is, as the orders name them
Kind kindOf(std::string_view name)
{
    if (name == "caver")
    {
        return Kind::Caver;
    }
    if (name == "title")
    {
        return Kind::Title;
    }
    if (name == "caves/upper" || name == "caves/middle" ||
        name == "caves/deep" || name == "caves/boss")
    {
        return Kind::Cave;
    }
    if (isIn(name, "cards"))
    {
        return Kind::Card;
    }
    if (isIn(name, "enemies"))
    {
        return Kind::Enemy;
    }
    return Kind::Unknown;
}

// Whether the list has a picture of this name, read from the list itself
bool listed(std::string_view name)
{
    for (const Picture& picture : PICTURES)
    {
        if (picture.name == name)
        {
            return true;
        }
    }
    return false;
}

}

TEST_CASE("Every picture is named once, at its kind's size, with or "
          "without its background, as the orders give it")
{
    std::set<std::string_view> seen;
    for (const Picture& picture : PICTURES)
    {
        CAPTURE(picture.name);
        CHECK(seen.insert(picture.name).second);
        switch (kindOf(picture.name))
        {
        case Kind::Caver:
            CHECK(picture.width == 1024);
            CHECK(picture.height == 1536);
            CHECK(picture.background == Background::Transparent);
            break;
        case Kind::Enemy:
            CHECK(picture.width == 1024);
            CHECK(picture.height == 1024);
            CHECK(picture.background == Background::Transparent);
            break;
        case Kind::Card:
            CHECK(picture.width == 1024);
            CHECK(picture.height == 768);
            CHECK(picture.background == Background::Painted);
            break;
        case Kind::Title:
        case Kind::Cave:
            CHECK(picture.width == 1536);
            CHECK(picture.height == 864);
            CHECK(picture.background == Background::Painted);
            break;
        case Kind::Unknown:
            FAIL_CHECK("no order names a picture so");
            break;
        }
    }
    CHECK(seen.size() == PICTURE_COUNT);
    CHECK(CAVER_PICTURE == "caver");
    CHECK(TITLE_PICTURE == "title");
}

TEST_CASE("Every card and every enemy in the data has its picture, and "
          "every cave its own")
{
    const rules::Catalog catalog = starterCatalog();
    REQUIRE_FALSE(catalog.cards.empty());
    REQUIRE_FALSE(catalog.enemies.empty());

    // A card that isn't a mended form has its own picture, named after it
    for (const auto& [id, card] : catalog.cards)
    {
        CAPTURE(id);
        CHECK(listed("cards/" + id) == (card.rarity != rules::Rarity::Mended));
    }
    for (const auto& [id, unused] : catalog.enemies)
    {
        CAPTURE(id);
        CHECK(listed("enemies/" + id));
    }
    for (const std::string_view cave : {"upper", "middle", "deep", "boss"})
    {
        CAPTURE(cave);
        CHECK(listed("caves/" + std::string(cave)));
    }
    CHECK(listed(CAVER_PICTURE));
    CHECK(listed(TITLE_PICTURE));
}

TEST_CASE("The list holds only the pictures the data and the orders name")
{
    const rules::Catalog catalog = starterCatalog();
    int cards = 0;
    int enemies = 0;
    int caves = 0;
    for (const Picture& picture : PICTURES)
    {
        CAPTURE(picture.name);
        const Kind kind = kindOf(picture.name);
        if (kind == Kind::Card)
        {
            const rules::CardDef* card =
                catalog.findCard(idOf(picture.name));
            REQUIRE(card != nullptr);
            CHECK(card->rarity != rules::Rarity::Mended);
            ++cards;
        }
        else if (kind == Kind::Enemy)
        {
            CHECK(catalog.findEnemy(idOf(picture.name)) != nullptr);
            ++enemies;
        }
        else if (kind == Kind::Cave)
        {
            ++caves;
        }
    }
    // and so it has as many as the data has cards that aren't mended forms,
    // and enemies: today 73 and 24
    int unmended = 0;
    for (const auto& entry : catalog.cards)
    {
        unmended += entry.second.rarity != rules::Rarity::Mended ? 1 : 0;
    }
    CHECK(cards == unmended);
    CHECK(enemies == static_cast<int>(catalog.enemies.size()));
    CHECK(caves == 4);
    CHECK(PICTURE_COUNT ==
          static_cast<std::size_t>(2 + caves + cards + enemies));
}

TEST_CASE("A picture is found by its whole name, and only by that")
{
    for (const Picture& picture : PICTURES)
    {
        CAPTURE(picture.name);
        const Picture* found = findPicture(picture.name);
        REQUIRE(found != nullptr);
        CHECK(found == &picture);
    }
    for (const std::string_view name :
         {"cards/pick_swing_mended", "cards/pick_swing.png",
          "Cards/pick_swing", "pick_swing", "creatures/pale_crawler",
          "caves/flooded", "caves", "", "enemies/"})
    {
        CAPTURE(name);
        CHECK(findPicture(name) == nullptr);
    }
}

TEST_CASE("Every card shows a picture in the list, a mended card its "
          "card's")
{
    const rules::Catalog catalog = starterCatalog();
    for (const auto& [id, card] : catalog.cards)
    {
        CAPTURE(id);
        const std::string picture = cardPicture(catalog, id);
        CHECK(listed(picture));
        if (card.rarity != rules::Rarity::Mended)
        {
            CHECK(picture == "cards/" + id);
        }
        if (!card.mended.empty())
        {
            // Its mended form shows its picture
            CAPTURE(card.mended);
            CHECK(cardPicture(catalog, card.mended) == "cards/" + id);
        }
    }
    CHECK(cardPicture(catalog, "pick_swing_mended") == "cards/pick_swing");
    CHECK(cardPicture(catalog, "trim_the_wick") == "cards/trim_the_wick");

    // A card the catalog doesn't have shows a picture named after it, which
    // is missing
    CHECK(cardPicture(catalog, "no_such_card") == "cards/no_such_card");
    CHECK_FALSE(listed(cardPicture(catalog, "no_such_card")));
}

TEST_CASE("A mended form two cards name shows the first one's picture, and "
          "one no card names shows its own name")
{
    rules::Catalog catalog;
    rules::CardDef chisel;
    chisel.id = "chisel";
    chisel.mended = "sharp_edge";
    rules::CardDef axe;
    axe.id = "axe";
    axe.mended = "sharp_edge";
    rules::CardDef sharp;
    sharp.id = "sharp_edge";
    sharp.rarity = rules::Rarity::Mended;
    rules::CardDef lonely;
    lonely.id = "lonely_mended";
    lonely.rarity = rules::Rarity::Mended;
    for (const rules::CardDef& card : {chisel, axe, sharp, lonely})
    {
        catalog.cards[card.id] = card;
    }
    CHECK(cardPicture(catalog, "sharp_edge") == "cards/axe");
    CHECK(cardPicture(catalog, "chisel") == "cards/chisel");
    CHECK(cardPicture(catalog, "lonely_mended") == "cards/lonely_mended");
}

TEST_CASE("Every enemy shows its picture, and every fight its zone's cave, "
          "or the boss's")
{
    const rules::Catalog catalog = starterCatalog();
    for (const auto& [id, unused] : catalog.enemies)
    {
        CAPTURE(id);
        CHECK(enemyPicture(id) == "enemies/" + id);
        CHECK(listed(enemyPicture(id)));
    }
    CHECK(cavePicture(rules::Zone::Upper, false) == "caves/upper");
    CHECK(cavePicture(rules::Zone::Flooded, false) == "caves/middle");
    CHECK(cavePicture(rules::Zone::Deep, false) == "caves/deep");
    for (const rules::Zone zone :
         {rules::Zone::Upper, rules::Zone::Flooded, rules::Zone::Deep})
    {
        CHECK(cavePicture(zone, true) == "caves/boss");
    }
}
