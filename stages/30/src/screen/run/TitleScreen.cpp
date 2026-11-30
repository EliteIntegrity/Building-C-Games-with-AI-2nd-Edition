// How the title draws itself and takes clicks and keys, on the device it's
// told of, as EndScreens.h says.
#include "EndScreens.h"
#include <cstdint>   // std::uint8_t, for how see-through the frame is
#include <SDL3/SDL.h>
#include "game/Version.h"
#include "screen/Pictures.h"
#include "screen/table/Cards.h"
#include "words/Journal.h"

// From Chapter 16, the title, from Chapter 20 with its volumes, from
// Chapter 23 on the device the game hands it, from Chapter 28 with the
// Field Journal's button, from Chapter 30 with the Expedition Log's and
// Settings', which took its volumes, and its version, and from Part 6's
// look check with its painting through its frame, as EndScreens.h says
namespace screen::run
{

namespace
{

// Where the title's buttons go, with room for the line saying where the
// saved run is under Carry On. New Expedition and Carry On stay where they
// were, in the painting's dark middle, and from Chapter 30, the others go
// either side of them, as two columns, in a frame, as the card table frames
// a fight's end: Practice Fights over the Field Journal at the left, and
// the Expedition Log over Settings at the right
constexpr draw::Box NEW_AREA = {490, 400, 300, 56};
constexpr draw::Box CARRY_ON_AREA = {490, 480, 300, 56};
constexpr int COLUMN_GAP = 20;
constexpr int LEFT_COLUMN = NEW_AREA.x - COLUMN_GAP - NEW_AREA.width;
constexpr int RIGHT_COLUMN = NEW_AREA.x + NEW_AREA.width + COLUMN_GAP;
constexpr draw::Box PRACTICE_AREA = {LEFT_COLUMN, NEW_AREA.y, 300, 56};
constexpr draw::Box JOURNAL_AREA = {LEFT_COLUMN, CARRY_ON_AREA.y, 300, 56};
constexpr draw::Box LOG_AREA = {RIGHT_COLUMN, NEW_AREA.y, 300, 56};
constexpr draw::Box SETTINGS_AREA = {RIGHT_COLUMN, CARRY_ON_AREA.y, 300, 56};

// From Part 6's look check, on a device with no key for full screen, Full
// Screen is in the frame too, with the rest, over the Expedition Log, where
// Chapter 30 had it outside the frame, as tall as it was, and this far over
// the Log. The six stay where they are on Windows, as Chapter 23's tests
// hold them, and the notes under the frame have no room to spare, so the
// frame grows up round it, not down
constexpr int FULL_SCREEN_GAP = 10;
constexpr int FULL_SCREEN_HEIGHT = 48;
constexpr draw::Box FULL_SCREEN_AREA = {
    RIGHT_COLUMN, NEW_AREA.y - FULL_SCREEN_GAP - FULL_SCREEN_HEIGHT,
    NEW_AREA.width, FULL_SCREEN_HEIGHT};

// From Chapter 30, the frame round the buttons, this far out from them,
// but for its top over Full Screen and its foot under the saved run's line,
// half as far, and how far under it the notes start
constexpr int FRAME_MARGIN = 24;
constexpr int NOTES_GAP = 14;

// From Part 6's look check, how see-through the frame's fill is: about
// half as dark as a fight's end's, so the painting's shaft, its rope and
// its chalk marks show through it, as they did round the buttons before
constexpr std::uint8_t FRAME_FILL_ALPHA = 128;

// Where the title's name goes, and the lines under it, how wide they are,
// as on the screens around the places. From Part 6's look check, the lines
// start where the restored look had them, before Chapter 30 raised them
constexpr int NAME_TOP = 150;
constexpr int LINES_TOP = 240;
constexpr int LINES_LEFT = 280;
constexpr int LINES_WIDTH = 720;

// From Chapter 23, where the words to light the lamp go, in the Dark: where
// the buttons will be
constexpr int LAMP_WORDS_TOP = NEW_AREA.y;

// From Chapter 30, how far the version's plate is from the screen's right
// and bottom edges, and how far it reaches past its words
constexpr int VERSION_MARGIN = 12;
constexpr int VERSION_SIDE = 8;

// The places of the buttons, in the order buttons() gives them
constexpr int NEW_EXPEDITION = 0;
constexpr int CARRY_ON = 1;
constexpr int PRACTICE = 2;
constexpr int JOURNAL = 3;
constexpr int LOG = 4;
constexpr int OPEN_SETTINGS = 5;

// From Chapter 30, the frame round the title's buttons, Full Screen's
// among them where there's one, and the line under Carry On, as tall as
// Tiny text is
draw::Box frameAround(bool fullScreenButton, int tiny)
{
    const int top = fullScreenButton
                        ? FULL_SCREEN_AREA.y - FRAME_MARGIN / 2
                        : NEW_AREA.y - FRAME_MARGIN;
    const int bottom = CARRY_ON_AREA.y + CARRY_ON_AREA.height + 6 + tiny;
    const int left = LEFT_COLUMN - FRAME_MARGIN;
    return {left, top, RIGHT_COLUMN + NEW_AREA.width + FRAME_MARGIN - left,
            bottom + FRAME_MARGIN / 2 - top};
}

// From Chapter 30, draws the version, in small dim words, on a plate in the
// screen's bottom right corner, where it covers no button
void drawVersion(draw::Canvas& canvas)
{
    const std::string words = std::string("Version ") + game::VERSION;
    const int wide = canvas.lineWidth(words, draw::TextSize::Tiny,
                                      draw::Weight::Light) +
                     2 * VERSION_SIDE;
    const int tall = canvas.lineHeight(draw::TextSize::Tiny) + 4;
    const draw::Box plate = {draw::SCREEN_WIDTH - VERSION_MARGIN - wide,
                             draw::SCREEN_HEIGHT - VERSION_MARGIN - tall,
                             wide, tall};
    canvas.drawRoundedBox(plate, 6, PANEL, PANEL_EDGE, 1);
    canvas.drawText(words, plate, draw::TextSize::Tiny, draw::Align::Center,
                    DIM, draw::Weight::Light);
}

}

Asked TitleScreen::handle(const SDL_Event& event, const TitleInfo& info)
{
    // From Chapter 23, Escape and the other keys, once for each press
    if (event.type == SDL_EVENT_KEY_DOWN)
    {
        if (event.key.repeat)
        {
            return Asked{};
        }
        return event.key.key == SDLK_ESCAPE ? escape(info) : key(info);
    }
    draw::Point point;
    if (moveOf(event, point))
    {
        this->point(point);
        return Asked{};
    }
    bool down = false;
    if (!pointOf(event, point, down))
    {
        return Asked{};
    }
    if (down)
    {
        press(point, info);
        return Asked{};
    }
    return release(point, info);
}

void TitleScreen::press(draw::Point point, const TitleInfo& info)
{
    // In the Dark, a press is half of the click that lights the lamp
    if (waiting(info))
    {
        pressedInDark_ = true;
        return;
    }
    presser_.press(buttons(info), point);
}

void TitleScreen::point(draw::Point point)
{
    presser_.point(point);
}

Asked TitleScreen::release(draw::Point point, const TitleInfo& info)
{
    if (waiting(info))
    {
        if (!pressedInDark_)
        {
            return Asked{};
        }
        return lightLamp();
    }
    const std::vector<Button> all = buttons(info);
    const int clicked = presser_.release(all, point);
    if (clicked < 0)
    {
        return Asked{};
    }
    sound().play(sound::Cue::UiClick);
    switch (clicked)
    {
    case NEW_EXPEDITION:
        return Asked{Asked::Kind::NewRun};
    case CARRY_ON:
        return Asked{Asked::Kind::CarryOn};
    case PRACTICE:
        return Asked{Asked::Kind::Practice};
    case JOURNAL:
        return Asked{Asked::Kind::Journal};
    case LOG:
        return Asked{Asked::Kind::Expeditions};
    case OPEN_SETTINGS:
        return Asked{Asked::Kind::OpenSettings};
    default:
        // Full Screen, the last, where there's one
        return Asked{Asked::Kind::FullScreen};
    }
}

void TitleScreen::leave()
{
    presser_.pointerGone();
}

void TitleScreen::cancelPress()
{
    pressedInDark_ = false;
    presser_.drop();
}

Asked TitleScreen::escape(const TitleInfo& info)
{
    // From Chapter 25, the same in the Dark as lit: a page can't start its
    // sound at Escape, so it never lights the lamp
    return info.device.canQuit ? Asked{Asked::Kind::Quit} : Asked{};
}

Asked TitleScreen::key(const TitleInfo& info)
{
    return waiting(info) ? lightLamp() : Asked{};
}

std::vector<Button> TitleScreen::buttons(const TitleInfo& info)
{
    std::vector<Button> all = {
        Button{NEW_AREA, "New Expedition"},
        Button{CARRY_ON_AREA, "Carry On", info.canCarryOn},
        Button{PRACTICE_AREA, "Practice Fights"},
        Button{JOURNAL_AREA, words::FIELD_JOURNAL},
        Button{LOG_AREA, EXPEDITION_LOG},
        Button{SETTINGS_AREA, SETTINGS}};
    if (!info.device.fullScreenKey)
    {
        all.push_back(Button{FULL_SCREEN_AREA, FULL_SCREEN});
    }
    return all;
}

void TitleScreen::draw(draw::Canvas& canvas, const TitleInfo& info) const
{
    // From Chapter 21, the title's painting fills the screen, lit as the
    // backdrop always was. Its middle is dark, where the words go. From
    // Chapter 23, while it waits for the first click or key, it's in the
    // Dark, with only its name and the words that say to light the lamp
    canvas.fillBox(draw::SCREEN, CAVE);
    canvas.drawPicture(std::string(TITLE_PICTURE), draw::SCREEN);
    if (waiting(info))
    {
        canvas.lightScreen(0);
        drawHeading(canvas, "Wickdown", NAME_TOP, LIGHT);
        canvas.drawText(LIGHT_THE_LAMP,
                        draw::Box{0, LAMP_WORDS_TOP, draw::SCREEN_WIDTH,
                                  canvas.lineHeight(draw::TextSize::Medium)},
                        draw::TextSize::Medium, draw::Align::Center, TEXT,
                        draw::Weight::Light);
        return;
    }
    canvas.lightScreen(rules::MAX_LIGHT - 2);
    drawHeading(canvas, "Wickdown", NAME_TOP, LIGHT);
    drawWrapped(canvas,
                "Long ago, an expedition went down into the cave and never "
                "came back. Follow their chalk marks down, by the light of "
                "a lamp that burns lower in every fight.",
                draw::Box{LINES_LEFT, LINES_TOP, LINES_WIDTH, 0},
                draw::TextSize::Small, TEXT);

    // From Chapter 30, its buttons in a frame, as the card table frames a
    // fight's end, with the saved run's line in it, under Carry On, and
    // from Part 6's look check, the painting showing through the frame
    const std::vector<Button> all = buttons(info);
    const int tiny = canvas.lineHeight(draw::TextSize::Tiny);
    const draw::Box frame = frameAround(!info.device.fullScreenKey, tiny);
    table::drawFrame(canvas, frame, FRAME_FILL_ALPHA);
    drawButtons(canvas, all, presser_.pressed(), presser_.pointer());
    if (!info.saved.empty())
    {
        canvas.drawText(info.saved,
                        draw::Box{0, CARRY_ON_AREA.y + CARRY_ON_AREA.height +
                                         6,
                                  draw::SCREEN_WIDTH, tiny},
                        draw::TextSize::Tiny, draw::Align::Center, DIM,
                        draw::Weight::Light);
    }

    // From Chapter 22's review, a save that failed says so, after Chapter
    // 30's crash log, and from Part 4's review, a keeping of the volumes
    // that failed next, and last, in dim words, that the music is on its
    // way, while it is, each under the frame
    int top = frame.y + frame.height + NOTES_GAP;
    for (const std::string* text :
         {&info.crash, &info.problem, &info.volumesProblem, &info.note})
    {
        if (!text->empty())
        {
            top += drawWrapped(canvas, *text,
                               draw::Box{LINES_LEFT, top, LINES_WIDTH, 0},
                               draw::TextSize::Tiny, DAMAGE);
        }
    }
    if (info.musicComing)
    {
        drawWrapped(canvas, MUSIC_COMING,
                    draw::Box{LINES_LEFT, top, LINES_WIDTH, 0},
                    draw::TextSize::Tiny, DIM);
    }
    drawVersion(canvas);
}

bool TitleScreen::waiting(const TitleInfo& info) const
{
    return info.device.soundWaitsForClick && !lit_;
}

Asked TitleScreen::lightLamp()
{
    // Nothing begun in the Dark goes on once it's lit, and the sound starts
    // with what this asks, so it plays nothing
    lit_ = true;
    pressedInDark_ = false;
    presser_.drop();
    return Asked{Asked::Kind::LightLamp};
}

std::string savedLine(const rules::Run& run)
{
    const rules::RunView view = run.view();
    const rules::Fight* fight = run.fight();
    const int health = view.phase == rules::RunPhase::Fight && fight != nullptr
                           ? fight->view().health
                           : view.health;
    const std::string where =
        view.level == 0
            ? "Above the cave"
            : view.level > rules::LEVELS
                  ? "At the bottom of the cave"
                  : "Level " + std::to_string(view.level) + ", " +
                        zoneName(view.level);
    return where + ": " + std::to_string(health) + " of " +
           std::to_string(view.maxHealth) + " health, " +
           std::to_string(view.silver) + " silver";
}

}
