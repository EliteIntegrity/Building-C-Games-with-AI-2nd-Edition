# src/screen/draw

## What It Does

The drawing layer, from Chapter 15, in the namespace `screen::draw`, a
library of its own, `screen_draw`. Every screen draws through one canvas,
the `screen::draw::Canvas` in `Canvas.h`, and never with SDL itself. It's a
shared header and part of the contract: it fills and outlines boxes, draws
lines, a line of text in a box, sized and aligned, and a line of spans,
each a piece of text with its own color and weight; it measures a line's
width and height, and wraps text and spans to a width, by rules it states;
it draws a picture by name into a box, at the picture's own shape, fitted
inside the box and never stretched, as `fittedBox()` says, and a missing
one as the whole box, labeled with its name; it lights the whole screen
by the lamp's Light; and from Chapter 28, as the card table's fanned hand
needs, it turns everything drawn between `turn()` and `unturn()` about a
point, by thousandths of a radian, clockwise, turns nesting, but never the
lamplight, which covers the whole screen. Everything is in whole game
units, 1280 by 720 whatever the window's size.

The real canvas turns its boxes, outlines, lines, text and pictures, in
`SdlTurn.cpp`, the edges of a turned box and of a turned picture smoothed
over a pixel of the window, since a painting fills its box to its edges.
The recording canvas turns nothing, but records with each call the turns
it was drawn in, so the tests see a card drawn turned.

The real canvas is `SdlCanvas`, in `SdlCanvas.h`, behind the header. It
draws with SDL's renderer, which the platform's window scales to fit; its
text with SDL_ttf, in Roboto Mono, which `Fonts.h` opens at the five sizes
in both weights, and from playtest 4 opens again to draw with, sized to
the window's own pixels each frame, so text is drawn from the font at the
size it takes on the screen, never a small size scaled up, and at a pixel
a unit, with the fonts it measures with; and its pictures, from playtest 4,
each kept as a chain of halvings made with SDL's linear scaling, so a
painting drawn much smaller than its file is drawn from the halving nearest
its size on the screen, smooth rather than rough. From Chapter 24, it reads
every picture through the platform's assets, `platform::loadPicture()` in
`platform/Assets.h`, as `docs/WEB.md` says, and opens no picture's file
itself, as the views and saves check holds it to: a picture named
`enemies/pale_crawler` is asked for as that name in its pictures' folder,
which on Windows is `enemies/pale_crawler.png` there, and in a browser its
smaller copy. One it couldn't load, because it isn't ready or can't be
read, is a labeled box, tried again in the next frame it's drawn in, once
a frame, so one that comes late is drawn from then on; and one not drawn
in any of the `PICTURE_FRAMES` frames before this one, 600, is let go,
with its halvings, and read again if it's drawn after. It measures with
Fonts, whose widths are exactly the recording canvas's, every
character 3/5 of its size, and whose lines are within a unit of them,
from Chapter 25 on Windows and in Node alike, as "The Text" in
`docs/SAME.md` says, since the fonts it measures with are lightly hinted,
as the ones it draws with are, where SDL_ttf's own hinting moved some
lines a unit or more, differently in each build; and it
wraps by Canvas.h's rules with those widths, in `TextWrap.cpp`, which is
its own, not the recording canvas's. `Lamplight.h` works out the
lamplight: black laid over the screen, see-through where it's lit, dimming
all of it and closing in from the edges as the Light falls. A canvas can
measure before it has a renderer, so a screen can wrap its text before the
first frame. The game's apps are `CanvasApp`s, in `CanvasApp.h`, which hand
each frame the real canvas, so nothing outside the drawing layer draws
with SDL: the drawing check holds every screen, the game program and the
sound to that.

## What It May Use

`platform`, SDL and SDL_ttf, and nothing from `rules`. The screens may
include any of it. The tests may include `Canvas.h`, which holds nothing
from SDL, as `screen/draw:Canvas` in the include check, but nothing else
of this part; the real canvas's harness, `tests/canvas`, may include all
of it.

## Where to Start Reading

`Canvas.h`, the contract every screen draws through, then `SdlCanvas.h`
and `SdlCanvas.cpp`, the real canvas, with its pictures in
`SdlPictures.cpp` and its lamplight in `SdlLight.cpp` and `Lamplight.h`.
From Chapter 28, `SdlTurn.cpp` is how it turns what it draws. `Fonts.h` and
`TextWrap.h` are how it measures and wraps, and `CanvasApp.h` how the
game's apps reach it.

## Its Files

- `CMakeLists.txt`: the drawing layer's library, `screen_draw`.
- `Canvas.h`: the canvas every screen draws through. A shared header.
- `CanvasApp.cpp`: handing the real canvas each frame's renderer.
- `CanvasApp.h`: an app that draws every frame through the real canvas.
- `Fonts.cpp`: Roboto Mono, opened and measured with SDL_ttf.
- `Fonts.h`: Roboto Mono at the canvas's sizes and weights.
- `Lamplight.cpp`: how dark the lamplight leaves each point.
- `Lamplight.h`: the lamplight, and its mesh.
- `SdlCanvas.cpp`: the real canvas's boxes, lines and text.
- `SdlCanvas.h`: the real canvas.
- `SdlLight.cpp`: the real canvas's lamplight.
- `SdlPictures.cpp`: the real canvas's pictures, read through the assets.
- `SdlTurn.cpp`: how the real canvas turns what it draws.
- `TextWrap.cpp`: wrapping spans with a canvas's own widths.
- `TextWrap.h`: wrapping text and spans by Canvas.h's rules.
