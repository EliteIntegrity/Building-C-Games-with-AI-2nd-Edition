// Our own tests of the run's screens' cards, from the look survey's seams,
// drawn on the recording canvas: the reward's and the trader's cards have
// their name banners colored by kind, as the hand's are.
#include <string>    // std::string, for ids
#include <vector>    // std::vector, for calls
#include "doctest/doctest.h"
#include "screen/run/PlaceScreens.h"
#include "screen/run/RunDraw.h"
#include "screen/table/Cards.h"
#include "screen/table/TableLayout.h"
#include "../../contracts/RecordingCanvas.h"
#include "../../contracts/TestHelpers.h"

using namespace screen::draw;

namespace
{

// The sizes the reward offers a card at, and the trader one of its wares
constexpr Box OFFER = {200, 230, screen::run::OFFER_WIDTH,
                       screen::run::OFFER_HEIGHT};
constexpr Box WARE = {500, 170, screen::run::WARE_WIDTH,
                      screen::run::WARE_HEIGHT};

// Whether two boxes share any unit
bool overlap(const Box& a, const Box& b)
{
    return a.x < b.x + b.width && b.x < a.x + a.width &&
           a.y < b.y + b.height && b.y < a.y + a.height;
}

// The color of the fill drawn last under the first line of this card's
// name, in its weight, which is the banner its name is on
Color bannerUnder(const RecordingCanvas& canvas, const std::string& name)
{
    const Call* line = nullptr;
    for (const Call& call : canvas.callsOf(CallKind::Text))
    {
        if (line == nullptr && call.weight == Weight::SemiBold &&
            call.text.size() > 2 && name.rfind(call.text, 0) == 0)
        {
            line = &canvas.calls()[call.place];
        }
    }
    REQUIRE(line != nullptr);
    const int wide = canvas.lineWidth(line->text, line->size, line->weight);
    const Box ink = {line->box.x + (line->box.width - wide) / 2,
                     line->box.y, wide, line->box.height};
    Color under{0, 0, 0, 0};
    for (const Call& call : canvas.calls())
    {
        if (call.place < line->place && call.kind == CallKind::FillBox &&
            call.box.width < 400 && overlap(call.box, ink))
        {
            under = call.color;
        }
    }
    return under;
}

}

TEST_CASE("From the look survey's seams, the reward's and the trader's "
          "cards have their name banners in their kind's color, as the "
          "hand's do")
{
    const rules::Catalog& catalog = realData().catalog;
    for (const std::string id : {"pick_swing", "brace", "belay_rig",
                                 "pick_swing_mended"})
    {
        CAPTURE(id);
        const rules::CardDef* def = catalog.findCard(id);
        REQUIRE(def != nullptr);
        RecordingCanvas hand;
        screen::table::drawCard(hand, screen::table::cardBox(0, 5, false),
                                rules::Card{id, 0}, catalog, true, false);
        const Color kind = bannerUnder(hand, def->name);
        for (const Box& box : {OFFER, WARE})
        {
            CAPTURE(box);
            RecordingCanvas offered;
            const int lines = box == OFFER ? screen::run::OFFER_WORD_LINES
                                           : screen::run::WARE_WORD_LINES;
            screen::run::drawCard(offered, catalog, id, box, true, false,
                                  lines);
            CHECK(bannerUnder(offered, def->name) == kind);
        }
    }
}
