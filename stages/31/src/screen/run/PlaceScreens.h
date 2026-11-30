// The screens of the places on the map, from Chapter 16: the cards
// offered, the camp, the trader and the discoveries.
#pragma once
#include <cstdint>   // std::uint32_t, for the run whose wares were paged
#include <string>    // std::string, for the id of a card a face draws
#include <vector>    // std::vector, for the buttons
#include "ButtonScreen.h"
#include "rules/Catalog.h"
#include "rules/Tuning.h"

namespace screen::run
{

// From Chapter 16: the screens of the places on the map, each made of
// buttons, as ButtonScreen says, and each showing what has happened at the
// place so far in the outcomes' colors. Each shows the cards and finds of
// a catalog, which must outlive it

// The size of each card offered after a fight, and each of the trader's
// cards, its wares. From playtest 12, each with the most lines a card's
// words take at that size, in Tiny text, which every card's picture there
// leaves room for, as drawCard() in RunDraw.h says, so every card's
// picture is one size, as wide as the card, and its name in one place,
// whatever its words: a ware is tall enough for a picture 123 units tall,
// under it four lines, and its rarity. From Chapter 31, a card offered is
// 16 units shorter, for the room under it for its Pack button and the
// pack's frame, so every one's picture, still one size, is 134 units tall,
// a little narrower than the card
constexpr int OFFER_WIDTH = 210;
constexpr int OFFER_HEIGHT = 264;
constexpr int OFFER_WORD_LINES = 3;
constexpr int WARE_WIDTH = 180;
constexpr int WARE_HEIGHT = 273;
constexpr int WARE_WORD_LINES = 4;

// The size of each of the trader's finds. From playtest 12, tall enough
// for its name and three lines of its words, the most a find's take
constexpr int FIND_WIDTH = 300;
constexpr int FIND_HEIGHT = 100;

// From playtest 12, how the trader draws a find for sale in this box: its
// leather, edged in the finds' color, or dim when it can't be bought, and
// lighter while it's pressed, its name, and its words, wrapped inside it
void drawFind(draw::Canvas& canvas, const rules::Catalog& catalog,
              const std::string& id, const draw::Box& area, bool allowed,
              bool pressed);

// From Chapter 28, the face the camp hands its deck picker, as the
// picker's CardFace says, so its mend shows what each card becomes. From
// playtest 7, a discovery's option that mends the card it's taken with
// hands its deck picker the same face. From playtest 8, it draws in a
// place of a page of pairs, as PickerPage says: the card on the left, as
// the hand draws it, with its painting, cost, name and text, and what it
// becomes on the right, the same way, with an arrow between, every line
// inside its card. A card that can't be mended is drawn alone, with
// "Can't be mended" beside it, and one that can't be picked, veiled
void mendFace(draw::Canvas& canvas, const rules::Catalog& catalog,
              const std::string& id, const draw::Box& box, bool allowed,
              bool pressed);

// The cards offered, after a fight or by a discovery: a click on one asks
// to take it, and Take None asks to take none, with why that can be right:
// a deck has no limit, but a smaller one draws its best cards more often.
// From Chapter 31, under each card that can be packed, a Pack button asks
// to pack it, and under them a frame says what the pack holds and what
// packing does, as docs/WORDS.md says
class RewardScreen : public ButtonScreen
{
public:
    // Shows the cards of this catalog
    explicit RewardScreen(const rules::Catalog& catalog);

    // Draws the cards offered, and what came before them here
    void draw(draw::Canvas& canvas, const rules::Run& run) const override;

protected:
    // Each card offered, from the first, then Take None, and from Chapter
    // 31 each Pack button, from the first card's
    std::vector<Button> buttons(const rules::Run& run) const override;

    // Asks to take the card clicked, or none, or to pack the card under a
    // Pack button
    Asked click(int place, const rules::Run& run) override;

private:
    // From Chapter 31: the places in the offer of the cards the run allows
    // to be packed now, from the first
    static std::vector<int> packable(const rules::Run& run);

