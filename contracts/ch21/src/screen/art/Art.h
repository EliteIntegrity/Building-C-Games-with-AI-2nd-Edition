#pragma once
#include <string>    // std::string, for a creature's or a card's id
#include "screen/draw/Canvas.h"

namespace screen::art
{

// The caves drawn behind a fight: one for each zone, and the Unlit's own
enum class Cave
{
    Upper,
    Middle,
    Deep,
    Boss,
};

// What a figure is doing at one moment, by which a painting is moved,
// darkened or faded as a whole
struct Pose
{
    float time = 0.0f;    // seconds since the screen opened, for breathing
                          // and flickering
    float light = 1.0f;   // how lit it is: the Light shown, over 10
    float attack = 0.0f;  // from 0 at rest to 1 at an attack's height
    float guard = 0.0f;   // from 0 at rest to 1 drawn in behind its Guard
    float hurt = 0.0f;    // 1 as a hit lands, falling back to 0
    float fall = 0.0f;    // from 0, alive, to 1, fallen and gone
};

// The game's pictures: the cave behind a fight, the caver, the creatures,
// the cards' pictures and the title screen's. A screen is handed an Art,
// as it's handed a Canvas, and asks it for them. The game's paintings are
// one Art, and a test can hand a screen one that only keeps what it's
// asked for. What each picture is, and how big, is in docs/ART.md
class Art
{
public:
    virtual ~Art() = default;

    // Draws a cave behind a fight, filling the screen. Returns false,
    // having drawn nothing, if this art has no picture of that cave
    virtual bool cave(draw::Canvas& canvas, Cave cave, const Pose& pose) = 0;

    // Draws the caver in the box, standing on its bottom edge and facing
    // right, toward the creatures
    virtual void caver(draw::Canvas& canvas, const draw::Box& box,
                       const Pose& pose) = 0;

    // Draws the creature with this id, as the enemies' data names it, in
    // the box, standing on its bottom edge and facing left, toward the
    // caver. Returns false, having drawn nothing, if this art has no
    // picture of it
    virtual bool creature(draw::Canvas& canvas, const std::string& id,
                          const draw::Box& box, const Pose& pose) = 0;

    // Draws the picture of the card with this id, as the cards' data names
    // it, filling the box. Returns false, having drawn nothing, if this art
    // has no picture of it
    virtual bool card(draw::Canvas& canvas, const std::string& id,
                      const draw::Box& box, const Pose& pose) = 0;

    // Draws the title screen's picture, filling the screen
    virtual void title(draw::Canvas& canvas, const Pose& pose) = 0;
};

}
