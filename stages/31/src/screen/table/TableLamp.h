// How the card table draws its lamp, in the bar along the top, and from the
// look survey's Job 4, how the lamp's Light darkens the scene: the figures'
// tint, and the shade at the scene's top and bottom.
#pragma once
#include "TableDraw.h"
#include "screen/draw/Canvas.h"

namespace screen::table
{

// From the look survey's seams: draws the lamp in this box, the bar's
// LIGHT_AREA, as drawBar() calls it. From the look survey's Job 4, it's one
// plate, as the first build's is: a lamp whose flame brightens with the
// Light, as flameColor() says, and glows more; its Light alone, as in
// "Light 6"; and a pip for each point, ten, grouped where the bands change,
// the Dim's lit in a darker gold than the Bright's. From Chapter 28, under
// the Light's words and the pips are the three bands' labels, as
// words::bandLabel() gives them, the Dark's under the words and the others
// each under its own pips, the one the shown Light is in lit and the others
// dimmed, so what the Light lets you see is never a guess. The flame and
// the pips flicker as the Light changes, as the lamplight does, as
// lightAt() says, while the words say the Light shown
void drawLamp(draw::Canvas& canvas, const Scene& scene, const draw::Box& box);

// From the look survey's Job 4: shades the scene's top, under the bar, and
// its bottom, from the floor to the screen's edge, as the first build's
// are, in see-through black, darker toward the edge, the same at every
// Light. From the look survey's seams, the table's draw() calls it right
// after the lamplight, before the bar and every word, so it's over the
// figures, which the lamp has lit, and under every word, so they read over
// the brightest cave
void drawShade(draw::Canvas& canvas);

// From the look survey's Job 4: the color of the lamp's flame at this
// Light: out, a dull ash, at 0, and brighter at each higher Light, from an
// ember's red at 1 to a bright gold at the most. A Light beyond either end
// is taken as that end
draw::Color flameColor(int light);

// From the look survey's Job 4: the tint the caver and every creature are
// drawn in at this Light, through the canvas's tinted picture, so they
// darken with it, as the first build's did, over the lamplight that darkens
// the cave: gray, all of it at the most Light, a little darker at each
// lower Light in the Bright, a step darker where the Dim begins, and darker
// at each lower Light in it, and nearly black in the Dark, a silhouette. A
// Light beyond either end is taken as that end
draw::Color figureTint(int light);

}
