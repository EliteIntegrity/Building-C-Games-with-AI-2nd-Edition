# The Art

The game's pictures are paintings, drawn through `src/screen/art/Art.h`. The browser build loads smaller copies of them, made from these files. This file is the list of pictures that the game and the painter's orders share. It's the owner's contract.

## The Pictures

| Picture | File | Pixels | Shape | Background |
|---|---|---|---|---|
| The caver | `art/caver.png` | 1024 × 1536 | upright, 2:3 | transparent |
| A creature | `art/creatures/<id>.png` | 1024 × 1024 | square | transparent |
| A card's picture | `art/cards/<id>.png` | 1024 × 768 | 4:3 | painted to the edges |
| A cave behind a fight | `art/caves/<cave>.png` | 1536 × 864 | 16:9, the whole screen | painted to the edges |
| The title screen's | `art/title.png` | 1536 × 864 | 16:9, the whole screen | painted to the edges |

- **The files** are PNG, in the project's `assets/art` folder, which the build copies beside the game. The Canvas names a picture by its path in `assets` without the ending, so `art/caver` is `assets/art/caver.png`.
- **The ids** are the data's, as in `pale_crawler` and `pick_swing`. A mended card shows its card's picture, so `pick_swing_mended` has none of its own.
- **The caves** are `upper`, `middle`, `deep` and `boss`.

## How Each Is Drawn

- **The caver** stands on the picture's bottom edge, facing right, toward the creatures, and fills its height.
- **A creature** stands or rests on its picture's bottom edge, facing left, toward the caver. It fills the square as far as its shape allows: a bat is wide, and a worm long and low. The game draws each creature at a size of its own, and the Unlit is the largest.
- **The light** is the caver's lamp. It falls on the caver from above and in front, and on a creature from the left, the side that faces the caver.
- **A card's picture** shows what the card does. It has no words and no frame, since the game draws the card around it. The frame trims the picture's corners, the card's cost and its kind sit over its top two corners, and its name crosses its bottom edge, so keep what matters in the middle.
- **A cave is seen from far back,** as a wide chamber whose rock is small against the figures, so the fight has room around it.
- **A cave's floor** runs back from 452 game units down, 63% of the way down the screen, where the caver and the creatures in front stand. When the creatures stand in two rows, the back row stands at 388, 54% of the way down, so the floor between is open ground. The caver stands in the left third and the creatures in the right two-thirds, so the floor there is clear. The bottom quarter is under the hand of cards.
- **The title screen** has the game's name and its buttons over its middle third, from 15% to 85% of its height, so that part stays calm and dark.
- **Everything is painted in full lamplight.** The game darkens the caves and the figures as the Light falls, and closes the dark in from the screen's edges. A card's picture stays lit, and dims only while the card can't be played.

## Which Pictures There Are

- **Painted:** the caver, every creature in the data, the four caves seen from far back and the title screen. Every card is painted too, and its mended form shows the same picture.
- **Still to come:** nothing. A card, a creature or a cave that the data gains needs its picture too.
