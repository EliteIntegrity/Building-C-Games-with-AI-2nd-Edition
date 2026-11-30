# The Art

The game's pictures come from two places: art drawn in code, and paintings. Both are drawn through `src/screen/art/Art.h`, so the game can show either. This file is the list of pictures that the game and the painter's orders share. It's the owner's contract.

## The Pictures

| Picture | File | Pixels | Shape | Background |
|---|---|---|---|---|
| The caver | `art/caver.png` | 1024 × 1536 | upright, 2:3 | transparent |
| A creature | `art/creatures/<id>.png` | 1024 × 1024 | square | transparent |
| A card's picture | `art/cards/<id>.png` | 768 × 512 | 3:2 | painted to the edges |
| A cave behind a fight | `art/caves/<cave>.png` | 1536 × 864 | 16:9, the whole screen | painted to the edges |
| The title screen's | `art/title.png` | 1536 × 864 | 16:9, the whole screen | painted to the edges |

- **The files** are PNG, in the project's `assets/art` folder, which the build copies beside the game. The Canvas names a picture by its path in `assets` without the ending, so `art/caver` is `assets/art/caver.png`.
- **The ids** are the data's, as in `pale_crawler` and `pick_swing`. A mended card shows its card's picture, so `pick_swing_mended` has none of its own.
- **The caves** are `upper`, `middle`, `deep` and `boss`.

## How Each Is Drawn

- **The caver** stands on the picture's bottom edge, facing right, toward the creatures, and fills its height.
- **A creature** stands or rests on its picture's bottom edge, facing left, toward the caver. It fills the square as far as its shape allows: a bat is wide, and a worm long and low. The game draws each creature at a size of its own, and the Unlit is the largest.
- **The light** is the caver's lamp. It falls on the caver from above and in front, and on a creature from the left, the side that faces the caver.
- **A card's picture** shows what the card does. It has no words and no frame, since the game draws the card around it.
- **A cave's floor** is 452 game units down, 63% of the way down the screen, where the caver and the creatures stand. The caver stands in the left third and the creatures in the right two-thirds, so the floor there is clear. The bottom 30% is under the hand of cards.
- **The title screen** has the game's name and its buttons over its middle third, from 15% to 85% of its height, so that part stays calm and dark.
- **Everything is painted in full lamplight.** The game darkens each picture as the Light falls, and closes the dark in from the screen's edges.

## Which Pictures There Are

Chapter 21 compares the two kinds of art on these, before the rest are made:

- the caver
- the creatures `pale_crawler`, `drip_bat`, `silt_leech` and `unlit`
- the cards `pick_swing`, `brace` and `trim_the_wick`
- the cave `upper`
- the title screen
