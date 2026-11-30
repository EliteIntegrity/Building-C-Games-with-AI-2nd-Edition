// How every screen draws a button in the state it's in, as Buttons.h says.
#include "Buttons.h"
#include "Palette.h"

namespace screen
{

namespace
{

// How far a button's shadow falls below it, and how far a pressed one
// sinks, in units
constexpr int SHADOW_DROP = 3;
constexpr int SINK = 2;

// How far the lamp's glow round a button pointed at reaches beyond it
constexpr int GLOW = 3;

// The size of the brass rivet in each of a button's corners, and how far
// in from its edge it sits
constexpr int RIVET = 3;
constexpr int RIVET_INSET = 5;

// Draws a brass rivet in each corner of the box, in this color
void drawRivets(draw::Canvas& canvas, const draw::Box& box,
                draw::Color color)
{
    const int left = box.x + RIVET_INSET;
    const int right = box.x + box.width - RIVET_INSET - RIVET;
    const int top = box.y + RIVET_INSET;
    const int bottom = box.y + box.height - RIVET_INSET - RIVET;
    for (const draw::Point corner :
         {draw::Point{left, top}, draw::Point{right, top},
          draw::Point{left, bottom}, draw::Point{right, bottom}})
    {
        canvas.fillBox({corner.x, corner.y, RIVET, RIVET}, color);
    }
}

// Draws the face of a raised button: its leather, lighter toward the top
// as the lamp catches it, a bright line along its top edge and a dark one
// along its foot
void drawRaisedFace(draw::Canvas& canvas, const draw::Box& box,
                    draw::Color face, draw::Color upper, draw::Color shine)
{
    canvas.fillBox(box, face);
    canvas.fillBox({box.x, box.y, box.width, box.height * 2 / 5}, upper);
    canvas.fillBox({box.x + 2, box.y + 2, box.width - 4, 1}, shine);
    canvas.fillBox({box.x + 2, box.y + box.height - 4, box.width - 4, 2},
                   LEATHER_DARK);
}

}

ButtonState buttonState(bool allowed, bool pressed, bool pointed)
{
    if (!allowed)
    {
        return ButtonState::Unavailable;
    }
    if (pressed)
    {
        return ButtonState::Pressed;
    }
    return pointed ? ButtonState::Pointed : ButtonState::Ready;
}

void drawButton(draw::Canvas& canvas, const draw::Box& box,
                const std::string& label, draw::TextSize size,
                ButtonState state)
{
    switch (state)
    {
    case ButtonState::Ready:
        canvas.fillBox({box.x, box.y + SHADOW_DROP, box.width, box.height},
                       SHADOW);
        drawRaisedFace(canvas, box, LEATHER, LEATHER_UPPER, LEATHER_SHINE);
        canvas.outlineBox(box, BRASS, 2);
        drawRivets(canvas, box, BRASS);
        canvas.drawText(label, box, size, draw::Align::Center, TEXT,
                        draw::Weight::SemiBold);
        return;
    case ButtonState::Pointed:
    {
        const draw::Box glow = {box.x - GLOW, box.y - GLOW,
                                box.width + 2 * GLOW, box.height + 2 * GLOW};
        canvas.fillBox({box.x, box.y + SHADOW_DROP + 1, box.width,
                        box.height},
                       SHADOW);
        canvas.outlineBox(glow, faded(LIGHT, 450), GLOW);
        drawRaisedFace(canvas, box, LEATHER_LIFTED, LEATHER_LIT,
                       BRASS_BRIGHT);
        canvas.outlineBox(box, BRASS_BRIGHT, 2);
        drawRivets(canvas, box, BRASS_BRIGHT);
        canvas.drawText(label, box, size, draw::Align::Center, LIGHT,
                        draw::Weight::SemiBold);
        return;
    }
    case ButtonState::Pressed:
    {
        // Pushed in: lower, with no shadow beneath it, and the dark line
        // along its top edge that a hollow has
        const draw::Box sunk = {box.x, box.y + SINK, box.width, box.height};
        canvas.fillBox(sunk, LEATHER_DARK);
        canvas.fillBox({sunk.x + 2, sunk.y + 2, sunk.width - 4, 3}, SHADOW);
        canvas.outlineBox(sunk, BRASS, 2);
        drawRivets(canvas, sunk, BRASS_DULL);
        canvas.drawText(label, sunk, size, draw::Align::Center, TEXT,
                        draw::Weight::SemiBold);
        return;
    }
    case ButtonState::Chosen:
        // From Part 6's look check, lit as a button pointed at is, its
        // edge a little heavier, with no glow round it
        canvas.fillBox({box.x, box.y + SHADOW_DROP, box.width, box.height},
                       SHADOW);
        drawRaisedFace(canvas, box, LEATHER_LIFTED, LEATHER_LIT,
                       BRASS_BRIGHT);
        canvas.outlineBox(box, BRASS_BRIGHT, 3);
        drawRivets(canvas, box, BRASS_BRIGHT);
        canvas.drawText(label, box, size, draw::Align::Center, LIGHT,
                        draw::Weight::SemiBold);
        return;
    case ButtonState::Unavailable:
        canvas.fillBox(box, LEATHER_SPENT);
        canvas.outlineBox(box, BRASS_DULL, 1);
        canvas.drawText(label, box, size, draw::Align::Center, DIM,
                        draw::Weight::SemiBold);
        return;
    }
}

}
