// How the cards offered and the camp draw themselves and take clicks, as
// PlaceScreens.h says.
#include "PlaceScreens.h"
#include <algorithm>   // std::min, for the lamp's level once trimmed
#include <cstddef>     // std::size_t, for places among the cards offered
#include <string>      // std::string, for a card's words
#include <vector>      // std::vector, for the buttons and the spans
#include "screen/table/Cards.h"
#include "words/Words.h"

// From Chapter 16, the cards offered and the camp, as PlaceScreens.h says
namespace screen::run
{

namespace
{

// The cards offered, each as big as PlaceScreens.h says, from this height,
// side by side in the middle of the screen, five of them, the most an offer
// holds, across all but the screen's edges
constexpr int OFFER_TOP = 230;

// From Chapter 31: a Pack button, this big, under the middle of each card
// that can be packed, this far below it
constexpr int PACK_WIDTH = 150;
constexpr int PACK_HEIGHT = 40;
constexpr int PACK_BELOW = 8;

// From Chapter 31: the frame under the cards and their Pack buttons that
// says what the pack holds and what packing does, as the card table frames
// a fight's end, across the screen, with room for two Small lines, and how
// far in from its edge they are
constexpr draw::Box PACK_FRAME = {LEFT, 552, RIGHT - LEFT, 72};
constexpr int PACK_FRAME_INSET = 16;

// Where Take None goes, and why it can be right, beside it, in the words
// part's words, from Part 5's review, as the show says them. From Chapter
// 31, on one row under the pack's frame, Take None on the right
constexpr draw::Box SKIP_AREA = {RIGHT - 220, 636, 220, 52};
constexpr draw::Box WHY_SKIP_AREA = {LEFT, 636, RIGHT - LEFT - 220 - 2 * GAP,
                                     0};

// The camp's three choices, each this big, side by side, from this height
constexpr int CAMP_WIDTH = 320;
constexpr int CAMP_HEIGHT = 150;
constexpr int CAMP_TOP = 300;

// Where the card at this place among this many goes, in the middle
draw::Box offerArea(int place, int count)
{
    const int across = count * OFFER_WIDTH + (count - 1) * 2 * GAP;
    const int left = (draw::SCREEN_WIDTH - across) / 2;
    return draw::Box{left + place * (OFFER_WIDTH + 2 * GAP), OFFER_TOP,
                     OFFER_WIDTH, OFFER_HEIGHT};
}

// From Chapter 31: where the Pack button goes, under this card's box
draw::Box packArea(const draw::Box& card)
{
    return draw::Box{card.x + (card.width - PACK_WIDTH) / 2,
                     card.y + card.height + PACK_BELOW, PACK_WIDTH,
                     PACK_HEIGHT};
}

// Where the camp's choice at this place goes, from Rest on the left
draw::Box campArea(int place)
{
    const int across = 3 * CAMP_WIDTH + 2 * 2 * GAP;
    const int left = (draw::SCREEN_WIDTH - across) / 2;
    return draw::Box{left + place * (CAMP_WIDTH + 2 * GAP), CAMP_TOP,
                     CAMP_WIDTH, CAMP_HEIGHT};
}

// The choice of mending the card at this place in the deck
rules::Choice mendChoice(int card, int)
{
    return rules::Choice::mend(card);
}

// The heading of the deck a camp's card is mended from
constexpr const char* MEND_HEADING = "Mend which card?";

// From playtest 8: the space between a card and what it becomes, on a
// mend's card face, where an arrow points from the one to the other, and
// how far the arrow reaches up and down from its middle, and across
constexpr int MEND_GAP = 10;
constexpr int ARROW_REACH = 8;
constexpr int ARROW_WIDTH = 3;

// From playtest 8: what a mend's card face says where what a card becomes
// would be, beside a card that can't be mended
constexpr const char* CANT_MEND = "Can't be mended";

// From playtest 8: a veil over a card on a mend's card face that can't be
// picked now, as the cards offered veil one's picture
constexpr draw::Color VEILED = {0, 0, 0, 150};

}

// From playtest 8, the card is drawn on the left as the hand draws it, by
// the card table's drawCard(), and what it becomes on the right the same
// way, with an arrow between them, so the player sees both cards, each
// with its painting, cost, name and text. A card that can't be mended has
// "Can't be mended" on the right, and one that can't be picked is veiled
void mendFace(draw::Canvas& canvas, const rules::Catalog& catalog,
              const std::string& id, const draw::Box& box, bool allowed,
              bool pressed)
{
    const int width = (box.width - MEND_GAP) / 2;
    const draw::Box card = {box.x, box.y, width, box.height};
    const draw::Box becomes = {box.x + box.width - width, box.y, width,
                               box.height};
    table::drawCard(canvas, card, rules::Card{id, -1}, catalog, allowed,
                    pressed);
    const rules::CardDef* def = catalog.findCard(id);
    const bool mendable = def != nullptr && !def->mended.empty();
    if (mendable)
    {
        const int x = card.x + width + MEND_GAP / 2;
        const int y = box.y + box.height / 2;
        canvas.drawLine(draw::Point{x - ARROW_WIDTH, y - ARROW_REACH},
                        draw::Point{x + ARROW_WIDTH, y}, BRASS, 2);
        canvas.drawLine(draw::Point{x + ARROW_WIDTH, y},
                        draw::Point{x - ARROW_WIDTH, y + ARROW_REACH}, BRASS,
                        2);
        table::drawCard(canvas, becomes, rules::Card{def->mended, -1},
                        catalog, allowed, pressed);
    }
    else
    {
        const int tiny = canvas.lineHeight(draw::TextSize::Tiny);
        canvas.drawText(CANT_MEND,
                        draw::Box{becomes.x, box.y + (box.height - tiny) / 2,
                                  becomes.width, tiny},
                        draw::TextSize::Tiny, draw::Align::Center, DIM,
                        draw::Weight::Light);
    }
    if (!allowed)
    {
        canvas.fillBox(card, VEILED);
        if (mendable)
        {
            canvas.fillBox(becomes, VEILED);
        }
    }
}

RewardScreen::RewardScreen(const rules::Catalog& catalog)
    : catalog_(catalog)
{
}

std::vector<Button> RewardScreen::buttons(const rules::Run& run) const
{
    const std::vector<std::string>& offer = run.view().offer;
    const int count = static_cast<int>(offer.size());
    std::vector<Button> all;
    for (int card = 0; card < count; ++card)
    {
        all.push_back(Button{offerArea(card, count), "",
                             run.canApply(rules::Choice::takeCard(card))});
    }
    all.push_back(Button{SKIP_AREA, "Take None",
                         run.canApply(rules::Choice::skipCards())});
    for (const int card : packable(run))
    {
        all.push_back(Button{packArea(offerArea(card, count)), words::PACK});
    }
    return all;
}

std::vector<int> RewardScreen::packable(const rules::Run& run)
{
    std::vector<int> places;
    const int count = static_cast<int>(run.view().offer.size());
    for (int card = 0; card < count; ++card)
    {
        if (run.canApply(rules::Choice::packCard(card)))
        {
            places.push_back(card);
        }
    }
    return places;
}

Asked RewardScreen::click(int place, const rules::Run& run)
{
    const int count = static_cast<int>(run.view().offer.size());
    if (place < count)
    {
        return chose(rules::Choice::takeCard(place));
    }
    const std::vector<int> packs = packable(run);
    const auto pack = static_cast<std::size_t>(place - count - 1);
    if (place > count && pack < packs.size())
    {
        return chose(rules::Choice::packCard(packs[pack]));
    }
    return chose(rules::Choice::skipCards());
}

void RewardScreen::draw(draw::Canvas& canvas, const rules::Run& run) const
{
    const rules::RunView view = run.view();
    drawBackdrop(canvas, view.lamp);
    drawBar(canvas, view, catalog_);
    drawHeading(canvas, "Choose a card for your deck", BODY_TOP);
    drawSpanLines(canvas, outcomeLines(sinceMoved(run.events()), catalog_),
                  LEFT + 320, BODY_TOP + 70, RIGHT - LEFT - 640,
                  draw::TextSize::Small);
    const std::vector<Button> all = buttons(run);
    const std::size_t count = view.offer.size();
    for (std::size_t card = 0; card < count; ++card)
    {
        drawCard(canvas, catalog_, view.offer[card], all[card].area,
                 all[card].allowed, static_cast<int>(card) == pressed(),
                 OFFER_WORD_LINES);
    }

    // From Chapter 31, what the pack holds and what packing does, framed,
    // at every offer, so a full pack says so where no Pack button is, its
    // two lines in the frame's middle
    table::drawFrame(canvas, PACK_FRAME);
    const int lines = 2 * canvas.lineHeight(draw::TextSize::Small);
    drawWrapped(canvas,
                words::packWords(view, catalog_) + " " +
                    words::packingWords(),
                draw::Box{PACK_FRAME.x + PACK_FRAME_INSET,
                          PACK_FRAME.y + (PACK_FRAME.height - lines) / 2,
                          PACK_FRAME.width - 2 * PACK_FRAME_INSET, 0},
                draw::TextSize::Small, TEXT);
    drawWrapped(canvas, words::skipWords(), WHY_SKIP_AREA,
                draw::TextSize::Small, DIM);

    // Take None and the Pack buttons, each lit as the pointer is on it
    const std::vector<Button> rest(
        all.begin() + static_cast<std::ptrdiff_t>(count), all.end());
    const int first = static_cast<int>(count);
    drawButtons(canvas, rest, pressed() >= first ? pressed() - first : -1,
                pointer());
}

CampScreen::CampScreen(const rules::Catalog& catalog,
                       const rules::RunTuning& tuning)
    : catalog_(catalog), tuning_(tuning)
{
}

void CampScreen::reset()
{
    ButtonScreen::reset();
    picker_.close();
}

std::vector<Button> CampScreen::buttons(const rules::Run& run) const
{
    if (picker_.isOpen())
    {
        return picker_.buttons(run);
    }
    bool mendable = false;
    const int deck = static_cast<int>(run.view().deck.size());
    for (int card = 0; card < deck; ++card)
    {
        mendable = mendable || run.canApply(rules::Choice::mend(card));
    }
    return {Button{campArea(0), "Rest", run.canApply(rules::Choice::rest())},
            Button{campArea(1), "Mend a Card", mendable},
            Button{campArea(2), "Trim the Lamp",
                   run.canApply(rules::Choice::trim())}};
}

Asked CampScreen::click(int place, const rules::Run& run)
{
    if (picker_.isOpen())
    {
        return picker_.click(place, run);
    }
    switch (place)
    {
    case 0:
        return chose(rules::Choice::rest());
    case 1:
        picker_.open(MEND_HEADING, mendChoice, 0, mendFace,
                     PickerPage::Pairs);
        return Asked{};
    default:
        return chose(rules::Choice::trim());
    }
}

void CampScreen::draw(draw::Canvas& canvas, const rules::Run& run) const
{
    const rules::RunView view = run.view();
    drawBackdrop(canvas, view.lamp);
    drawBar(canvas, view, catalog_);
    if (picker_.isOpen())
    {
        picker_.draw(canvas, run, catalog_, pressed(), pointer());
        return;
    }
    drawHeading(canvas, "Camp", BODY_TOP);
    drawWrapped(canvas,
                "A dry ledge above the water, out of the draft. There's "
                "time for one thing before you go on.",
                draw::Box{LEFT + 220, BODY_TOP + 90, RIGHT - LEFT - 440, 0},
                draw::TextSize::Small, TEXT);
    const std::vector<Button> all = buttons(run);
    drawButtons(canvas, all, pressed(), pointer());

    // What each would do, under its name, in the outcome's color
    const std::vector<draw::Span> rests = {
        draw::Span{"Heal up to " + std::to_string(tuning_.restHeal) +
                       " health",
                   HEALING}};
    const std::vector<draw::Span> mends = {
        draw::Span{"Make one card its mended form", BRASS}};
    // At 10, the camp refuses a trim, and says why
    const std::vector<draw::Span> trims = {
        view.lamp >= rules::MAX_LIGHT
            ? draw::Span{"The lamp burns as bright as it can", DIM}
            : draw::Span{"Raise the lamp's level by " +
                             std::to_string(tuning_.trim) + ", to " +
                             std::to_string(std::min(
                                 view.lamp + tuning_.trim, rules::MAX_LIGHT)),
                         LIGHT}};
    const std::vector<draw::Span>* lines[] = {&rests, &mends, &trims};
    for (int place = 0; place < 3; ++place)
    {
        const draw::Box area = campArea(place);
        canvas.drawSpans(*lines[place],
                         draw::Box{area.x, area.y + area.height + 8,
                                   area.width, 30},
                         draw::TextSize::Tiny, draw::Align::Center);
    }
}

}
