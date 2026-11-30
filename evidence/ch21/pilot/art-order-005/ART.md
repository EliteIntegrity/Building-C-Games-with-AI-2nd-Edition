# Wickdown / Art Order 005

Issued 26 November 2026. Order revision 1.

Please paint **57 pictures** for Wickdown, exactly as `art.csv` lists them: **48 cards' pictures and 9 creatures.** The game has been built again, and its new cards and creatures have no paintings. Forty of your earlier paintings stayed in it: the caver, 25 cards and 15 creatures. The new pictures will sit beside them, so they must look as if the same hand painted them, the same day.

- **Match your earlier paintings.** The 40 that stay are in `reference/`: the caver, the cards in `reference/cards/` and the creatures in `reference/creatures/`. Use the common paragraph you wrote for them, given word for word below, and the same hand: the same brushwork, palette and light.
- **Prepare each picture as before.** `reference/Prepare.cs` is your own helper, unchanged across your four earlier deliveries. Use it again, so the new cards are cropped and the new creatures cut out and stood on the bottom edge the same way.
- **Read `STYLE.md`, then `art.csv`.** The rest of this file is the game's own rules for these pictures, carried over from your earlier orders.

## Your Common Paragraph

Your earlier deliveries began every prompt with this paragraph, followed by one for the picture. Begin each prompt with it again, word for word:

> Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood.

## The Cards

- **Paint each card as a close view, like the 25 in `reference/cards/`.** Each shows the caver's hands and gear close up, or the rock they work on, filling the picture. Dress the caver as in `reference/caver.png`, with canvas sleeves, bare hands and a small brass lamp. A creature may show as a pale shape in the dark, but no card is a portrait of one.
- **One subject, big and simple.** In the game, a card's picture is only 144 wide on a screen 1280 wide. Each picture needs one strong silhouette that reads at that size, so leave out small detail. Make the cards different from each other at a glance, and from the 25 that stay. Many are about the pick, the lamp, the rope or the hook, so let each one's action set it apart. Where a new card comes close to one that stays, its line in `art.csv` names that card's painting, so you can keep the two apart.
- **Keep the subject inside the frame's opening.** The game draws its frame over each picture, and `reference/frame-attack.png`, `frame-skill.png` and `frame-gear.png` show what it covers, for each kind of card. The cost's ring covers the top left corner, the kind's tag the top right, and the name's banner the bottom edge. Keep what matters inside the dashed box, from x 123 to 901 and y 169 to 707. The background still runs to the picture's edges.
- **Lamplit or dark, as `art.csv` says.** Unlike the other pictures, a card's picture is never darkened by the game. So the `light` column says how to paint each one. A `lamplit` card is painted in the lamp's warm light, as all your lamplit cards were. The eight `dark` cards are about fighting in the dark. Paint them as you painted the dark cards in `reference/cards/`, such as `blind_swing.png` and `eyes_adjust.png`: in deep blue-black, with the subject picked out by a faint cool edge of light or a single glint, so the shape still reads.
- **The `kind` column** says which frame guide each card has.
- **One card was refused before.** Your image tool refused your first Black Powder prompt as violent, and your plain historical retry worked. Blasting Charge's line asks for that kind of picture from the start: a lit fuse running to a drilled hole, with no explosion, no injury and no detail of how a charge is made.

## The Creatures

- **Paint each creature as you painted the 15 in `reference/creatures/`.** Each is a figure on a transparent background, standing or resting on the picture's bottom edge and facing left, toward the caver. It fills the square as far as its shape allows: a bat is wide, and a worm long and low. Each line of `art.csv` says how big the creature is, since the game draws each at a size of its own.
- **Light each from the left,** the side that faces the caver, in full lamplight. The Last Lamplighter alone carries a light of its own, as its line says.
- **Keep them eerie, not gory.** They're cave animals made strange, as `STYLE.md` says. Two belong with creatures you've painted: the Moth Queen is the Wick Moths' mother, and the Last Lamplighter, like the Lost Prospector, was one of the first expedition. Their lines say how to set them apart.

## The Pictures

These two rows of the game's list of pictures are the ones this order paints. They're unchanged from your earlier orders.

| Picture | File | Pixels | Shape | Background |
|---|---|---|---|---|
| A creature | `art/creatures/<id>.png` | 1024 × 1024 | square | transparent |
| A card's picture | `art/cards/<id>.png` | 1024 × 768 | 4:3 | painted to the edges |

- **The files** are PNG, named by the data's ids, as in `single_jack` and `dust_beetle`.
- **A mended card shows its card's picture,** so `single_jack_mended` has none of its own, and no mended card is in this order.

## How Many

The order asks for **57 pictures**, one line of `art.csv` each:

- **48 cards' pictures:** 16 Attacks, 24 Skills and 8 Gear. Forty are lamplit, and eight are dark.
- **9 creatures:** one from the upper caves, two from the flooded middle, three from the deep, two hard fights and a boss.

A script checked the list against the game's data and its paintings. Every card and creature in the data that has no painting is in it once, and nothing else is. The 40 in `reference/` are exactly the ones the game keeps.

## A Long Order

This is a long order, of 57 pictures. Paint them in the order `art.csv` lists them, and keep `PROGRESS.md` in the delivery folder up to date: after each picture, add a line saying it's done. If you stop before the end, John will start you again with the same words. Then carry on from the first picture that's missing, and don't paint again what's done.

## Deliver

Make one folder on John's Desktop, beside this order, named exactly:

**`Wickdown art delivery 005`**

If you can't write there, make it inside this order's folder, and John will move it. It holds `art/`, with the 57 pictures at the paths `art.csv` gives. It also holds `NOTE.md`, written as before, and `PROGRESS.md`. Put each picture as your image tool first made it in `sources/`.

## Before You Deliver

Check every file, with a script, as before:

- **A card's picture** is a PNG at exactly 1024 by 768, painted to the edges, with no transparent pixels. Save it without an alpha channel, as plain RGB, as the game keeps its cards. Your last cards were saved with one, and more than a third of their size was that empty channel.
- **A creature** is a PNG at exactly 1024 by 1024, with fully transparent corners and an opaque figure standing on the bottom edge.
- **Nothing is stretched.**

Then make two preview sheets, so John can judge the new pictures beside the old:

- **`previews/cards.png`:** every new card under its kind's frame guide, at 216 by 162, the game's size on a 1920 by 1080 screen, with the card's name under it. Lay them out in the order of `art.csv`, nine to a row. After a gap, add the 25 cards in `reference/cards/` the same way, in alphabetical order. The names go on the sheet only, never in a picture.
- **`previews/creatures.png`:** the nine new creatures on a dark background, as in your earlier creature previews, each with its id under it. After a gap, add the 15 in `reference/creatures/` the same way.

## Ownership

As before, use only your own image tool and your own scripts. Use no stock images, no other artists' work, and no living artist's name or style in a prompt. Ask John only if something blocks you. Otherwise, use your judgment within `STYLE.md`, and say what you chose in `NOTE.md`.
