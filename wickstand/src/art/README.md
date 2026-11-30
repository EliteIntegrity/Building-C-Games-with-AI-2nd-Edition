# The Art

`src/art` draws every picture the game shows, and its font, by code into plain images in memory as the game starts, so there are no image files. Each picture is drawn by its name, at whatever size the look asks for, and each letter of the font with its dark edge. It uses no SDL, so the pictures and the font can be checked without a window. The look turns what it draws into textures, and draws the caver, the creatures, the stalagmites, the floor's dressing and the effects from its shapes.

## What It May Use

Only base. It doesn't link SDL, and it can't see the rules, so the upgrades' icons are named by its own list, in the order of the design's table.

## Its Front

`art.h`, which is in the contract with the tests of what it promises, `tests/art_front_tests.cpp`, so it changes only when a brief says so. It holds:

- `Image`, a picture in memory, and `rgba`, which packs a color;
- `Picture`, the name of each of the 26 pictures: the shapes the look tints (the disc, the ring, two glows and the vignette), the floor and rock tiles, what lies on the floor (the remains, the bones and the glowcaps), the HUD's heart, spark and skull, and the twelve upgrades' icons;
- `drawPicture`, which draws one at any size from 1 to 1,024 pixels a side, and `pictureLabel`, its name for a file;
- `drawLetter`, `hasLetter` and `textWidth`, the font's letters with their edges, which characters have one, and how wide a line of them is. A small letter is drawn as its capital, and a character the font lacks as a question mark.

## Where to Start Reading

1. `art.h`, the front.
2. `art.cpp`, which draws a picture by its name, sending it to the file that draws it.
3. `brush.h`, the canvas every picture is drawn on.
4. Then `shapes.cpp`, `things.cpp` or `font.cpp`, for the picture you need.

## Its Files

- `art.h` and `art.cpp`: the front, each picture's label, drawing a picture by its name, and the font's letters and the width of a line of them.
- `brush.h` and `brush.cpp`: the art's own ways of drawing, which its files share: a canvas that draws simple shapes at a size of its own design and fills an image of any size with them, the colors the pictures are painted in, and noise that repeats across a tile. They're in the namespace `brush`, and in no part's front.
- `shapes.cpp`: the shapes, in white for the look to tint, and the two tiles, the floor and the rock, each repeating without a seam at any size.
- `things.cpp`: what lies on the floor, the HUD's pictures and the upgrades' icons, each drawn from simple shapes in a small design of its own, as the prototype drew them.
- `font.cpp`: the game's own font, a pixel font of capitals, figures and punctuation, 7 pixels tall, each letter written out as its rows of pixels.

## Working on It

- **Every picture is drawn from shapes, gradients and noise,** as the prototype drew it, and at 8 pixels or more a side it shows something. What's chosen where the design was silent is in decisions 20 and 23 in `docs/DECISIONS.md`.
- **The font has only the prototype's characters,** so a word the look draws must use them. `tests/look_fit_tests.cpp` checks every word the look draws against `hasLetter`. A new character means a change to the front, which a brief must allow.
- **How a picture looks** is left to people, from pictures of the game taken unseen and from play.

## Its Tests

`tests/art_front_tests.cpp`, in the contract: every picture the design's screen needs has a name, an icon for each upgrade among them; each picture is drawn at the size the look asks for and shows something; and the font has its letters, each with its edge, and measures a line of them.
