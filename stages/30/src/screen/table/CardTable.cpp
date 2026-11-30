// How the card table follows the fight, plays out each choice's events at
// their beats, with their cues, and draws each frame, as CardTable.h says.
#include "CardTable.h"
#include <algorithm>   // std::min, for the beats that have come
#include <optional>    // std::optional, for an event that plays nothing
#include <utility>     // std::move, to keep the leaving button's label
#include "screen/EventCue.h"
#include "screen/Palette.h"
#include "TableLamp.h"
#include "TableLayout.h"

namespace screen::table
{

namespace
{

// No beats, for a table with nothing to play out
const std::vector<Beat> NO_BEATS;

// The journal a table's tips read until it's handed one: an empty one, as
// a caver who has met nothing has
const words::Journal NO_JOURNAL;

// Whether two events say the same thing, as far as telling a fight's new
// events from ones taken back and made again needs
bool sameEvent(const rules::Event& a, const rules::Event& b)
{
    return a.kind == b.kind && a.who == b.who && a.amount == b.amount &&
           a.blocked == b.blocked && a.card == b.card;
}

}

CardTable::CardTable(const rules::Catalog& catalog, std::string leave)
    : catalog_(catalog), leave_(std::move(leave))
{
}

void CardTable::keepJournal(const words::Journal& journal)
{
    journal_ = &journal;
}

void CardTable::reset()
{
    playback_ = Playback{};
    heard_ = 0;
    fight_ = nullptr;
    picked_ = -1;
    risen_ = -1;
    pressing_ = false;
    dragging_ = false;
    skipping_ = false;
    pile_ = PileKind::None;
    differences_.clear();
    endFrame_ = draw::Box{};
}

void CardTable::setCave(std::string picture)
{
    cave_ = std::move(picture);
}

void CardTable::setPace(Pace pace)
{
    // From Chapter 30, what's still to be played out keeps its beats, and
    // the next choice's are played at the new pace
    pace_ = pacePercent(pace);
}

void CardTable::dropPress()
{
    pressing_ = false;
    dragging_ = false;
    skipping_ = false;
}

void CardTable::settle(const rules::Fight& fight)
{
    fight_ = &fight;
    seed_ = fight.seed();
    events_ = fight.events().size();
    choices_ = fight.choices().size();
    if (events_ > 0)
    {
        last_ = fight.events().back();
    }
    end_ = fight.view();
    settled_ = shownOf(end_, fight.events());
    settled_.pace = pace_;
}

void CardTable::finish(const rules::Fight& fight, Ms now)
{
    if (!playback_.playing())
    {
        return;
    }
    playback_.finish(now);
    heard_ = 0;
    differences_ = table::differences(playback_.shown(), fight.view());
    settle(fight);
}

void CardTable::playCues(Ms now)
{
    const std::vector<Beat>& beats = playback_.beats();
    const std::size_t applied = std::min(playback_.applied(), beats.size());
    if (heard_ >= applied)
    {
        heard_ = applied;
        return;
    }
    CueFacts facts;
    for (const rules::EnemyView& enemy : end_.enemies)
    {
        facts.enemies.push_back(enemy.id);
    }
    for (; heard_ < applied; ++heard_)
    {
        const Beat& beat = beats[heard_];
        facts.light = beat.lightBefore + beat.event.amount;
        const std::optional<sound::Cue> cue =
            eventCue(beat.event, catalog_, facts);
        if (cue.has_value() && now - beat.start <= LATE_CUE)
        {
            sound().play(*cue);
        }
    }
}

void CardTable::update(const rules::Fight& fight, Ms now)
{
    takeIn(fight, now);

    // From the look survey's seams, the cave's life moves on with the fight
    // as it's shown now
    ambience_.update(sceneNow());
}

void CardTable::takeIn(const rules::Fight& fight, Ms now)
{
    now_ = now;
    const std::vector<rules::Event>& events = fight.events();

    // A fight it hasn't seen, or one with choices taken back, is shown as
    // it is, with nothing to play out
    const bool unseen = fight_ != &fight || seed_ != fight.seed() ||
                        events.size() < events_ ||
                        fight.choices().size() < choices_ ||
                        (events_ > 0 && !sameEvent(events[events_ - 1],
                                                   last_));
    if (unseen)
    {
        playback_ = Playback{};
        heard_ = 0;
        picked_ = -1;
        dragging_ = false;
        settle(fight);
        return;
    }

    // New events are played out from the fight as it was shown, and what
    // was still to be played out of the last choice's is finished silently
    if (events.size() > events_)
    {
        if (playback_.playing())
        {
            playback_.finish(now);
            settled_ = playback_.shown();
        }
        heard_ = 0;
        const Shown from = settled_;
        const std::size_t first = events_;
        picked_ = -1;
        dragging_ = false;
        settle(fight);
        playback_.start(from, events, first, end_, now, pace_);
        playCues(now);
    }
    if (playback_.playing())
    {
        playback_.advance(now);
        playCues(now);
        if (!playback_.playing())
        {
            differences_ = table::differences(playback_.shown(), end_);
        }
    }
}

bool CardTable::playing() const
{
    return playback_.playing();
}

int CardTable::shownLight() const
{
    return shown().light;
}

const std::vector<std::string>& CardTable::differences() const
{
    return differences_;
}

PileKind CardTable::pileShown() const
{
    return pile_;
}

bool CardTable::closePile()
{
    const bool open = pile_ != PileKind::None;
    pile_ = PileKind::None;
    pressing_ = false;
    return open;
}

Tip CardTable::tipShown(const rules::Fight& fight, Ms now)
{
    update(fight, now);
    const Scene scene = sceneOf(fight, "", now);
    if (pressing_)
    {
        const bool still = !left_ && !dragging_ && !skipping_ &&
                           !movedFar(pressAt_, pointer_) &&
                           now - pressTime_ >= LONG_PRESS;
        return still ? tipAt(pressAt_, scene) : Tip{};
    }
    return pointing_ ? tipAt(pointer_, scene) : Tip{};
}

const Shown& CardTable::shown() const
{
    return playback_.playing() ? playback_.shown() : settled_;
}

Scene CardTable::sceneNow() const
{
    const bool playing = playback_.playing();
    Scene scene{shown(), end_, catalog_,
                playing ? playback_.beats() : NO_BEATS};
    scene.now = now_;
    scene.playing = playing;
    return scene;
}

Scene CardTable::sceneOf(const rules::Fight& fight, const std::string& note,
                         Ms now) const
{
    const bool playing = playback_.playing();
    Scene scene = sceneNow();
    scene.now = now;
    scene.playing = playing;
    scene.picked = shownPlace(picked_);
    for (std::size_t place = 0; place < shown().hand.size(); ++place)
    {
        if (shown().hand[place].number == risen_)
        {
            scene.risen = static_cast<int>(place);
        }
    }
    scene.dragging = dragging_;
    scene.pointer = pointer_;
    scene.pointing = pointing_;
    scene.onCard = pointing_ && pile_ == PileKind::None &&
                   spotAt(pointer_).kind == Spot::Kind::Card;
    for (std::size_t place = 0; place < end_.hand.size(); ++place)
    {
        if (playable(static_cast<int>(place), fight))
        {
            scene.playable.push_back(end_.hand[place].number);
        }
    }
    for (std::size_t place = 0; place < end_.enemies.size(); ++place)
    {
        scene.targets.push_back(
            picked_ >= 0 &&
            fight.canApply(rules::Choice::play(picked_,
                                               static_cast<int>(place))));
    }

    // From playtest 7, the enemy the card picked up is aimed at: where the
    // pointer is, or the card is dragged, if it can be played there
    if (picked_ >= 0 && pointing_ && pile_ == PileKind::None)
    {
        const Spot spot = spotAt(pointer_);
        if (spot.kind == Spot::Kind::Enemy && spot.place >= 0 &&
            static_cast<std::size_t>(spot.place) < scene.targets.size() &&
            scene.targets[static_cast<std::size_t>(spot.place)])
        {
            scene.aimed = spot.place;
        }
    }
    scene.canEndTurn = fight.canApply(rules::Choice::endTurn());
    scene.canUndo = fight.canTakeBack();
    scene.hasUndo = fight.takeBackRefusal().reason !=
                    rules::TakeBackReason::NotAllowed;
    scene.undoReason = fight.takeBackRefusal().text;
    scene.note = note;
    scene.leave = leave_;
    if (pressing_ && !skipping_)
    {
        switch (pressed_.kind)
        {
        case Spot::Kind::EndTurn:
            scene.pressed = end_.over ? leave_ : "End Turn";
            break;
        case Spot::Kind::Undo:
            scene.pressed = "Undo";
            break;
        case Spot::Kind::Log:
            scene.pressed = "Fight Log";
            break;
        default:
            break;
        }
    }
    return scene;
}

Tip CardTable::tipAt(draw::Point point, const Scene& scene) const
{
    if (scene.playing || pile_ != PileKind::None || dragging_)
    {
        return Tip{};
    }
    for (const std::vector<Tip>& tips : {enemyTips(scene), heroTips(scene)})
    {
        for (const Tip& tip : tips)
        {
            if (tip.box.contains(point))
            {
                return tip;
            }
        }
    }
    return Tip{};
}

void CardTable::draw(draw::Canvas& canvas, const rules::Fight& fight,
                     const std::string& note, Ms now)
{
    update(fight, now);
    follow();
    std::string shownNote = note;
#ifndef NDEBUG
    // In a Debug build, a playing out whose numbers ended unlike the
    // View's says so in the note, since an event wasn't played out right
    if (!differences_.empty())
    {
        shownNote = "Played out wrong: " + differences_.front();
    }
#endif
    const Scene scene = sceneOf(fight, shownNote, now);

    // The cave, the caver and the enemies' figures are all the lamp
    // lights, so the numbers, the cards and the buttons stay clear to read,
    // and from the look survey's seams, the cave's life, over the figures;
    // and then, from its Job 4, the shade at the scene's top and bottom,
    // over them and under every word
    canvas.fillBox(draw::SCREEN, CAVE);
    canvas.drawPicture(cave_, draw::SCREEN);
    drawCaver(canvas, scene);
    drawFigures(canvas, scene);
    ambience_.draw(canvas, scene);
    canvas.lightScreen(lightAt(scene));
    drawShade(canvas);

    // From playtest 4, the blows are drawn over the hand, so a card played
    // at an enemy, which waits over its figure, never hides the blow
    drawBar(canvas, scene);
    drawHero(canvas, scene);
    drawEnemyPanels(canvas, scene);
    drawPiles(canvas, scene);
    drawButtons(canvas, scene);
    drawHand(canvas, scene);
    drawBlows(canvas, scene);
    drawEffects(canvas, scene);
    drawPicked(canvas, scene);
    drawHelp(canvas, scene);
    drawLightChange(canvas, scene);

    // From the look survey's Job 6, the end of a lost fight is a box over
    // the dimmed table, rather than a banner across the creatures' names,
    // and from playtest 11, a won fight's too, from playtest 12 in the
    // middle of the screen; a press in it finds only its button
    endFrame_ = drawEnd(canvas, scene);

    if (pile_ != PileKind::None)
    {
        const Shown& table = shown();
        const std::vector<rules::Card>& pile =
            pile_ == PileKind::Draw
                ? table.drawPile
                : (pile_ == PileKind::Discard ? table.discardPile
                                              : table.usedUpPile);
        drawPileView(canvas, pile_, pile, catalog_);
        return;
    }
    const Tip tip = tipShown(fight, now);
    if (tip.kind != Tip::Kind::None)
    {
        drawTip(canvas,
                tipText(tip, end_, catalog_,
                        journal_ != nullptr ? *journal_ : NO_JOURNAL),
                tip.near);
    }
}

}
