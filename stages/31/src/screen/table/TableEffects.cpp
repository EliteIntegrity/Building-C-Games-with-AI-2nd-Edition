// The card table's effects: the numbers that float up, the cards that fly
// and a turn's banner, as TableDraw.h says.
#include <string>    // std::string, for what floats up
#include "Cards.h"
#include "screen/Palette.h"
#include "TableDraw.h"
#include "screen/PartText.h"
#include "words/Words.h"

namespace screen::table
{

namespace
{

// The band the banners are drawn in, across the middle of the table
constexpr draw::Box BANNER = {288, 196, 976, 96};

// From playtest 4: where the lamp's note goes as the Light changes: in the
// bar, beside the lamp, on its left, where nothing else is, so it's never
// behind a panel or over the lamp's own words, nor past the screen's top
// edge, which is where it rose to before. It slides this far to the left,
// away from the lamp, as it fades
constexpr draw::Box LAMP_NOTE = {264, 6, 176, 40};
constexpr int LAMP_NOTE_SLIDE = 40;

// What floats up from where a number changed: its words, its color, where
// it starts, and how far it rises as it fades, or from playtest 4 for an
// enemy's, how far it sinks, as a rise below 0
struct Float
{
    std::string text;
    draw::Color color;
    draw::Box from;
    int rise = FLOAT_RISE;
};

// The number with its sign, as in "+3" or "-1"
std::string signedNumber(int amount)
{
    return (amount > 0 ? "+" : "") + std::to_string(amount);
}

// The thousandths along a flight at this many thousandths of its time,
// fast at first and slowing as it lands
int eased(int p)
{
    return 1000 - (1000 - p) * (1000 - p) / 1000;
}

// Where a change to someone's numbers floats up from: a part of what's
// written of the caver, or the lamp, or from playtest 4, an enemy's own
// place under its name, from playtest 7 at the top of its figure's place,
// under its next move's plate
draw::Box anchorOf(const Scene& scene, const rules::Event& event)
{
    if (event.who >= 0)
    {
        const EnemyParts parts =
            enemyPartsNow(scene, static_cast<std::size_t>(event.who));
        return {parts.box.x, parts.figure.y + 6, parts.box.width, 40};
    }
    using K = rules::EventKind;
    switch (event.kind)
    {
    case K::GuardGained:
    case K::GuardLost:
        return HERO_GUARD;
    case K::StaminaChanged:
        return HERO_STAMINA;
    case K::LightChanged:
        return LIGHT_AREA;
    case K::StatusChanged:
        return {HERO_STATUSES.x, HERO_STATUSES.y, HERO_WIDTH, CHIP_HEIGHT};
    case K::FindBroke:
        return {HERO_NAME.x, HERO_LIST_TOP, HERO_WIDTH, HERO_ROW};
    default:
        return HERO_HEALTH;
    }
}

// What floats up from an event, if anything does: none has no text
Float floatOf(const Scene& scene, const rules::Event& event)
{
    using K = rules::EventKind;
    Float one{"", TEXT, anchorOf(scene, event),
              event.who >= 0 ? -FLOAT_SINK : FLOAT_RISE};
    const auto say = [&one](const std::string& text, draw::Color color)
    {
        one.text = text;
        one.color = color;
    };
    switch (event.kind)
    {
    case K::Damaged:
        if (event.amount > 0)
        {
            say("-" + std::to_string(event.amount), DAMAGE);
        }
        else if (event.blocked > 0)
        {
            say("Blocked " + std::to_string(event.blocked), GUARD);
        }
        break;
    case K::GuardGained:
        say("+" + std::to_string(event.amount) + " Guard", GUARD);
        break;
    case K::GuardLost:
        say("-" + std::to_string(event.amount) + " Guard", DIM);
        break;
    case K::Healed:
        say("+" + std::to_string(event.amount), HEALING);
        break;
    case K::HealthSet:
        say("= " + std::to_string(event.amount), TEXT);
        break;
    case K::StatusChanged:
        say(signedNumber(event.amount) + " " + statusWord(event.status),
            colorOf(event.status));
        break;
    case K::StaminaChanged:
        say(signedNumber(event.amount), STAMINA);
        break;
    case K::LightChanged:
        say(signedNumber(event.amount) + " Light", LIGHT);
        break;
    case K::FindBroke:
        say("Broke!", DIM);
        break;
    default:
        break;
    }
    return one;
}

// Draws a float this many thousandths through its rise, fading as it ends.
// From playtest 4, the lamp's note doesn't rise, which would take it past
// the screen's top edge, but slides out from the lamp along the bar
void drawFloat(draw::Canvas& canvas, const Float& one, int p)
{
    const int strength = p < 600 ? 1000 : (1000 - p) * 1000 / 400;
    if (one.from == LIGHT_AREA)
    {
        canvas.drawText(one.text,
                        moved(LAMP_NOTE, -LAMP_NOTE_SLIDE * p / 1000, 0),
                        draw::TextSize::Large, draw::Align::Right,
                        faded(one.color, strength), draw::Weight::SemiBold);
        return;
    }
    const draw::Box box = moved(one.from, 0, -one.rise * p / 1000);
    canvas.drawText(one.text, box, draw::TextSize::Large,
                    draw::Align::Center, faded(one.color, strength),
                    draw::Weight::SemiBold);
}

// Draws a banner's words across the middle of the table, at this strength
void drawBanner(draw::Canvas& canvas, const std::string& text,
                draw::Color color, int strength)
{
    canvas.fillBox(BANNER, faded({12, 10, 12, 210}, strength));
    canvas.drawText(text, BANNER, draw::TextSize::Huge, draw::Align::Center,
                    faded(color, strength), draw::Weight::SemiBold);
}

// From Chapter 31: whether this card is one of the fight's supplies, by
// its number among the View's supplies
bool isSupply(const Scene& scene, const rules::Card& card)
{
    for (const int number : scene.view.supplies)
    {
        if (number == card.number)
        {
            return true;
        }
    }
    return false;
}

// From Chapter 31: draws a card of the hand as drawCard() does, with a
// supply's mark on its face if it's one, in the turn it's drawn in
void drawHeld(draw::Canvas& canvas, const Scene& scene,
              const draw::Box& box, const rules::Card& card, bool playable,
              bool lifted)
{
    drawCard(canvas, box, card, scene.catalog, playable, lifted);
    if (isSupply(scene, card))
    {
        drawSupplyMark(canvas, box);
    }
}

}

int progressOf(const Beat& beat, Ms now)
{
    if (now < beat.start || now >= beat.start + beat.length)
    {
        return -1;
    }
    return static_cast<int>((now - beat.start) * 1000 / beat.length);
}

bool flyingIn(const Scene& scene, const rules::Card& card)
{
    for (const Beat& beat : scene.beats)
    {
        const rules::EventKind kind = beat.event.kind;
        if (beat.flies && progressOf(beat, scene.now) >= 0 &&
            (kind == rules::EventKind::Drew ||
             kind == rules::EventKind::CardAdded) &&
            beat.event.card.number == card.number)
        {
            return true;
        }
    }
    return false;
}

int lightAt(const Scene& scene)
{
    for (const Beat& beat : scene.beats)
    {
        if (beat.event.kind == rules::EventKind::LightChanged &&
            progressOf(beat, scene.now) >= 0 &&
            ((scene.now - beat.start) / atPace(FLICKER, beat.pace)) % 2 ==
                1)
        {
            return beat.lightBefore;
        }
    }
    return scene.shown.light;
}

void drawHand(draw::Canvas& canvas, const Scene& scene)
{
    // From Chapter 28, the fan: each card at rest turned about its middle,
    // each over the one before it, and the card the pointer is on over
    // them all, risen out of it, upright
    const std::vector<rules::Card>& hand = scene.shown.hand;
    const std::size_t count = hand.size();
    const auto playable = [&scene](const rules::Card& card)
    {
        bool can = false;
        for (const int number : scene.playable)
        {
            can = can || number == card.number;
        }
        return can;
    };
    for (std::size_t place = 0; place < count; ++place)
    {
        if (static_cast<int>(place) == scene.picked ||
            static_cast<int>(place) == scene.risen ||
            flyingIn(scene, hand[place]))
        {
            continue;
        }
        const draw::Box box = cardBox(place, count, false);
        canvas.turn(middleOf(box), cardTurn(place, count));
        drawHeld(canvas, scene, box, hand[place], playable(hand[place]),
                 false);
        canvas.unturn();
    }
    if (scene.risen >= 0 && scene.risen != scene.picked &&
        static_cast<std::size_t>(scene.risen) < count &&
        !flyingIn(scene, hand[static_cast<std::size_t>(scene.risen)]))
    {
        const auto place = static_cast<std::size_t>(scene.risen);
        drawHeld(canvas, scene, cardBox(place, count, true), hand[place],
                 playable(hand[place]), false);
    }

    // The card being played waits where it was played, once it's there
    if (scene.shown.played.has_value())
    {
        bool landed = true;
        for (const Beat& beat : scene.beats)
        {
            landed = landed &&
                     !(beat.event.kind == rules::EventKind::Played &&
                       progressOf(beat, scene.now) >= 0);
        }
        if (landed)
        {
            drawCard(canvas, playedBox(scene.shown, scene.now),
                     *scene.shown.played, scene.catalog, true, true);
        }
    }
}

void drawEffects(draw::Canvas& canvas, const Scene& scene)
{
    for (const Beat& beat : scene.beats)
    {
        const int p = progressOf(beat, scene.now);
        if (p < 0)
        {
            continue;
        }
        const rules::Event& event = beat.event;

        // A card flies, or for a refill, the pile's backs
        if (beat.flies)
        {
            const draw::Box box = between(beat.from, beat.to, eased(p));
            if (event.kind == rules::EventKind::DrawPileRefilled)
            {
                canvas.fillBox(box, LEATHER);
                canvas.outlineBox(box, BRASS, 2);
            }
            else
            {
                // From Chapter 28, turning as it goes, from how it's
                // turned where it sets off to how it is where it lands
                const int turn =
                    beat.turnFrom +
                    (beat.turnTo - beat.turnFrom) * eased(p) / 1000;
                canvas.turn(middleOf(box), turn);
                drawCard(canvas, box, event.card, scene.catalog, true,
                         false);
                canvas.unturn();
            }
        }

        // A hit flashes red on what it lands on, as it shakes
        if (event.kind == rules::EventKind::Damaged && event.who >= 0 &&
            scene.now - beat.start < atPace(SHAKE, beat.pace))
        {
            canvas.outlineBox(
                enemyPartsNow(scene, static_cast<std::size_t>(event.who))
                    .panel,
                DAMAGE, 3);
        }

        const Float one = floatOf(scene, event);
        if (!one.text.empty())
        {
            drawFloat(canvas, one, p);
        }

        // A turn's banner comes in, stays, and goes
        if (event.kind == rules::EventKind::TurnStarted)
        {
            const int strength = p < 200 ? p * 5 : (p > 700 ? (1000 - p) *
                                                                 1000 / 300
                                                            : 1000);
            drawBanner(canvas, "Turn " + std::to_string(event.amount), TEXT,
                       strength);
        }
    }

    // From the look survey's Job 6, a lost fight's end is its box, and from
    // playtest 11 a won fight's too, drawEnd()'s, rather than a banner
    // across the creatures
}

void drawLightChange(draw::Canvas& canvas, const Scene& scene)
{
    // The latest that has come: its beat may be over, but its words stay
    // until another comes, or the playing out ends, as the beats do
    const Beat* latest = nullptr;
    for (const Beat& beat : scene.beats)
    {
        if (beat.event.kind == rules::EventKind::LightChanged &&
            beat.start <= scene.now)
        {
            latest = &beat;
        }
    }
    if (latest != nullptr)
    {
        drawTip(canvas,
                words::lightChangeWords(latest->event, scene.view,
                                        scene.catalog),
                LIGHT_AREA);
    }
}

void drawPicked(draw::Canvas& canvas, const Scene& scene)
{
    const std::vector<rules::Card>& hand = scene.shown.hand;
    if (scene.picked < 0 || static_cast<std::size_t>(scene.picked) >=
                                hand.size())
    {
        return;
    }
    const auto place = static_cast<std::size_t>(scene.picked);
    const draw::Box box =
        scene.dragging
            ? centeredAt(scene.pointer, CARD_WIDTH, CARD_HEIGHT)
            : cardBox(place, hand.size(), true);
    drawHeld(canvas, scene, box, hand[place], true, true);
}

}
