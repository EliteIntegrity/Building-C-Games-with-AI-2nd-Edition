// How the trader and the discoveries draw themselves and take clicks, as
// PlaceScreens.h says.
#include "PlaceScreens.h"
#include <algorithm> // std::max and std::min, for the wares' pages
#include <cstddef>   // std::size_t and std::ptrdiff_t, for places among
                     // the wares

// From Chapter 16, the trader and the discoveries, as PlaceScreens.h says
namespace screen::run
{

namespace
{

// The trader's cards: each as big as PlaceScreens.h says, from this
// height; its finds, each as big as it says too, under them; and the price
// under each ware. From playtest 12, the cards are taller, and the finds
// lower, in the room there was above the buttons, and what the hero has
// done here is under the finds' prices, from OUTCOMES_TOP
constexpr int WARES_TOP = 170;
constexpr int FINDS_TOP = 486;
constexpr int PRICE_HEIGHT = 26;
constexpr int OUTCOMES_TOP = FINDS_TOP + FIND_HEIGHT + 4 + PRICE_HEIGHT + 4;

// Where Leave a Card Behind and Move On go, and from Chapter 22's review,
// the wares' "<" and ">", on either side of the cards
constexpr draw::Box LEAVE_AREA = {LEFT, 652, 420, 48};
constexpr draw::Box MOVE_ON_AREA = {RIGHT - 220, 652, 220, 48};
constexpr int TURN_WIDTH = 64;
constexpr int TURN_TOP = WARES_TOP + WARE_HEIGHT / 2 - 24;
constexpr draw::Box EARLIER_AREA = {LEFT, TURN_TOP, TURN_WIDTH, 48};
constexpr draw::Box LATER_AREA = {RIGHT - TURN_WIDTH, TURN_TOP, TURN_WIDTH,
                                  48};

// A discovery's scene, and its options, one under another
constexpr int SCENE_TOP = BODY_TOP + 100;
constexpr int OPTION_WIDTH = 880;
constexpr int OPTION_HEIGHT = 56;
constexpr int OPTIONS_TOP = 420;

// The left edge of a row of this many, each this wide, in the middle
int rowLeft(int count, int width)
{
    const int across = count * width + (count - 1) * GAP;
    return (draw::SCREEN_WIDTH - across) / 2;
}

// The choice of leaving the card at this place in the deck behind
rules::Choice leaveChoice(int card, int)
{
    return rules::Choice::leaveCard(card);
}

// The choice of taking a discovery's option with the card at this place
rules::Choice optionChoice(int card, int option)
{
    return rules::Choice::option(option, card);
}

// A ware's price as its line under it says it, or that it's sold
std::vector<draw::Span> priceSpans(const rules::Ware& ware, int silver)
{
    if (ware.sold)
    {
        return {draw::Span{"Sold", DIM}};
    }
    return {draw::Span{std::to_string(ware.price) + " silver",
                       ware.price <= silver ? SILVER : DIM,
                       draw::Weight::SemiBold}};
}

// Whether a discovery's option can be taken now with some card or none
bool takeable(const rules::Run& run, int option)
{
    const int deck = static_cast<int>(run.view().deck.size());
    for (int card = rules::NO_CARD; card < deck; ++card)
    {
        if (run.canApply(rules::Choice::option(option, card)))
        {
            return true;
        }
    }
    return false;
}

// Whether a discovery's option at this place mends the card it's taken
// with, so the deck shows what each card becomes, from playtest 7 with the
// camp's face, mendFace(), and from playtest 8 in the camp's pairs
bool takesMending(const rules::Catalog& catalog, const rules::Run& run,
                  int option)
{
    const rules::DiscoveryDef* discovery =
        catalog.findDiscovery(run.view().discovery);
    if (discovery == nullptr)
    {
        return false;
    }
    for (const rules::Outcome& outcome :
         discovery->options[static_cast<std::size_t>(option)].outcomes)
    {
        if (outcome.kind == rules::OutcomeKind::MendCard)
        {
            return true;
        }
    }
    return false;
}

// Where the option at this place goes
draw::Box optionArea(int place)
{
    return draw::Box{(draw::SCREEN_WIDTH - OPTION_WIDTH) / 2,
                     OPTIONS_TOP + place * (OPTION_HEIGHT + GAP),
                     OPTION_WIDTH, OPTION_HEIGHT};
}

}

TraderScreen::TraderScreen(const rules::Catalog& catalog)
    : catalog_(catalog)
{
}

void TraderScreen::reset()
{
    ButtonScreen::reset();
    picker_.close();
}

TraderScreen::Page TraderScreen::pageOf(const rules::Run& run) const
{
    const rules::RunView view = run.view();
    const int cards = static_cast<int>(view.stock.cards.size());
    const int finds = static_cast<int>(view.stock.finds.size());
    Page page;
    page.count = std::max({1, (cards + CARDS_A_PAGE - 1) / CARDS_A_PAGE,
                           (finds + FINDS_A_PAGE - 1) / FINDS_A_PAGE});
    const bool here = run.seed() == pagedSeed_ &&
                      view.level == pagedLevel_ &&
                      view.column == pagedColumn_;
    page.number = here ? std::min(page_, page.count - 1) : 0;
    page.firstCard = std::min(page.number * CARDS_A_PAGE, cards);
    page.cards = std::min(cards - page.firstCard, CARDS_A_PAGE);
    page.firstFind = std::min(page.number * FINDS_A_PAGE, finds);
    page.finds = std::min(finds - page.firstFind, FINDS_A_PAGE);
    return page;
}

void drawFind(draw::Canvas& canvas, const rules::Catalog& catalog,
              const std::string& id, const draw::Box& area, bool allowed,
              bool pressed)
{
    const int tiny = canvas.lineHeight(draw::TextSize::Tiny);
    canvas.fillBox(area, pressed ? LEATHER_LIFTED : LEATHER);
    canvas.outlineBox(area, allowed ? FIND : DIM, 2);
    canvas.drawText(findName(catalog, id),
                    draw::Box{area.x + GAP, area.y + 8,
                              area.width - 2 * GAP, tiny + 4},
                    draw::TextSize::Small, draw::Align::Left,
                    allowed ? FIND : DIM, draw::Weight::SemiBold);
    const rules::FindDef* def = catalog.findFind(id);
    if (def != nullptr)
    {
        drawWrapped(canvas, def->text,
                    draw::Box{area.x + GAP, area.y + 14 + tiny,
                              area.width - 2 * GAP, 0},
                    draw::TextSize::Tiny, allowed ? TEXT : DIM);
    }
}

draw::Box TraderScreen::cardArea(int place, int count)
{
    return draw::Box{rowLeft(count, WARE_WIDTH) + place * (WARE_WIDTH + GAP),
                     WARES_TOP, WARE_WIDTH, WARE_HEIGHT};
}

draw::Box TraderScreen::findArea(int place, int count)
{
    return draw::Box{rowLeft(count, FIND_WIDTH) + place * (FIND_WIDTH + GAP),
                     FINDS_TOP, FIND_WIDTH, FIND_HEIGHT};
}

std::vector<Button> TraderScreen::buttons(const rules::Run& run) const
{
    if (picker_.isOpen())
    {
        return picker_.buttons(run);
    }
    const rules::Stock stock = run.view().stock;
    const Page page = pageOf(run);
    std::vector<Button> all;
    for (int at = 0; at < page.cards; ++at)
    {
        const int card = page.firstCard + at;
        all.push_back(Button{cardArea(at, page.cards), "",
                             run.canApply(rules::Choice::buyCard(card))});
    }
    for (int at = 0; at < page.finds; ++at)
    {
        const int find = page.firstFind + at;
        all.push_back(Button{findArea(at, page.finds), "",
                             run.canApply(rules::Choice::buyFind(find))});
    }
    bool leavable = false;
    const int deck = static_cast<int>(run.view().deck.size());
    for (int card = 0; card < deck; ++card)
    {
        leavable = leavable || run.canApply(rules::Choice::leaveCard(card));
    }
    all.push_back(Button{LEAVE_AREA,
                         "Leave a Card Behind: " +
                             std::to_string(stock.leavePrice) + " silver",
                         leavable, draw::TextSize::Small});
    all.push_back(Button{MOVE_ON_AREA, "Move On"});
    if (page.count > 1)
    {
        all.push_back(Button{EARLIER_AREA, "<", page.number > 0});
        all.push_back(
            Button{LATER_AREA, ">", page.number + 1 < page.count});
    }
    return all;
}

Asked TraderScreen::click(int place, const rules::Run& run)
{
    if (picker_.isOpen())
    {
        return picker_.click(place, run);
    }
    const Page page = pageOf(run);
    const int wares = page.cards + page.finds;
    if (place < page.cards)
    {
        return chose(rules::Choice::buyCard(page.firstCard + place));
    }
    if (place < wares)
    {
        return chose(
            rules::Choice::buyFind(page.firstFind + place - page.cards));
    }
    if (place == wares)
    {
        picker_.open("Leave which card behind?", leaveChoice);
        return Asked{};
    }
    if (place == wares + 1)
    {
        return chose(rules::Choice::moveOn());
    }

    // "<" or ">", which turns the page at this trader
    const rules::RunView view = run.view();
    page_ = place == wares + 2 ? page.number - 1 : page.number + 1;
    pagedSeed_ = run.seed();
    pagedLevel_ = view.level;
    pagedColumn_ = view.column;
    return Asked{};
}

void TraderScreen::draw(draw::Canvas& canvas, const rules::Run& run) const
{
    const rules::RunView view = run.view();
    drawBackdrop(canvas, view.lamp);
    drawBar(canvas, view, catalog_);
    if (picker_.isOpen())
    {
        picker_.draw(canvas, run, catalog_, pressed(), pointer());
        return;
    }
    drawHeading(canvas, "A Trader", BODY_TOP);
    const std::vector<Button> all = buttons(run);
    const rules::Stock& stock = view.stock;
    const Page page = pageOf(run);
    const std::size_t cards = static_cast<std::size_t>(page.cards);
    for (std::size_t at = 0; at < cards; ++at)
    {
        const rules::Ware& ware =
            stock.cards[static_cast<std::size_t>(page.firstCard) + at];
        const draw::Box& area = all[at].area;
        drawCard(canvas, catalog_, ware.id, area, all[at].allowed,
                 static_cast<int>(at) == pressed(), WARE_WORD_LINES);
        canvas.drawSpans(priceSpans(ware, view.silver),
                         draw::Box{area.x, area.y + area.height + 4,
                                   area.width, PRICE_HEIGHT},
                         draw::TextSize::Small, draw::Align::Center);
    }
    for (std::size_t at = 0; at < static_cast<std::size_t>(page.finds); ++at)
    {
        const rules::Ware& ware =
            stock.finds[static_cast<std::size_t>(page.firstFind) + at];
        const Button& button = all[cards + at];
        const draw::Box& area = button.area;
        drawFind(canvas, catalog_, ware.id, area, button.allowed,
                 static_cast<int>(cards + at) == pressed());
        canvas.drawSpans(priceSpans(ware, view.silver),
                         draw::Box{area.x, area.y + area.height + 4,
                                   area.width, PRICE_HEIGHT},
                         draw::TextSize::Small, draw::Align::Center);
    }

    // Leave a Card Behind, Move On, and the pages' "<" and ">", if any
    const int first = page.cards + page.finds;
    const std::vector<Button> rest(
        all.begin() + static_cast<std::ptrdiff_t>(first), all.end());
    drawButtons(canvas, rest, pressed() >= first ? pressed() - first : -1,
                pointer());

    // What the hero has done here, in the outcomes' colors
    drawSpanLines(canvas, outcomeLines(sinceMoved(run.events()), catalog_),
                  LEAVE_AREA.x + LEAVE_AREA.width + 2 * GAP, OUTCOMES_TOP,
                  MOVE_ON_AREA.x - LEAVE_AREA.x - LEAVE_AREA.width - 4 * GAP,
                  draw::TextSize::Tiny);
}

DiscoveryScreen::DiscoveryScreen(const rules::Catalog& catalog)
    : catalog_(catalog)
{
}

void DiscoveryScreen::reset()
{
    ButtonScreen::reset();
    picker_.close();
}

std::vector<Button> DiscoveryScreen::buttons(const rules::Run& run) const
{
    if (picker_.isOpen())
    {
        return picker_.buttons(run);
    }
    const rules::DiscoveryDef* discovery =
        catalog_.findDiscovery(run.view().discovery);
    std::vector<Button> all;
    if (discovery == nullptr)
    {
        return all;
    }
    const int options = static_cast<int>(discovery->options.size());
    for (int option = 0; option < options; ++option)
    {
        all.push_back(Button{
            optionArea(option),
            discovery->options[static_cast<std::size_t>(option)].text,
            takeable(run, option), draw::TextSize::Small});
    }
    return all;
}

Asked DiscoveryScreen::click(int place, const rules::Run& run)
{
    if (picker_.isOpen())
    {
        return picker_.click(place, run);
    }
    if (run.canApply(rules::Choice::option(place)))
    {
        return chose(rules::Choice::option(place));
    }
    if (takesMending(catalog_, run, place))
    {
        picker_.open("Choose the card", optionChoice, place, mendFace,
                     PickerPage::Pairs);
        return Asked{};
    }
    picker_.open("Choose the card", optionChoice, place);
    return Asked{};
}

void DiscoveryScreen::draw(draw::Canvas& canvas, const rules::Run& run) const
{
    const rules::RunView view = run.view();
    drawBackdrop(canvas, view.lamp);
    drawBar(canvas, view, catalog_);
    if (picker_.isOpen())
    {
        picker_.draw(canvas, run, catalog_, pressed(), pointer());
        return;
    }
    const rules::DiscoveryDef* discovery =
        catalog_.findDiscovery(view.discovery);
    if (discovery == nullptr)
    {
        return;
    }
    drawHeading(canvas, discovery->name, BODY_TOP, LIGHT);
    const draw::Box scene = {LEFT + 180, SCENE_TOP, RIGHT - LEFT - 360, 0};
    const int lines = static_cast<int>(
        canvas.wrapText(discovery->text, scene.width, draw::TextSize::Small,
                        draw::Weight::Light)
            .size());
    const int step = canvas.lineHeight(draw::TextSize::Small);
    canvas.fillBox(draw::Box{scene.x - 2 * GAP, scene.y - GAP,
                             scene.width + 4 * GAP, lines * step + 2 * GAP},
                   PANEL);
    drawWrapped(canvas, discovery->text, scene, draw::TextSize::Small, TEXT);
    drawButtons(canvas, buttons(run), pressed(), pointer());
}

}
