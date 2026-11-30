#include "PlaceScreens.h"
#include <cstddef>   // std::size_t, for places among the wares

// From Chapter 16, the trader and the discoveries, as PlaceScreens.h says
namespace screen::run
{

namespace
{

// The trader's cards: each this big, from this height; its finds, each
// this big, under them; and the price under each ware
constexpr int WARE_WIDTH = 180;
constexpr int WARE_HEIGHT = 236;
constexpr int WARES_TOP = 170;
constexpr int FIND_WIDTH = 300;
constexpr int FIND_HEIGHT = 92;
constexpr int FINDS_TOP = 470;
constexpr int PRICE_HEIGHT = 26;

// Where Leave a Card Behind and Move On go
constexpr draw::Box LEAVE_AREA = {LEFT, 652, 420, 48};
constexpr draw::Box MOVE_ON_AREA = {RIGHT - 220, 652, 220, 48};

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
// with, so the deck says what each card becomes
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
    const rules::Stock& stock = run.view().stock;
    const int cards = static_cast<int>(stock.cards.size());
    const int finds = static_cast<int>(stock.finds.size());
    std::vector<Button> all;
    for (int card = 0; card < cards; ++card)
    {
        all.push_back(Button{cardArea(card, cards), "",
                             run.canApply(rules::Choice::buyCard(card))});
    }
    for (int find = 0; find < finds; ++find)
    {
        all.push_back(Button{findArea(find, finds), "",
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
    return all;
}

Asked TraderScreen::click(int place, const rules::Run& run)
{
    if (picker_.isOpen())
    {
        return picker_.click(place, run);
    }
    const rules::Stock& stock = run.view().stock;
    const int cards = static_cast<int>(stock.cards.size());
    const int finds = static_cast<int>(stock.finds.size());
    if (place < cards)
    {
        return chose(rules::Choice::buyCard(place));
    }
    if (place < cards + finds)
    {
        return chose(rules::Choice::buyFind(place - cards));
    }
    if (place == cards + finds)
    {
        picker_.open("Leave which card behind?", leaveChoice);
        return Asked{};
    }
    return chose(rules::Choice::moveOn());
}

void TraderScreen::draw(draw::Canvas& canvas, const rules::Run& run) const
{
    const rules::RunView view = run.view();
    drawBackdrop(canvas, view.lamp);
    drawBar(canvas, view, catalog_);
    if (picker_.isOpen())
    {
        picker_.draw(canvas, run, catalog_, pressed());
        return;
    }
    drawHeading(canvas, "A Trader", BODY_TOP);
    const std::vector<Button> all = buttons(run);
    const rules::Stock& stock = view.stock;
    const std::size_t cards = stock.cards.size();
    for (std::size_t card = 0; card < cards; ++card)
    {
        const draw::Box& area = all[card].area;
        drawCard(canvas, catalog_, stock.cards[card].id, area,
                 all[card].allowed, static_cast<int>(card) == pressed());
        canvas.drawSpans(priceSpans(stock.cards[card], view.silver),
                         draw::Box{area.x, area.y + area.height + 4,
                                   area.width, PRICE_HEIGHT},
                         draw::TextSize::Small, draw::Align::Center);
    }
    const int tiny = canvas.lineHeight(draw::TextSize::Tiny);
    for (std::size_t find = 0; find < stock.finds.size(); ++find)
    {
        const Button& button = all[cards + find];
        const draw::Box& area = button.area;
        const rules::FindDef* def = catalog_.findFind(stock.finds[find].id);
        const bool down = static_cast<int>(cards + find) == pressed();
        canvas.fillBox(area, down ? LEATHER_LIFTED : LEATHER);
        canvas.outlineBox(area, button.allowed ? FIND : DIM, 2);
        canvas.drawText(findName(catalog_, stock.finds[find].id),
                        draw::Box{area.x + GAP, area.y + 8,
                                  area.width - 2 * GAP, tiny + 4},
                        draw::TextSize::Small, draw::Align::Left,
                        button.allowed ? FIND : DIM, draw::Weight::SemiBold);
        if (def != nullptr)
        {
            drawWrapped(canvas, def->text,
                        draw::Box{area.x + GAP, area.y + 14 + tiny,
                                  area.width - 2 * GAP, 0},
                        draw::TextSize::Tiny, button.allowed ? TEXT : DIM);
        }
        canvas.drawSpans(priceSpans(stock.finds[find], view.silver),
                         draw::Box{area.x, area.y + area.height + 4,
                                   area.width, PRICE_HEIGHT},
                         draw::TextSize::Small, draw::Align::Center);
    }
    const std::vector<Button> rest(all.end() - 2, all.end());
    const int first = static_cast<int>(all.size()) - 2;
    drawButtons(canvas, rest, pressed() >= first ? pressed() - first : -1);

    // What the hero has done here, in the outcomes' colors
    drawSpanLines(canvas, outcomeLines(sinceMoved(run.events()), catalog_),
                  LEAVE_AREA.x + LEAVE_AREA.width + 2 * GAP, 600,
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
    picker_.open("Choose the card", optionChoice, place,
                 takesMending(catalog_, run, place));
    return Asked{};
}

void DiscoveryScreen::draw(draw::Canvas& canvas, const rules::Run& run) const
{
    const rules::RunView view = run.view();
    drawBackdrop(canvas, view.lamp);
    drawBar(canvas, view, catalog_);
    if (picker_.isOpen())
    {
        picker_.draw(canvas, run, catalog_, pressed());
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
    drawButtons(canvas, buttons(run), pressed());
}

}
