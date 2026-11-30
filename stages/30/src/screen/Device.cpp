// When a window shows only the note to turn a phone sideways, and how the
// note is drawn, as Device.h says.
#include "Device.h"
#include <string>    // std::string, for the note's lines
#include <vector>    // std::vector, for the note's lines
#include "Palette.h"

namespace screen
{

namespace
{

// How far in from each side of the screen the note's lines go
constexpr int NOTE_MARGIN = 80;

}

bool showsUprightNote(const Device& device, int width, int height)
{
    return device.uprightNote && height > width;
}

void drawUprightNote(draw::Canvas& canvas)
{
    // Black, as the bars at the window's edges are, so on a phone held
    // upright the note is all there is between them
    canvas.fillBox(draw::SCREEN, BLACK);
    const int width = draw::SCREEN_WIDTH - 2 * NOTE_MARGIN;
    const std::vector<std::string> lines =
        canvas.wrapText(TURN_THE_PHONE, width, draw::TextSize::Huge,
                        draw::Weight::SemiBold);
    const int height = canvas.lineHeight(draw::TextSize::Huge);
    const int count = static_cast<int>(lines.size());
    int y = (draw::SCREEN_HEIGHT - count * height) / 2;
    for (const std::string& line : lines)
    {
        canvas.drawText(line, draw::Box{NOTE_MARGIN, y, width, height},
                        draw::TextSize::Huge, draw::Align::Center, TEXT,
                        draw::Weight::SemiBold);
        y += height;
    }
}

}
