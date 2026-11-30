#pragma once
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

// The cards offered, after a fight or by a discovery: a click on one asks
// to take it, and Take None asks to take none, with why that can be right:
// a deck has no limit, but a smaller one draws its best cards more often
class RewardScreen : public ButtonScreen
{
public:
    // Shows the cards of this catalog
    explicit RewardScreen(const rules::Catalog& catalog);

    // Draws the cards offered, and what came before them here
    void draw(draw::Canvas& canvas, const rules::Run& run) const override;

protected:
    // Each card offered, from the first, and then Take None
    std::vector<Button> buttons(const rules::Run& run) const override;

    // Asks to take the card clicked, or none
    Asked click(int place, const rules::Run& run) override;

private:
    const rules::Catalog& catalog_;
};

// A camp, where the hero chooses one: Rest, Mend a Card, which opens the
// deck to choose the card from, or Trim the Lamp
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
// from, and Move On
class TraderScreen : public ButtonScreen
{
public:
    // Shows the cards and finds of this catalog
    explicit TraderScreen(const rules::Catalog& catalog);

    // Starts afresh, with the deck closed
    void reset() override;

    // Draws the wares and their prices, or the deck to leave a card of
    void draw(draw::Canvas& canvas, const rules::Run& run) const override;

    // Where the card and the find at this place among the wares go
    static draw::Box cardArea(int place, int count);
    static draw::Box findArea(int place, int count);

protected:
    // Each card, each find, Leave a Card Behind and Move On, or the deck's
    // cards to leave behind
    std::vector<Button> buttons(const rules::Run& run) const override;

    // Asks to buy a ware, or to move on, or opens the deck, or asks to
    // leave its card behind
    Asked click(int place, const rules::Run& run) override;

private:
    const rules::Catalog& catalog_;
    DeckPicker picker_;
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