    const rules::Catalog& catalog_;
};

// A camp, where the hero chooses one: Rest, Mend a Card, which opens the
// deck to choose the card from, or Trim the Lamp. From Chapter 28, the deck
// shows each card that can be mended as what it becomes, its mended form's
// name and text, as docs/WORDS.md says, and from playtest 8, beside it, in
// pairs, as mendFace() draws them
class CampScreen : public ButtonScreen
{
public:
    // Shows the cards of this catalog, and what the run's numbers, which
    // must outlive it too, say a rest heals and a trim raises the lamp
    CampScreen(const rules::Catalog& catalog, const rules::RunTuning& tuning);

    // Starts afresh, with the deck closed
    void reset() override;

    // Draws the camp's three choices, or the deck to mend a card of
    void draw(draw::Canvas& canvas, const rules::Run& run) const override;

protected:
    // Rest, Mend a Card and Trim the Lamp, or the deck's cards to mend
    std::vector<Button> buttons(const rules::Run& run) const override;

    // Asks to rest or trim, or opens the deck, or asks to mend its card
    Asked click(int place, const rules::Run& run) override;

private:
    const rules::Catalog& catalog_;
    const rules::RunTuning& tuning_;
    DeckPicker picker_;
};

// A trader: its cards and finds, each with its price, which a click asks
// to buy, Leave a Card Behind, which opens the deck to choose the card
// from, and Move On. From Chapter 22's review, a stock of more cards or
// finds than a row holds shows a page of each at a time, with "<" and ">"
// beside the cards to turn the pages, each ware asking to buy itself by
// its place in the whole stock
class TraderScreen : public ButtonScreen
{
public:
    // How many cards, and how many finds, a page of the wares shows
    static constexpr int CARDS_A_PAGE = 5;
    static constexpr int FINDS_A_PAGE = 3;

    // Shows the cards and finds of this catalog
    explicit TraderScreen(const rules::Catalog& catalog);

    // Starts afresh, with the deck closed. The wares stay on their page,
    // as the screen shows again after each ware bought, until the next
    // trader, which starts at its first
    void reset() override;

    // Draws the wares and their prices, or the deck to leave a card of
    void draw(draw::Canvas& canvas, const rules::Run& run) const override;

    // Where the card and the find at this place among those on the page go,
    // of this many there
    static draw::Box cardArea(int place, int count);
    static draw::Box findArea(int place, int count);

protected:
    // Each card, each find, Leave a Card Behind and Move On, or the deck's
    // cards to leave behind
    std::vector<Button> buttons(const rules::Run& run) const override;

    // Asks to buy a ware, or to move on, or opens the deck, or asks to
    // leave its card behind, or turns the wares' page
    Asked click(int place, const rules::Run& run) override;

private:
    // The wares on a page: the first card's place in the stock and how
    // many cards show, and the same for the finds
    struct Page
    {
        int firstCard = 0;
        int cards = 0;
        int firstFind = 0;
        int finds = 0;
        int number = 0;   // which page it is, from 0
        int count = 1;    // how many pages there are
    };

    // The page of the wares that shows now: the one turned to at this
    // trader, or else the first
    Page pageOf(const rules::Run& run) const;

    const rules::Catalog& catalog_;
    DeckPicker picker_;
    int page_ = 0;   // the page turned to, at the trader below
    std::uint32_t pagedSeed_ = 0;   // the run, level and column of the
    int pagedLevel_ = -1;           // trader whose page was turned
    int pagedColumn_ = -1;
};

// A discovery: its name, its scene, and its options, each a button. An
// option taken with a card opens the deck to choose the card from
class DiscoveryScreen : public ButtonScreen
{
public:
    // Shows the discoveries, cards and finds of this catalog
    explicit DiscoveryScreen(const rules::Catalog& catalog);

    // Starts afresh, with the deck closed
    void reset() override;

    // Draws the discovery and its options, or the deck to take one with
    void draw(draw::Canvas& canvas, const rules::Run& run) const override;

protected:
    // Each option, from the first, or the deck's cards to take one with
    std::vector<Button> buttons(const rules::Run& run) const override;

    // Asks to take the option, or opens the deck for one taken with a card,
    // or asks to take it with the card clicked
    Asked click(int place, const rules::Run& run) override;

private:
    const rules::Catalog& catalog_;
    DeckPicker picker_;
};

}
